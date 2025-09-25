#ifndef GBA_SERVER
#define GBA_SERVER
#include "httplib.hpp"
#include "sqlite_modern_cpp.h"

namespace networking {
    class client;
    
    class server {
    public:
        server(std::string docker_path, std::string db_path);

        void listen(int port);
    private:
        httplib::Client _docker_client;
        httplib::Server _server;
        sqlite::database _db;
};
};


#endif