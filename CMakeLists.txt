cmake_minimum_required(VERSION 3.15..3.30)
set(CMAKE_CXX_STANDARD 20)
project(ServiceControl VERSION 1.0
		DESCRIPTION "a utility that acts as an interface to control and monitor docker containers"
		LANGUAGES CXX)

find_package(SQLite3 REQUIRED)
find_package(OpenSSL REQUIRED)

add_executable(Controller src/main.cpp src/server.cpp)
target_compile_options(Controller PRIVATE -Wall -Wextra -Wpedantic -lssl -lcrypto -lsqlite3)
target_link_directories(Controller PRIVATE /usr/local/lib)
target_include_directories(Controller PRIVATE include)
target_link_libraries(Controller PRIVATE SQLite::SQLite3 OpenSSL::Crypto OpenSSL::SSL)
target_link_libraries(Controller PRIVATE libbcrypt.a)