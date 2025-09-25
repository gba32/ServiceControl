#include "server.hpp"

#include "sqlite_modern_cpp.h"
#include "httplib.hpp"
#include "uuid.h"
#include "database/database.hpp"
#include <string_view>
#include <string>
#include <chrono>
#include "endpoints.hpp"

namespace networking {
    struct client_details {
        std::string username;
        std::string password;
    };
    
    void authentication_handler(sqlite::database db, const httplib::Request& req, httplib::Response& res);
    std::string strip_whitespace(std::string_view s);
    
    constexpr auto MIN_USERNAME_LENGTH = 3;
    constexpr auto MAX_USERNAME_LENGTH = 256;
    constexpr auto MIN_PASSWORD_LENGTH = 8;
    constexpr auto MAX_PASSWORD_LENGTH = 1024;
    constexpr auto DEFAULT_SESSION_DURATION_S = 7200;

    server::server(std::string docker_path, std::string db_path) : _docker_client(docker_path), _db(db_path){
        _docker_client.set_address_family(AF_UNIX);
        _server.Post(AUTHENTICATION_ENDPOINT, [this](const httplib::Request& req, httplib::Response& res) {
            authentication_handler(this->_db, req, res);
        });
    }

    void server::listen(int port) {
       std::cout << (_server.listen("0.0.0.0", port) ? "SUCCESS" : "FAILURE") << "\n";  
    }

    bool extract_details(const httplib::Request& req, client_details& out) {
        constexpr auto USERNAME_KEY = "username";
        constexpr auto PASSWORD_KEY = "password";
        bool valid = false;
        if(req.has_param(USERNAME_KEY) && req.has_param(PASSWORD_KEY)) {
            out.username = req.get_param_value(USERNAME_KEY);
            out.password = req.get_param_value(PASSWORD_KEY);
            valid = true;
        }

        return valid;
    }

    void authentication_handler(sqlite::database db, const httplib::Request& req, httplib::Response& res) {
        // May be moved to pre-request handling
        client_details details;

        if(!extract_details(req, details)) {
            res.status = httplib::StatusCode::BadRequest_400;
            res.reason = "Missing username or password";
        } else {
            std::string formatted_username = strip_whitespace(details.username);
            try {
                uuids::uuid session_id = database::authenticate(db, details.username, details.password, std::chrono::seconds(DEFAULT_SESSION_DURATION_S));
                res.status = httplib::StatusCode::OK_200;
                // Use jsonlib to return session id
                res.set_content("", "application/json");
            } catch (database::AuthenticationException& e) {
                res.status = httplib::StatusCode::Unauthorized_401;
                res.reason = "Invalid username or password";
            }
        }
    }

    /**
     * Handler for client registration. Adds them to a queue for which they can be accepted by someone with the correct roles.
     */
    void registration_handler(sqlite::database db, const httplib::Request& req, httplib::Response& res) {
        client_details details;

        if(!extract_details(req, details)) {
            res.status = httplib::StatusCode::BadRequest_400;
            res.reason = "Missing username or password";
        } else {
            std::string formatted_username = strip_whitespace(details.username);
            
            if(formatted_username.length() < MIN_USERNAME_LENGTH || formatted_username.length() > MAX_USERNAME_LENGTH) {
                res.status = httplib::StatusCode::BadRequest_400;
                res.reason = "Username must be between " + std::to_string(MIN_USERNAME_LENGTH) + " and " + std::to_string(MAX_USERNAME_LENGTH) + " characters long.";
            } else if (details.password.length() < MIN_PASSWORD_LENGTH || details.password.length() > MAX_PASSWORD_LENGTH) {
                res.status = httplib::StatusCode::BadRequest_400;
                res.reason = "Password must be between " + std::to_string(MIN_PASSWORD_LENGTH) + " and " + std::to_string(MAX_PASSWORD_LENGTH) + " characters long.";
            } else {
                try {
                    // database::create_client();
                } catch(database::AuthenticationException& e) {
                    res.status = httplib::StatusCode::InternalServerError_500;
                    res.reason = "Failed to register client";
                }
            }
        }

        return;
    }

    // Removes leading and trailing whitespace from a string
    std::string strip_whitespace(std::string_view s) {
        auto start_it = s.begin();
        auto end_it = s.end();
        while(start_it != end_it && (*start_it == ' ' || *start_it == '\t' || *start_it == '\n')) {
            start_it++;
        }

        end_it--;

        while(start_it != end_it && (*end_it == ' ' || *end_it == '\t' || *end_it == '\n')) {
            end_it--;
        }

        return std::string(start_it, end_it);
    }

};