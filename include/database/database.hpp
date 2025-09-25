#ifndef GBA_DATABASE
#define GBA_DATABASE
#include <string>
#include <string_view>
#include <exception>
#include <random>
#include <array>
#include <chrono>
#include <iostream>
#include <bcrypt/BCrypt.hpp>

#include "uuid.h"
#include "sqlite_modern_cpp.h"

namespace database
{
    constexpr int MIN_USERNAME_LENGTH = 3;
    constexpr int MIN_PASSWORD_LENGTH = 8;
    constexpr int MAX_PASSWORD_LENGTH = 1024;

    class AuthenticationException : std::runtime_error
    {
        using std::runtime_error::runtime_error;
    };

    class SessionException : std::runtime_error
    {
        using std::runtime_error::runtime_error;
    };

    std::string hash_password(std::string password);
    bool verify_session(sqlite::database &db, uuids::uuid session_id, int64_t user_id);
    void create_client(sqlite::database &db, std::string_view name, std::string_view password);
    
    /// @brief Creates a session for a client for a given amount of time, during which they can interact with the server.
    /// @param db A connection to the database with the session table
    /// @param user_id The id of the user
    /// @param duration The duration of time the session should be valid
    /// @return The id of the session
    template <typename Rep, typename Period>
    uuids::uuid create_session(sqlite::database &db, std::int64_t user_id, std::chrono::duration<Rep, Period> duration)
    {
        using namespace uuids;
        using namespace std::chrono;

        // https://github.com/mariusbancila/stduuid
        std::random_device rd;
        auto seed_data = std::array<int, std::mt19937::state_size>{};
        std::generate(seed_data.begin(), seed_data.begin(), std::ref(rd));
        std::seed_seq seq(std::begin(seed_data), std::end(seed_data));
        std::mt19937 generator(seq);
        uuid_random_generator gen{generator};
        uuid session_id = gen();

        auto expiry = duration_cast<nanoseconds>(system_clock::now().time_since_epoch() + duration);
        auto statement = db << "INSERT INTO tbl_session (id, clientId, expiryDate) VALUES (?, ?, ?)";
        statement << to_string(session_id) << user_id << expiry.count();

        return session_id;
    }

    template <typename Rep, typename Period>
    uuids::uuid authenticate(sqlite::database &db, std::string name, std::string password, std::chrono::duration<Rep, Period> duration)
    {
        using namespace std::chrono;

        uuids::uuid session_id;
        std::int64_t client_id;
        std::string password_hash;
        bool user_found = false;

        db << "SELECT (clientId, passwordHash) FROM tbl_client WHERE name=? LIMIT 1" << name >> [&client_id, &password_hash, &user_found](std::int64_t id, std::string hash)
        {
            user_found = true;
            client_id = id;
            password_hash = hash;
        };

        // Throw ambiguous exception if either the user doesn't exist or the password is wrong
        if (user_found && BCrypt::validatePassword(password, password_hash))
        {
            bool existing_session = false;
            // Check for an existing session (valid or expired) and update the expiry date to avoid duplicate sessions
            db << "SELECT (sessionId, expiryDate) FROM tbl_session WHERE clientId=? LIMIT 1"
               << client_id >>
                [&existing_session, &db, &session_id, &duration](std::string id, std::int64_t old_expiry)
            {
                auto current_time = duration_cast<nanoseconds>(system_clock::now().time_since_epoch());
                // If the session has expired just delete and remake instead of reusing
                if (old_expiry < current_time.count())
                {
                    db << "DELETE FROM tbl_session WHERE id = ?" << id >> []() {};
                }
                else
                {
                    existing_session = true;
                    auto new_expiry = duration_cast<nanoseconds>(current_time + duration);
                    db << "UPDATE tbl_session SET expiryDate = ? WHERE id = ?" << new_expiry.count() << id;
                    auto session_id_opt = uuids::uuid::from_string(id);
                    if(!session_id_opt.has_value()) {
                        throw AuthenticationException("Session Error.");
                    }

                    session_id = session_id_opt.value();
                }
            };

            if (!existing_session)
            {
                session_id =  create_session(db, client_id, duration);
            }
        }
        else
        {
            throw AuthenticationException("Invalid username or password.");
        }

        return session_id;
    }
}

#endif