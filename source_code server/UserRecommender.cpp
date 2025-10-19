#include "UserRecommender.h"
#include <iostream>
#include <cmath>
#include <chrono>

sql::Connection* create_connection() {
    sql::mysql::MySQL_Driver* driver = sql::mysql::get_mysql_driver_instance();
    sql::Connection* con = driver->connect("tcp://127.0.0.1:3306", "root", "123456");
    con->setSchema("scutalk");
    return con;
}

std::vector<UserRecommender::PostScore> UserRecommender::recommend_posts_for_user(int user_id, int top_k) {
    try {
        // 1. 分析用户标签偏好
        auto user_preferences = analyze_user_tag_preferences(user_id);

        if (user_preferences.empty()) {
            std::cout << "用户 " << user_id << " 没有浏览历史，无法生成个性化推荐" << std::endl;
            return {};
        }

        // 2. 获取候选帖子
        auto candidate_posts = get_candidate_posts(user_id);

        if (candidate_posts.empty()) {
            std::cout << "没有新的帖子可以推荐给用户 " << user_id << std::endl;
            return {};
        }

        // 3. 计算每个候选帖子的得分
        std::vector<PostScore> scored_posts;

        for (int post_id : candidate_posts) {
            std::string tags_str = get_post_tags(post_id);
            auto post_tags = parse_tags(tags_str);

            if (!post_tags.empty()) {
                double similarity_score = calculate_tag_similarity(user_preferences, post_tags);

                if (similarity_score > 0) {
                    std::string reason = "基于标签匹配: ";
                    for (const auto& tag : post_tags) {
                        if (user_preferences.count(tag)) {
                            reason += tag + " ";
                        }
                    }
                    scored_posts.emplace_back(post_id, similarity_score, reason);
                }
            }
        }

        // 4. 按得分排序
        std::sort(scored_posts.begin(), scored_posts.end(),
            [](const PostScore& a, const PostScore& b) {
                return a.score > b.score;
            });

        // 5. 返回前 top_k 个推荐
        if (scored_posts.size() > top_k) {
            scored_posts.resize(top_k);
        }

        return scored_posts;
    }
    catch (sql::SQLException& e) {
        std::cerr << "推荐系统数据库错误: " << e.what() << std::endl;
        return {};
    }
}

std::map<std::string, double> UserRecommender::analyze_user_tag_preferences(int user_id) {
    std::map<std::string, double> tag_weights;

    try {
        auto history = get_user_history(user_id);

        for (const auto& [post_id, view_time] : history) {
            std::string tags_str = get_post_tags(post_id);
            auto tags = parse_tags(tags_str);

            // 计算时间权重（越新的浏览记录权重越高）
            double time_weight = calculate_time_weight(view_time);

            // 为每个标签累加权重
            for (const auto& tag : tags) {
                tag_weights[tag] += time_weight;
            }
        }

        // 归一化权重
        if (!tag_weights.empty()) {
            double max_weight = 0;
            for (const auto& [tag, weight] : tag_weights) {
                max_weight = std::max(max_weight, weight);
            }

            for (auto& [tag, weight] : tag_weights) {
                weight /= max_weight;
            }
        }

    }
    catch (sql::SQLException& e) {
        std::cerr << "分析用户偏好时发生错误: " << e.what() << std::endl;
    }

    return tag_weights;
}

double UserRecommender::calculate_time_weight(const std::string& view_time) {
    try {
        
		std::string now = getCurrentDateTime();
        return 1.0; 
    }
    catch (...) {
        return 0.5; // 默认权重
    }
}

std::vector<std::string> UserRecommender::parse_tags(const std::string& tags_str) {
    std::vector<std::string> tags;
    if (tags_str.empty()) {
        return tags;
    }

    std::stringstream ss(tags_str);
    std::string tag;

    while (std::getline(ss, tag, ',')) {
        // 去除空格
        tag.erase(0, tag.find_first_not_of(" \t"));
        tag.erase(tag.find_last_not_of(" \t") + 1);

        if (!tag.empty()) {
            tags.push_back(tag);
        }
    }

    return tags;
}

std::vector<std::pair<int, std::string>> UserRecommender::get_user_history(int user_id) {
    std::vector<std::pair<int, std::string>> history;

    try {
        sql::Connection* con = create_connection();

        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "SELECT post_id, time FROM history WHERE user_id = ? ORDER BY time DESC LIMIT 50"
        ));
        pstmt->setInt(1, user_id);

        std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());

        while (res->next()) {
            int post_id = res->getInt("post_id");
            std::string time = res->getString("time");
            history.emplace_back(post_id, time);
        }

        delete con;
    }
    catch (sql::SQLException& e) {
        std::cerr << "获取用户历史记录失败: " << e.what() << std::endl;
    }

    return history;
}

std::string UserRecommender::get_post_tags(int post_id) {
    try {
        sql::Connection* con = create_connection();

        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "SELECT tags FROM postlist WHERE post_id = ?"
        ));
        pstmt->setInt(1, post_id);

        std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());

        std::string tags;
        if (res->next()) {
            tags = res->getString("tags");
        }

        delete con;
        return tags;

    }
    catch (sql::SQLException& e) {
        std::cerr << "获取帖子标签失败: " << e.what() << std::endl;
        return "";
    }
}

double UserRecommender::calculate_tag_similarity(const std::map<std::string, double>& user_preferences,
    const std::vector<std::string>& post_tags) {
    double total_score = 0.0;
    int matched_tags = 0;

    for (const auto& tag : post_tags) {
        if (user_preferences.count(tag)) {
            total_score += user_preferences.at(tag);
            matched_tags++;
        }
    }

    // 考虑匹配标签的数量和权重
    if (matched_tags > 0) {
        return total_score * (1.0 + 0.1 * matched_tags); // 匹配标签越多，额外加分
    }

    return 0.0;
}

std::vector<int> UserRecommender::get_candidate_posts(int user_id) {
    std::vector<int> candidates;

    try {
        sql::Connection* con = create_connection();

        // 获取用户未浏览过的帖子
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "SELECT post_id FROM postlist "
            "WHERE post_id NOT IN ("
            "    SELECT DISTINCT post_id FROM history WHERE user_id = ?"
            ") AND tags IS NOT NULL AND tags != '' "
            "ORDER BY pub_time DESC LIMIT 100"
        ));
        pstmt->setInt(1, user_id);

        std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());

        while (res->next()) {
            candidates.push_back(res->getInt("post_id"));
        }

        delete con;
    }
    catch (sql::SQLException& e) {
        std::cerr << "获取候选帖子失败: " << e.what() << std::endl;
    }

    return candidates;
}
// ...existing code...

void View::send_recommend_list() {
    auto self = std::static_pointer_cast<View>(shared_from_this());

    try {
        // 获取当前用户ID
        sql::Connection* con = create_connection();
        std::unique_ptr<sql::PreparedStatement> query_stmt(con->prepareStatement(
            "SELECT user_id FROM account WHERE account_name = ?"
        ));
        query_stmt->setString(1, username_);
        std::unique_ptr<sql::ResultSet> res1(query_stmt->executeQuery());

        int current_user_id = 0;
        if (res1->next()) {
            current_user_id = res1->getInt("user_id");
        }
        delete con;

        if (current_user_id == 0) {
            string error_msg = "用户不存在";
            write_message(error_msg, [this, self]() {
                read_operation();
                });
            return;
        }

        // 使用推荐系统生成推荐
        UserRecommender recommender;
        auto recommendations = recommender.recommend_posts_for_user(current_user_id, 5);

        if (recommendations.empty()) {
            string no_recommend_msg = "暂无推荐内容，建议您多浏览一些帖子";
            write_message(no_recommend_msg, [this, self]() {
                read_operation();
                });
            return;
        }

        // 构建推荐列表消息
        string recommend_data = "";

        con = create_connection();
        for (const auto& rec : recommendations) {
            // 获取帖子详细信息
            std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
                "SELECT p.title, a.account_name, p.pub_time, p.like_num "
                "FROM postlist p "
                "JOIN account a ON p.post_user_id = a.user_id "
                "WHERE p.post_id = ?"
            ));
            pstmt->setInt(1, rec.post_id);
            std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());

            if (res->next()) {
                string title = res->getString("title");
                string author = res->getString("account_name");
                string pub_time = res->getString("pub_time");
                int like_num = res->getInt("like_num");

                recommend_data += std::to_string(rec.post_id) + "|" + author + "|" + title + "|" + pub_time + "|" + std::to_string(like_num) + "\n";
                /*
                recommend_data += "PostID: " + std::to_string(rec.post_id) + "\n";
                recommend_data += "title: " + title + "\n";
                recommend_data += "author: " + author + "\n";
                recommend_data += "publish time: " + pub_time + "\n";
                recommend_data += "like num: " + std::to_string(like_num) + "\n";
                recommend_data += "reason: " + rec.reason + "\n";
                recommend_data += "point: " + std::to_string(rec.score) + "\n";
                recommend_data += "------------------------\n";
                */
            }
        }
        delete con;

        write_message(recommend_data, [this, self]() {
            read_operation();
            });

    }
    catch (sql::SQLException& e) {
        string error_msg = "推荐系统错误: " + string(e.what());
        write_message(error_msg, [this, self]() {
            read_operation();
            });
    }
}