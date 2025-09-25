#include <netinet/in.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>
#include <database/database.hpp>
#include "server.hpp"
#include "docker_wrapper/image.hpp"
#include "httplib.hpp"
#include "sqlite_modern_cpp.h"

int main()
{
    using json = nlohmann::json;
    using namespace docker_wrapper;
    using namespace std::chrono_literals;

    constexpr auto DOCKER_PATH = "/var/run/docker.sock";
    // const int DOCKER_PORT = 500;
    // sqlite::database db("/home/gba/projects/ServiceControl/controller.db");
    // database::create_client(db, "TEST", "password");
    // networking::server server(DOCKER_PATH, "/home/gba/projects/ServiceControl/controller.db");
    httplib::Server svr;

    svr.Get("/hi", [](const httplib::Request &, httplib::Response &res) {
        res.set_content("Hello World!", "text/plain");
    });

    std::cout << svr.listen("localhost", 555) << "\n";
    std::cout << "HERE" << "\n";
    return 0;
}