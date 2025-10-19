#include "View.h"
#include "tool_func.h"
#include "recommend.h"

void View::read_operation() {
    auto self = std::static_pointer_cast<View>(shared_from_this());
    memset(data_, '\0', max_length);

    socket_.async_read_some(
        boost::asio::buffer(data_, max_length),
        boost::asio::bind_executor(strand_,
            [this, self](boost::system::error_code ec, size_t length) {
                if (!ec && length > 0) {
                    string op_str(data_);
                    cout << "客户端操作: " << op_str << endl;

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
                    else if (op_str == "comment") {
                        send_comment_object();
                    }
                    else if (op_str == "view_comments") {
                        view_comment();
                    }
                    else if (op_str == "view_posts") {
                        send_posts_list();
                    }
                    else if (op_str == "view_detail") {
                        send_post_detail();
                    }
                    else if (op_str == "request_images") {
                        send_post_images();
                    }
                    else if (op_str == "recommend") {
                        send_recommend_list();
                    }
                    else if (op_str == "exit") {
                        if (username_ != " ") {
                            cout << "用户《" << username_ << " 》已退出" << endl;
                        }
                        socket_.close();
                    }
                    else {
                        // 未知操作
                        string error_msg = "未知操作命令";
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
void View::send_posts_list(bool ifonly,int begin,int end) {
    auto self = std::static_pointer_cast<View>(shared_from_this());

    try {
        sql::Connection* con = create_connection();
 
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "SELECT p.post_id, a.account_name, p.title, p.pub_time, p.like_num "
            "FROM postlist p "
            "JOIN account a ON p.post_user_id = a.user_id "
            "ORDER BY p.pub_time DESC"
        ));

        std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());

        string posts_data = "";
        bool has_posts = false;

        while (res->next()) {
            has_posts = true;
            string post_id = std::to_string(res->getInt("post_id"));
            string author = res->getString("account_name");
            string title = res->getString("title");
            string pub_time = res->getString("pub_time");
            string like_num = std::to_string(res->getInt("like_num"));

            posts_data += post_id + "|" + author + "|" + title + "|" + pub_time + "|" + like_num + "\n";
        }

        delete con;

        if (!has_posts) {
            string no_posts_msg = "no_posts";
            write_message(no_posts_msg, [this, self]() {
                read_operation();
                });
        }
		else if (ifonly == 1) {
			write_message(posts_data, [this, self]() {
				read_operation();
				});
		}
        else {
            write_message(posts_data, [this, self]() {
                send_post_detail();
                });
        }
    }
    catch (sql::SQLException& e) {
        string error_msg = "数据库错误: " + string(e.what());
        write_message(error_msg, [this, self]() {
            read_operation();
            });
    }
}

void View::send_post_detail() {
    auto self = std::static_pointer_cast<View>(shared_from_this());
    memset(data_, '\0', max_length);

    socket_.async_read_some(
        boost::asio::buffer(data_, max_length),
        boost::asio::bind_executor(strand_,
            [this, self](boost::system::error_code ec, size_t length) {
                if (!ec && length > 0) {
                    string response(data_);

                    if (response == "back") {
                        // 返回主菜单
                        read_operation();
                        return;
                    }

                    try {
                        sql::Connection* con = create_connection();

                        selected_post_id = std::stoi(response);
                        std::string history_time = getCurrentDateTime();
						cout << "用户《" << username_ << "》查看帖子ID: " << selected_post_id << endl;
						
                        std::unique_ptr<sql::PreparedStatement> query_stmt(con->prepareStatement(
                            "SELECT * FROM account WHERE account_name = ?"
                        ));
                        query_stmt->setString(1, username_);
                        unique_ptr<sql::ResultSet> res1(query_stmt->executeQuery());
                        if (res1->next()) {
                            user_id_ = res1->getInt("user_id");
                        }
                        
                        std::unique_ptr<sql::PreparedStatement> stmt(con->prepareStatement(
							"INSERT INTO history (post_id, user_id, time) VALUES (?, ?, ?)"
                        ));
						stmt->setInt(1, selected_post_id);
						stmt->setInt(2, user_id_);
						stmt->setString(3, history_time);
                        stmt->executeUpdate();

                        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
                            "SELECT p.title, p.content, p.pub_time, p.like_num, a.account_name "
                            "FROM postlist p "
                            "JOIN account a ON p.post_user_id = a.user_id "
                            "WHERE p.post_id = ?"
                        ));
                        pstmt->setInt(1, selected_post_id);

                        std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());

                        if (res->next()) {
                            string title = res->getString("title");
                            string content = res->getString("content");
                            string pub_time = res->getString("pub_time");
                            int like_num = res->getInt("like_num");
                            string author = res->getString("account_name");


                            // 检查是否有图片
                            std::unique_ptr<sql::PreparedStatement> img_pstmt(con->prepareStatement(
                                "SELECT path FROM postimage WHERE post_id = ?"
                            ));
                            img_pstmt->setInt(1, selected_post_id);
                            std::unique_ptr<sql::ResultSet> img_res(img_pstmt->executeQuery());

                            current_post_images.clear();
                            while (img_res->next()) {
                                current_post_images.push_back(img_res->getString("path"));
                            }

                            string post_detail = "POST_DETAIL\n";
                            post_detail += "title: " + title + "\n";
                            post_detail += "author: " + author + "\n";
                            post_detail += "publish time: " + pub_time + "\n";
                            post_detail += "like num: " + std::to_string(like_num) + "\n";
                            post_detail += "content: " + content + "\n";

                            if (!current_post_images.empty()) {
                                post_detail += "HAS_IMAGES\n";
                                post_detail += "图片数量: " + std::to_string(current_post_images.size());
                            }

                            write_message(post_detail, [this, self]() {
                                read_operation();
                                });
                        }
                        else {
                            string error_msg = "帖子不存在";
                            write_message(error_msg, [this, self]() {
                                read_operation();
                                });
                        }

                        delete con;
                    }
                    catch (std::exception& e) {
                        string error_msg = "无效的帖子ID";
                        write_message(error_msg, [this, self]() {
                            read_operation();
                            });
                    }
                }
                else {
                    handle_error("读取帖子ID时错误: " + (ec ? ec.message() : "连接关闭"));
                }
            }
        )
    );
}

void View::send_post_images() {
    auto self = std::static_pointer_cast<View>(shared_from_this());

    if (current_post_images.empty()) {
        string no_images_msg = "no_images";
        write_message(no_images_msg, [this, self]() {
            read_operation();
            });
        return;
    }

    // 发送图片数量
    string image_count_msg = "image_count:" + std::to_string(current_post_images.size());
    write_message(image_count_msg, [this, self]() {
        memset(data_, '\0', max_length);
        socket_.async_read_some(
            boost::asio::buffer(data_, max_length),
            boost::asio::bind_executor(strand_,
                [this, self](boost::system::error_code ec, size_t length) {
                    if (!ec && length > 0) {
                        string response(data_);
                        if (response == "ready_for_images") {
                            current_image_index = 0;
                            send_image_data(current_post_images[current_image_index]);
                        }
                        else {
                            read_operation();
                        }
                    }
                    else {
                        handle_error("等待客户端准备时错误: " + (ec ? ec.message() : "连接关闭"));
                    }
                }
            )
        );
        });
}

void View::send_image_data(const string& image_path) {
    auto self = std::static_pointer_cast<View>(shared_from_this());

    // 检查文件是否存在
    std::ifstream test_file(image_path, std::ios::binary);
    if (!test_file) {
        cout << "图片文件不存在: " << image_path << endl;

        current_image_index++;
        if (current_image_index < current_post_images.size()) {
            send_image_data(current_post_images[current_image_index]);
        }
        else {
            string all_sent_msg = "all_images_sent";
            write_message(all_sent_msg, [this, self]() {
                read_operation();
                });
        }
        return;
    }

    // 获取文件大小
    test_file.seekg(0, std::ios::end);
    std::streamsize file_size = test_file.tellg();
    test_file.close();

    // 提取文件名
    std::filesystem::path path_obj(image_path);
    string filename = path_obj.filename().string();

    // 发送图片元数据
    string metadata = filename + ":" + std::to_string(file_size);
    write_message(metadata, [this, self, image_path, file_size]() {
        memset(data_, '\0', max_length);
        socket_.async_read_some(
            boost::asio::buffer(data_, max_length),
            boost::asio::bind_executor(strand_,
                [this, self, image_path, file_size](boost::system::error_code ec, size_t length) {
                    if (!ec && length > 0) {
                        string response(data_);
                        if (response.find("ready_to_receive:") == 0) {
                            send_image_sync(image_path, file_size);
                        }
                        else {
                            read_operation();
                        }
                    }
                    else {
                        handle_error("等待接收图片准备时错误: " + (ec ? ec.message() : "连接关闭"));
                    }
                }
            )
        );
        });
}

void View::send_image_sync(const string& image_path, std::streamsize file_size) {
    auto self = std::static_pointer_cast<View>(shared_from_this());

    try {
        std::ifstream image_file(image_path, std::ios::binary);
        if (!image_file.is_open()) {
            cout << "无法打开文件: " << image_path << endl;
            handle_next_image();
            return;
        }

        cout << "开始发送图片: " << image_path << " (大小: " << file_size << " 字节)" << endl;

        // 创建缓冲区
        const size_t buffer_size = 8192;
        std::vector<char> buffer(buffer_size);
        size_t bytes_sent = 0;

        while (bytes_sent < static_cast<size_t>(file_size) && image_file.good()) {
            // 计算本次要读取的字节数
            size_t remaining = static_cast<size_t>(file_size) - bytes_sent;
            size_t to_read = std::min(buffer_size, remaining);

            image_file.read(buffer.data(), to_read);
            std::streamsize bytes_read = image_file.gcount();

            if (bytes_read > 0) {
                boost::system::error_code ec;
                size_t bytes_written = boost::asio::write(
                    socket_,
                    boost::asio::buffer(buffer.data(), bytes_read),
                    ec
                );

                if (ec) {
                    cout << "发送图片数据时出错: " << ec.message() << endl;
                    image_file.close();
                    handle_error("发送图片数据时出错: " + ec.message());
                    return;
                }

                bytes_sent += bytes_written;
                cout << "已发送: " << bytes_sent << "/" << file_size << " 字节 ("
                    << std::fixed << std::setprecision(2)
                    << (static_cast<double>(bytes_sent) / file_size * 100.0) << "%)" << endl;
            }
            else {
                cout << "读取文件数据出错" << endl;
                break;
            }
        }

        image_file.close();

        if (bytes_sent == static_cast<size_t>(file_size)) {
            cout << "图片发送完成: " << image_path << endl;

            // 等待客户端确认接收完成
            wait_for_image_confirmation();
        }
        else {
            cout << "图片发送不完整: " << bytes_sent << "/" << file_size << " 字节" << endl;
            handle_next_image();
        }
    }
    catch (std::exception& e) {
        cout << "发送图片时发生异常: " << e.what() << endl;
        handle_error("发送图片时发生异常: " + string(e.what()));
    }
}

void View::wait_for_image_confirmation() {
    auto self = std::static_pointer_cast<View>(shared_from_this());

    // 等待客户端确认
    memset(data_, '\0', max_length);
    socket_.async_read_some(
        boost::asio::buffer(data_, max_length),
        boost::asio::bind_executor(strand_,
            [this, self](boost::system::error_code ec, size_t length) {
                if (!ec && length > 0) {
                    string response(data_);
                    cout << "客户端确认: " << response << endl;

                    // 无论客户端发送什么确认消息，都继续下一张图片
                    handle_next_image();
                }
                else {
                    handle_error("等待图片确认时错误: " + (ec ? ec.message() : "连接关闭"));
                }
            }
        )
    );
}

void View::handle_next_image() {
    auto self = std::static_pointer_cast<View>(shared_from_this());

    // 发送下一张图片或结束
    current_image_index++;
    if (current_image_index < current_post_images.size()) {
        cout << "准备发送下一张图片 (" << (current_image_index + 1) << "/" << current_post_images.size() << ")" << endl;
        send_image_data(current_post_images[current_image_index]);
    }
    else {
        cout << "所有图片发送完毕" << endl;
		read_operation();
    }
}