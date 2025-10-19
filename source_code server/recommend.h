// recommender.h
#pragma once
#include <iostream>
#include "tag_loader.h"
#include <algorithm>
#include <unordered_map>
#include <string>
#include <vector>

class Recommender {
public:
    using PostID = TagLoader::PostID;  // 可能是int或std::string，取决于tag_loader.h的定义

    Recommender() = default;

    // 简化后的初始化方法，只需要TagLoader
    void initialize(const TagLoader& tag_loader) {
        tag_loader_ = tag_loader;

        // 构建标签-帖子倒排索引
        const auto& tag_index = tag_loader.get_index();
        for (const auto& [post_id, tags] : tag_index) {
            for (const auto& tag : tags) {
                tag_to_posts_[tag].push_back(post_id);
            }
        }
    }

    std::vector<PostID> recommend_by_tags(PostID seed_post, int top_k = 5) {
        const auto& tags = tag_loader_.get_tags(seed_post);
        std::unordered_map<PostID, int> post_scores;

        // 计算基于标签的相似度
        for (const auto& tag : tags) {
            if (tag_to_posts_.count(tag)) {
                for (PostID post_id : tag_to_posts_.at(tag)) {
                    if (post_id != seed_post) {
                        post_scores[post_id]++;
                    }
                }
            }
        }

        // 排序并返回top_k推荐
        std::vector<std::pair<PostID, int>> scored_posts(post_scores.begin(), post_scores.end());
        std::sort(scored_posts.begin(), scored_posts.end(),
            [](const auto& a, const auto& b) { return a.second > b.second; });

        std::vector<PostID> recommendations;
        for (int i = 0; i < std::min(top_k, (int)scored_posts.size()); ++i) {
            recommendations.push_back(scored_posts[i].first);
        }

        return recommendations;
    }

private:
    TagLoader tag_loader_;
    std::unordered_map<std::string, std::vector<PostID>> tag_to_posts_;
};

extern void recommend();
