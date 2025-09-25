#include "database/database.hpp" 

namespace database {
    std::string hash_password(std::string password)
    {
        return BCrypt::generateHash(password);
    }

    
    void create_client(sqlite::database &db, std::string_view name, std::string_view password)
    {
        // Validate inputs to ignore any obviously invalid details
        if (name.length() < MIN_USERNAME_LENGTH || password.length() < MIN_PASSWORD_LENGTH || password.length() > MAX_PASSWORD_LENGTH)
        {
            throw AuthenticationException("Invalid username or password.");
        }

        // No duplicate usernames allowed
        db << "SELECT EXISTS(SELECT 1 FROM tbl_client WHERE name=?)" << name >> [](bool name_taken){
            if(name_taken) {
                throw AuthenticationException("Username already in use");
            }
        };

        auto password_hash = hash_password(std::string(password));
        db << "INSERT INTO tbl_client (name, passwordHash) VALUES (?, ?)" << name << password_hash >> [](){};
    }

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

    bool verify_session(sqlite::database &db, uuids::uuid session_id, int64_t user_id)
    {
        using namespace std::chrono;
        using namespace uuids;

        int64_t current_time = duration_cast<seconds>(system_clock::now().time_since_epoch()).count();
        bool valid = false;
        std::cout << "CURRENT TIME: " << current_time << "\n";

        // Will return 1 or 0 depending on if the session exists and is not expired
        auto statement = db << "SELECT EXISTS(SELECT 1 FROM tbl_session WHERE id = ? AND clientId = ? AND expiryDate > ?)";
        statement << to_string(session_id) << user_id << current_time;
        statement >> [&valid](bool result)
        {
            valid = result;
        };
        statement.used(true);
        return valid;
    }
}