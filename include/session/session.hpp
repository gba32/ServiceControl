#ifndef GBA_SESSION
#define GBA_SESSION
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

namespace session {
    void create_client(sqlite::database& db, std::string_view name, std::string_view password) {
        std::array<char, SALT_SIZE> salt;
        std::array<char, HASH_SIZE> hash;
        bcrypt_gensalt(WORK_FACTOR, salt.begin());
        int result = bcrypt_hashpw(password.begin(), salt.begin(), hash.begin());
        if(!result) {
            throw SessionException("Failed to hash password");
        }
        std::string hash_str(hash.begin(), hash.end());
        auto statement = db << "INSERT INTO tbl_client (name, passwordHash) VALUES (?, ?)";
        statement << name << hash_str;
    }

    
    /// @brief Creates a session for a client for a given amount of time, during which they can interact with the server.
    /// @param db A connection to the database with the session table
    /// @param user_id The id of the user
    /// @param duration The duration of time the session should be valid
    /// @return The id of the session
    template<typename Rep, typename Period>
    uuids::uuid create_session(sqlite::database& db, std::int64_t user_id, std::chrono::duration<Rep, Period> duration) {
        using namespace uuids;
        using namespace std::chrono;

        // https://github.com/mariusbancila/stduuid
        std::random_device rd;
        auto seed_data = std::array<int, std::mt19937::state_size> {};
        std::generate(std::begin(seed_data), std::end(seed_data), std::ref(rd));
        std::seed_seq seq(std::begin(seed_data), std::end(seed_data));
        std::mt19937 generator(seq);
        uuid_random_generator gen {generator};
        uuid session_id = gen();

        auto expiry = duration_cast<nanoseconds>(system_clock::now().time_since_epoch() + duration);
        auto statement = db << "INSERT INTO tbl_session (id, clientId, expiryDate) VALUES (?, ?, ?)";
        statement << to_string(session_id) << user_id << expiry.count();
        
        return session_id;
    }

    bool verify_session(sqlite::database& db, uuids::uuid session_id, int64_t user_id) {
        using namespace std::chrono;
        using namespace uuids;

        int64_t current_time = duration_cast<seconds>(system_clock::now().time_since_epoch()).count();
        bool valid = false;
        std::cout << "CURRENT TIME: " << current_time << "\n";

        // Will return 1 or 0 depending on if the session exists and is not expired
        auto statement = db << "SELECT EXISTS(SELECT 1 FROM tbl_session WHERE id = ? AND clientId = ? AND expiryDate > ?)";
        statement << to_string(session_id) << user_id << current_time;
        statement >> [&valid](bool result){
            valid = result;
        };
        statement.used(true);
        return valid;
    }
}
#endif