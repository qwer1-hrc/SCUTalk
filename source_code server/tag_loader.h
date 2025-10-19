#pragma once
#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <fstream>
#include <iostream>
#include "nlohmann/json.hpp"

using json = nlohmann::json;

class TagLoader {
public:
    using PostID = int;
    using TagList = std::vector<std::string>;
    using TagIndex = std::unordered_map<PostID, TagList>;

    bool load_from_file(const std::string& filepath);

    const TagList& get_tags(PostID id) const {
        static TagList empty;
        auto it = index_.find(id);
        return it != index_.end() ? it->second : empty;
    }

    const TagIndex& get_index() const { return index_; }

private:
    TagIndex index_;
};