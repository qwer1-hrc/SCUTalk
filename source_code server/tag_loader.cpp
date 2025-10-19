#include "tag_loader.h"
/*
bool TagLoader::load_from_file(const std::string& filepath) {
    try {
        std::ifstream file(filepath);
        json data = json::parse(file);

        for (const auto& item : data) {
            PostID id = item["post_id"];
            TagList tags = item["tags"];
            index_[id] = tags;
        }
        return true;
    }
    catch (const std::exception& e) {
        std::cerr << "Error loading tags: " << e.what() << std::endl;
        return false;
    }
}
*/
bool TagLoader::load_from_file(const std::string& filepath) {
    try {
        std::ifstream file(filepath);
        json data = json::parse(file);

        for (const auto& item : data) {
            // 安全的类型转换
            PostID id;
            if (item["post_id"].is_string()) {
                id = std::stoi(item["post_id"].get<std::string>());
            }
            else if (item["post_id"].is_number()) {
                id = item["post_id"].get<int>();
            }
            else {
                std::cerr << "Invalid post_id type" << std::endl;
                continue;
            }

            TagList tags = item["tags"];
            index_[id] = tags;
        }
        return true;
    }
    catch (const std::exception& e) {
        std::cerr << "Error loading tags: " << e.what() << std::endl;
        return false;
    }
}