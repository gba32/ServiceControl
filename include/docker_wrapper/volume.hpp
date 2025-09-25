#ifndef GBA_DOCKER_VOLUME
#define GBA_DOCKER_VOLUME
#include <string>
#include <chrono>
#include <nlohmann/json.hpp>

namespace docker_wrapper
{
    using namespace std::chrono;

    struct Volume
    {
        std::string name;
        std::chrono::time_point<std::chrono::system_clock> date_created;
    };

    void to_json(nlohmann::json &j, const Volume &v)
    {
    }

    void from_json(const nlohmann::json &j, Volume &v)
    {
    }

}

#endif