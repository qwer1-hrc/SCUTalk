#include "Comment.h"
#include "tool_func.h"

void Comment::read_operation()
{
	auto self = std::static_pointer_cast<Comment>(shared_from_this());
	memset(data_, '\0', max_length);

	socket_.async_read_some(
		boost::asio::buffer(data_, max_length),
		boost::asio::bind_executor(strand_,
			[this, self](boost::system::error_code ec, size_t length) {
				if (!ec && length > 0) {
					string op_str(data_);
					cout << "客户端请求: " << op_str << endl;

					if (op_str == "login") {
						start_login();
					}
					else if (op_str == "register") {
						start_register();
					}
					else if (op_str == "post") {
						read_post_info();
					}
					else if (op_str == "like") {
						send_post_like();
					}
					else if (op_str == "comment"){
						send_comment_object();
					}
                    else if (op_str == "view_comments") {
                        view_comment();
                    }
					else if (op_str == "exit") {
						if (username_ != " ") {
							cout << "用户：" << username_ << " 已退出" << endl;
						}
						socket_.close();
					}
					else {
						string error_msg = "未知操作请求";
						write_message(error_msg, [this, self]() {
							read_operation();
							});
					}
				}
				else {
					handle_error("读取操作时错误: " + (ec ? ec.message() : "连接关闭"));
				}
			}
		)
	);
}
void Comment::send_comment_object() {
	auto self = std::static_pointer_cast<Comment>(shared_from_this());
	memset(data_, '\0', max_length);
	socket_.async_read_some(
		boost::asio::buffer(data_, max_length),
		boost::asio::bind_executor(strand_,
			[this, self](boost::system::error_code ec, size_t length) {
				if (!ec && length > 0) {
					for (int i = strlen(data_) - 1; i >= 0; i--) {
						send_object += (data_[i] - '0') * pow(10, strlen(data_) - 1 - i);
					}
					comment_time = getCurrentDateTime();

					string confirm_msg = "object ok";
					write_message(confirm_msg, [this, self]() {
						send_comment_content();
						});
				}
				else {
					handle_error("object failed" + (ec ? ec.message() : "连接关闭"));
				}
			}
		)
	);
}
void Comment::send_comment_content() {
	auto self = std::static_pointer_cast<Comment>(shared_from_this());
	memset(data_, '\0', max_length);
	socket_.async_read_some(
		boost::asio::buffer(data_, max_length),
		boost::asio::bind_executor(strand_,
			[this, self](boost::system::error_code ec, size_t length) {
				if (!ec && length > 0) {
					sql::Connection* con = create_connection();
					comment_content = data_;
					comment_content = gbk_to_utf8(comment_content);

					std::unique_ptr<sql::PreparedStatement> query_stmt(con->prepareStatement(
						"SELECT * FROM account WHERE account_name = ?"
					));
					query_stmt->setString(1, username_);
					unique_ptr<sql::ResultSet> res1(query_stmt->executeQuery());
					if (res1->next()) {
						user_id_ = res1->getInt("user_id");
					}

					std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
						"INSERT INTO comment(send_user_id, send_time, send_object, content) VALUES(?, ?, ?, ?)"
					));

					pstmt->setInt(1, user_id_);
					pstmt->setString(2, comment_time);
					pstmt->setInt(3, send_object);
					pstmt->setString(4, comment_content);
					pstmt->executeUpdate();

					delete con;

					string confirm_msg = "content ok";
					write_message(confirm_msg, [this, self]() {
						read_operation();
						});
				}
				else {
					handle_error("content failed" + (ec ? ec.message() : "连接关闭"));
				}
			}
		)
	);
}

void Comment::view_comment() {
    auto self = std::static_pointer_cast<Comment>(shared_from_this());
    memset(data_, '\0', max_length);

    socket_.async_read_some(
        boost::asio::buffer(data_, max_length),
        boost::asio::bind_executor(strand_,
            [this, self](boost::system::error_code ec, size_t length) {
                if (!ec && length > 0) {
                    string post_id_str(data_);

                    try {
                        int post_id = std::stoi(post_id_str);

                        sql::Connection* con = create_connection();

                        std::unique_ptr<sql::PreparedStatement> comments_stmt(con->prepareStatement(
                            "SELECT * from comment where send_object = ?"
                        ));
                        comments_stmt->setInt(1, post_id);
                        std::unique_ptr<sql::ResultSet> comments_res(comments_stmt->executeQuery());

                        string comments_data = "";
                        bool has_comments = false;

                        while (comments_res->next()) {
                            has_comments = true;
                            string comment_id = std::to_string(comments_res->getInt("comment_id"));
                            string content = comments_res->getString("content");
                            string send_time = comments_res->getString("send_time");
                            int author_id = comments_res->getInt("send_user_id");

                            std::unique_ptr<sql::PreparedStatement> name_stmt(con->prepareStatement(
                                "SELECT * FROM account where user_id = ?"
                            ));
                            name_stmt->setInt(1, author_id);
                            std::unique_ptr<sql::ResultSet> name_res(name_stmt->executeQuery());
                            std::string author_name;
                            if (name_res->next()) {
                                 author_name = name_res->getString("account_name");
                            }
                            
                            content = utf8_to_gbk(content);
                            comments_data += author_name + "|" + send_time + "|" + content + "\n";
                            /*
                            comments_data += "author:" + author_name + "\n";
                            comments_data += "time:" + send_time + "\n";
                            comments_data += "content:" + content + "\n";
                            comments_data += "---\n";
                            */
                        }

                        delete con;
                        write_message(comments_data, [this, self]() {
                            read_operation();
                            });

                    }
                    catch (std::exception& e) {
                        string error_msg = "invalid_post_id";
                        cout << e.what();
                        write_message(error_msg, [this, self]() {
                            read_operation();
                            });
                    }
                }
                else {
                    handle_error("接收帖子ID时错误: " + (ec ? ec.message() : "连接关闭"));
                }
            }
        )
    );
}
/*
void Comment::get_post_comments(int post_id) {
    auto self = std::static_pointer_cast<Comment>(shared_from_this());

    try {
        sql::Connection* con = create_connection();

        // 查询评论总数
        std::unique_ptr<sql::PreparedStatement> count_stmt(con->prepareStatement(
            "SELECT COUNT(*) as comment_count FROM comment WHERE send_object = ?"
        ));
        count_stmt->setInt(1, post_id);
        std::unique_ptr<sql::ResultSet> count_res(count_stmt->executeQuery());

        int comment_count = 0;
        if (count_res->next()) {
            comment_count = count_res->getInt("comment_count");
        }

        // 查询所有评论详情
        std::unique_ptr<sql::PreparedStatement> comments_stmt(con->prepareStatement(
            "SELECT c.comment_id, c.content, c.send_time, a.account_name "
            "FROM comment c "
            "JOIN account a ON c.send_user_id = a.user_id "
            "WHERE c.send_object = ? "
            "ORDER BY c.send_time ASC"
        ));
        comments_stmt->setInt(1, post_id);
        std::unique_ptr<sql::ResultSet> comments_res(comments_stmt->executeQuery());

        // 构建响应数据
        string comments_data = "COMMENTS_DATA\n";
        comments_data += "comment_sum:" + std::to_string(comment_count) + "\n";
        comments_data += "COMMENTS_LIST\n";

        bool has_comments = false;
        while (comments_res->next()) {
            has_comments = true;
            string comment_id = std::to_string(comments_res->getInt("comment_id"));
            string content = comments_res->getString("content");
            string send_time = comments_res->getString("send_time");
            string author = comments_res->getString("account_name");

            // 将UTF-8转换为GBK（如果需要）
            content = utf8_to_gbk(content);

            comments_data += "author:" + author + "\n";
            comments_data += "time:" + send_time + "\n";
            comments_data += "content:" + content + "\n";
            comments_data += "---\n";
        }

        if (!has_comments) {
            comments_data += "暂无评论\n";
        }

        delete con;

        // 发送评论数据
        write_message(comments_data, [this, self]() {
            read_operation();
            });

    }
    catch (sql::SQLException& e) {
        string error_msg = "database_error:" + string(e.what());
        write_message(error_msg, [this, self]() {
            read_operation();
            });
    }
    catch (std::exception& e) {
        string error_msg = "system_error:" + string(e.what());
        write_message(error_msg, [this, self]() {
            read_operation();
            });
    }
}
*/