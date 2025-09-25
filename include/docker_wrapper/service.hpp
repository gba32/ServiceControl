#ifndef GBA_DOCKER_SERVICE
#define GBA_DOCKER_SERVICE

#include <string>
#include <vector>
#include <chrono>
#include <nlohmann/json.hpp>

namespace docker_wrapper
{
    constexpr auto SERVICE_ID_KEY = "Id";
    constexpr auto SERVICE_NAMES_KEY = "Names";
    constexpr auto SERVICE_STATE_KEY = "State";

    enum class ServiceState
    {
        Active,
        Stopped,
        Paused,
        Restarting
    };

    class InvalidServiceException : public std::runtime_error
    {
    };

    struct Service
    {
        std::string id;
        std::string name;
        std::chrono::time_point<std::chrono::system_clock> creation_date;
        ServiceState state;
    };

};

#endif