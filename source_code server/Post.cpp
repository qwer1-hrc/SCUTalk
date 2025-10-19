#include "Post.h"
#include "tool_func.h"

void Post::send_post_like()
{
	auto self = std::static_pointer_cast<Post>(shared_from_this());
	memset(data_, '\0', max_length);
	socket_.async_read_some(
		boost::asio::buffer(data_, max_length),
		boost::asio::bind_executor(strand_,
			[this, self](boost::system::error_code ec, size_t length) {
				if (!ec && length > 0) {
					sql::Connection* con = create_connection();

					int post_id = 0;
					for (int i = strlen(data_) - 1; i >= 0; i--) {
						post_id += (data_[i] - '0') * pow(10, strlen(data_) - 1 - i);
					}

					std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
						"UPDATE postlist SET like_num = like_num + 1 WHERE post_id= ? "
					));
					pstmt->setInt(1, post_id);
					pstmt->executeUpdate();

					string confirm_msg = "已编辑点赞";
					write_message(confirm_msg, [this, self]() {
						read_operation();
						});
				}
				else {
					handle_error("读取点赞时出错: " + (ec ? ec.message() : "连接关闭"));
				}
			}
		)
	);
}
void Post::read_post_info()
{
	auto self = std::static_pointer_cast<Post>(shared_from_this());
	memset(data_, '\0', max_length);

	socket_.async_read_some(
		boost::asio::buffer(data_, max_length),
		boost::asio::bind_executor(strand_,
			[this, self](boost::system::error_code ec, size_t length) {
				if (!ec && length > 0) {
					post_title = data_;
					pub_time = getCurrentDateTime();
					file_time = pub_time.substr(0, 4) + pub_time.substr(5, 2) + pub_time.substr(8, 2);
					cout << "接收到帖子题目: " << post_title << endl;
					cout << "帖子发送时间" << pub_time << endl;
					post_title = gbk_to_utf8(post_title);

					string confirm_msg = "已输入题目，请编写帖子内容";
					write_message(confirm_msg, [this, self]() {
						read_post_content_text();
						});
				}
				else {
					handle_error("读取帖子题目时出错: " + (ec ? ec.message() : "连接关闭"));
				}
			}
		)
	);
}
void Post::read_post_content_text() {
	auto self = std::static_pointer_cast<Post>(shared_from_this());
	memset(data_, '\0', max_length);

	socket_.async_read_some(
		boost::asio::buffer(data_, max_length),
		boost::asio::bind_executor(strand_,
			[this, self](boost::system::error_code ec, size_t length) {
				if (!ec && length > 0) {
					post_content = data_;
					cout << "已收到文字内容" << endl;
					post_content = gbk_to_utf8(post_content);

					string confirm_msg = "已编写文字内容，请选择是否传输图片";
					write_message(confirm_msg, [this, self]() {
						read_image_request();
						});
				}
				else {
					handle_error("读取帖子文字内容时出错: " + (ec ? ec.message() : "连接关闭"));
				}
			}
		)
	);
}
void Post::read_image_request() {
	auto self = std::static_pointer_cast<Post>(shared_from_this());
	memset(data_, '\0', max_length);

	socket_.async_read_some(
		boost::asio::buffer(data_, max_length),
		boost::asio::bind_executor(strand_,
			[this, self](boost::system::error_code ec, size_t length) {
				if (!ec && length > 0) {
					string response(data_);
					if (response == "yes") {
						
						std::filesystem::path dir_path = "images/" + username_ + "/" + file_time;
						std::filesystem::create_directories(dir_path);

						string ready_msg = "ready_for_image";
						write_message(ready_msg, [this, self]() {
							read_post_content_images();
							});
					}
					else {
						// 不需要图片，保存帖子文本内容到数据库
						try {
							sql::Connection* con = create_connection();

							//获取用户名对应的id
							std::unique_ptr<sql::PreparedStatement> query_stmt(con->prepareStatement(
								"SELECT * FROM account WHERE account_name = ?"
							));
							query_stmt->setString(1, username_);
							unique_ptr<sql::ResultSet> res1(query_stmt->executeQuery());
							if (res1->next()) {
								user_id_ = res1->getInt("user_id");
							}

							// 保存帖子基本信息
							std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
								"INSERT INTO postlist(post_user_id, title, content, pub_time) VALUES(?, ?, ?, ?)"
							));
							
							pstmt->setInt(1, user_id_);
							pstmt->setString(2, post_title);
							pstmt->setString(3, post_content);
							pstmt->setString(4, pub_time);
							pstmt->executeUpdate();

							delete con;

							string success_msg = "帖子发布成功";
							write_message(success_msg, [this, self]() {
								read_operation();
								});
						}
						catch (sql::SQLException& e) {
							string error_msg = "数据库错误: " + string(e.what());
							write_message(error_msg, [this, self]() {
								read_operation();
								});
						}
					}
				}
				else {
					handle_error("读取图片请求时错误: " + (ec ? ec.message() : "连接关闭"));
				}
			}
		)
	);
}

void Post::read_post_content_images() {
	auto self = std::static_pointer_cast<Post>(shared_from_this());

	// 首先读取图片元数据
	memset(data_, '\0', max_length);
	socket_.async_read_some(
		boost::asio::buffer(data_, max_length),
		boost::asio::bind_executor(strand_,
			[this, self](boost::system::error_code ec, size_t length) {
				if (!ec && length > 0) {
					
					string metadata(data_);
					size_t delimiter_pos = metadata.find(':');
					if (delimiter_pos == string::npos) {
						string error_msg = "图片元数据格式错误";
						write_message(error_msg, [this, self]() {
							read_operation();
							});
						return;
					}

					string image_name = metadata.substr(0, delimiter_pos);
					size_t image_size = std::stoul(metadata.substr(delimiter_pos + 1));

					// 确认准备接收
					string ready_msg = "ready_to_receive:" + std::to_string(image_size);
					write_message(ready_msg, [this, self, image_name, image_size]() {
						
						std::filesystem::path image_path = "images/" + username_ + "/" + file_time + "/" + image_name;
						images_path.push_back(image_path.string());

						// 创建文件
						std::ofstream image_file(image_path, std::ios::binary);
						if (!image_file) {
							string error_msg = "无法创建图片文件";
							write_message(error_msg, [this, self]() {
								read_operation();
								});
							return;
						}

						
						size_t bytes_received = 0;
						receive_image_data_detail(image_file, image_size, bytes_received);
						});
				}
				else {
					handle_error("读取图片元数据时错误: " + (ec ? ec.message() : "连接关闭"));
				}
			}
		)
	);
}

void Post::receive_image_data_detail(std::ofstream& image_file, size_t total_size, size_t bytes_received) {
	auto self = std::static_pointer_cast<Post>(shared_from_this());

	std::shared_ptr<std::ofstream> file_ptr =
		std::make_shared<std::ofstream>(std::move(image_file));

	// 接收图片数据块
	socket_.async_read_some(
		boost::asio::buffer(data_image, image_length),
		boost::asio::bind_executor(strand_,
			[this, self, file_ptr, total_size, bytes_received](boost::system::error_code ec, size_t length) {
				if (!ec && length > 0) {
					// 写入接收到的数据块
					file_ptr->write(data_image, length);

					size_t new_bytes_received = bytes_received + length;
					cout << "已接收: " << new_bytes_received << "/" << total_size << " 字节" << endl;

					// 检查是否已接收完全部数据
					if (new_bytes_received >= total_size) {
						// 图片接收完成
						file_ptr->flush(); // 确保所有数据都写入磁盘
						file_ptr->close();

						string complete_msg = "image_received";
						write_message(complete_msg, [this, self]() {
							// 检查是否还有更多图片
							read_more_images();
							});
					}
					else {
						// 继续接收剩余数据
						receive_image_data_detail(*file_ptr, total_size, new_bytes_received);
					}
				}
				else {
					file_ptr->close();
					handle_error("接收图片数据时错误: " + (ec ? ec.message() : "连接关闭"));
				}
			}
		)
	);
}

void Post::read_more_images() {
	auto self = std::static_pointer_cast<Post>(shared_from_this());
	memset(data_, '\0', max_length);

	socket_.async_read_some(
		boost::asio::buffer(data_, max_length),
		boost::asio::bind_executor(strand_,
			[this, self](boost::system::error_code ec, size_t length) {
				if (!ec && length > 0) {
					string response(data_);
					if (response == "more_images") {
						// 客户端有更多图片要发送
						string ready_msg = "ready_for_next_image";
						write_message(ready_msg, [this, self]() {
							read_post_content_images();
							});
					}
					else {
						// 所有图片接收完成，保存帖子信息到数据库
						try {
							sql::Connection* con = create_connection();

							//获取用户名对应的id
							std::unique_ptr<sql::PreparedStatement> query_stmt(con->prepareStatement(
								"SELECT * FROM account WHERE account_name = ?"
							));
							query_stmt->setString(1, username_);
							unique_ptr<sql::ResultSet> res1(query_stmt->executeQuery());
							if (res1->next()) {
								user_id_ = res1->getInt("user_id");
							}

							std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
								"INSERT INTO postlist(post_user_id, title, content, pub_time) VALUES(?, ?, ?, ?)"
							));
							pstmt->setInt(1, user_id_);
							pstmt->setString(2, post_title);
							pstmt->setString(3, post_content);
							pstmt->setString(4, pub_time);
							pstmt->executeUpdate();

							std::unique_ptr<sql::Statement> stmt(con->createStatement());
							std::unique_ptr<sql::ResultSet> res2(stmt->executeQuery("SELECT * FROM postlist ORDER BY post_id DESC LIMIT 1"));
							int post_id = 0;
							if (res2->next()) {
								post_id = res2->getInt("post_id");
							}

							for (const auto& path : images_path) {
								std::unique_ptr<sql::PreparedStatement> img_stmt(con->prepareStatement(
									"INSERT INTO postimage(post_id, path) VALUES(?, ?)"
								));
								img_stmt->setInt(1, post_id);
								img_stmt->setString(2, path);
								img_stmt->executeUpdate();
							}

							delete con;

							string success_msg = "帖子发布成功";
							write_message(success_msg, [this, self]() {
								images_path.clear();
								read_operation();
								});
						}
						catch (sql::SQLException& e) {
							string error_msg = "数据库错误: " + string(e.what());
							write_message(error_msg, [this, self]() {
								images_path.clear();
								read_operation();
								});
						}
					}
				}
				else {
					handle_error("检查更多图片时错误: " + (ec ? ec.message() : "连接关闭"));
				}
			}
		)
	);
}
void Post::read_operation()
{
	auto self = std::static_pointer_cast<Post>(shared_from_this());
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