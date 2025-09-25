#ifndef GBA_DOCKER_IMAGE
#define GBA_DOCKER_IMAGE
#include <chrono>
#include <map>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

namespace docker_wrapper
{

    constexpr auto IMAGE_DOCKERFILE_KEY = "dockerfile";
    constexpr auto IMAGE_BUILD_ARGS_KEY = "buildargs";
    constexpr auto IMAGE_TAGS_KEY = "t";

    struct ImageMetaData
    {
    };
    struct Image
    {
        std::string id;
        std::chrono::time_point<std::chrono::system_clock> creation_date;
        std::vector<std::string> tag;
        std::map<std::string, std::string> build_args;
        std::map<std::string, std::string> labels;
        std::optional<ImageMetaData> metadata;
    };

    nlohmann::json build_image_json(std::string docker_file_path,
                                    std::vector<std::string> tags,
                                    std::map<std::string, std::string> build_args)
    {
        nlohmann::json result{
            {IMAGE_DOCKERFILE_KEY, docker_file_path},
            {"extrahosts", ""},
        };

        result[IMAGE_TAGS_KEY] = nlohmann::json(tags).dump();
        result[IMAGE_BUILD_ARGS_KEY] = nlohmann::json(build_args).dump();
        return result;
    }
} // namespace docker_wrapper

#endif