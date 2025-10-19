#pragma once
#include <unordered_map>
#include <map>
#include <set>
#include <algorithm>
#include <sstream>
#include "View.h"
#include "tool_func.h"

class UserRecommender {
public:
    struct PostScore {
        int post_id;
        double score;
        std::string reason;

        PostScore() : post_id(0), score(0.0), reason("") {}
        PostScore(int id, double s, const std::string& r)
            : post_id(id), score(s), reason(r) {
        }
    };

    UserRecommender() = default;

    // 为指定用户推荐帖子
    std::vector<PostScore> recommend_posts_for_user(int user_id, int top_k = 5);

    // 分析用户的标签偏好
    std::map<std::string, double> analyze_user_tag_preferences(int user_id);

    // 计算时间衰减权重
    double calculate_time_weight(const std::string& view_time);

    // 解析标签字符串
    std::vector<std::string> parse_tags(const std::string& tags_str);

private:
    // 获取用户浏览历史
    std::vector<std::pair<int, std::string>> get_user_history(int user_id);

    // 获取帖子的标签
    std::string get_post_tags(int post_id);

    // 计算标签相似度得分
    double calculate_tag_similarity(const std::map<std::string, double>& user_preferences,
        const std::vector<std::string>& post_tags);

    // 获取候选推荐帖子（排除用户已浏览的）
    std::vector<int> get_candidate_posts(int user_id);
};

void send_recommend_list_for_user();