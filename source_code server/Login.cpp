#include "Login.h"

void Login::read_operation()
{
    auto self = shared_from_this();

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
                    handle_error("读取操作时出错: " + (ec ? ec.message() : "连接关闭"));
                }
            }
        )
    );
}

void Login::start_login() {
    memset(data_, '\0', max_length);
    read_username_for_login();
}

void  Login::read_username_for_login() {
    auto self = std::static_pointer_cast<Login>(shared_from_this());

    socket_.async_read_some(
        boost::asio::buffer(data_, max_length),
        boost::asio::bind_executor(strand_,
            [this, self](boost::system::error_code ec, size_t length) {
                if (!ec && length > 0) {
                    username_buf_ = data_;
                    cout << "接收到用户名: " << username_buf_ << endl;

                    string confirm_msg = "用户名已接收，请输入密码";
                    write_message(confirm_msg, [this, self]() {
                        read_password_for_login();
                        });
                }
                else {
                    handle_error("读取用户名时出错: " + (ec ? ec.message() : "连接关闭"));
                }
            }
        )
    );
}

void Login::read_password_for_login() {
    auto self = std::static_pointer_cast<Login>(shared_from_this());

    memset(data_, '\0', max_length);
    socket_.async_read_some(
        boost::asio::buffer(data_, max_length),
        boost::asio::bind_executor(strand_,
            [this, self](boost::system::error_code ec, size_t length) {
                if (!ec && length > 0) {
                    password_buf_ = data_;
                    cout << "接收到密码，正在验证..." << endl;

                    try {
                        sql::Connection* con = create_connection();
                        unique_ptr<sql::PreparedStatement> login_stmt(
                            con->prepareStatement("SELECT * FROM account WHERE account_name = ? AND password = ?")
                        );

                        login_stmt->setString(1, username_buf_);
                        login_stmt->setString(2, password_buf_);
                        unique_ptr<sql::ResultSet> res(login_stmt->executeQuery());

                        string response;
                        if (res->next()) {
                            response = "Login success";
                            cout << "用户 " << username_buf_ << " 登录成功" << endl;
                            username_ = username_buf_;
                        }
                        else {
                            response = "Login fail";
                            cout << "用户 " << username_buf_ << " 登录失败" << endl;
                        }

                        delete con;

                        write_message(response, [this, self]() {
                            read_operation();
                            });
                    }
                    catch (sql::SQLException& e) {
                        string error_msg = "服务器数据库错误: " + string(e.what());
                        write_message(error_msg, [this, self]() {
                            read_operation();
                            });
                    }
                }
                else {
                    handle_error("读取密码时出错: " + (ec ? ec.message() : "连接关闭"));
                }
            }
        )
    );
}

void  Login::start_register() {
    memset(data_, '\0', max_length);
    read_username_for_register();
}

void  Login::read_username_for_register() {
    auto self = std::static_pointer_cast<Login>(shared_from_this());

    socket_.async_read_some(
        boost::asio::buffer(data_, max_length),
        boost::asio::bind_executor(strand_,
            [this, self](boost::system::error_code ec, size_t length) {
                if (!ec && length > 0) {
                    username_buf_ = data_;
                    cout << "接收到注册用户名: " << username_buf_ << endl;

                    try {
                        sql::Connection* con = create_connection();
                        unique_ptr<sql::PreparedStatement> check_stmt(
                            con->prepareStatement("SELECT * FROM account WHERE account_name = ?")
                        );

                        check_stmt->setString(1, username_buf_);
                        unique_ptr<sql::ResultSet> res(check_stmt->executeQuery());

                        if (res->next()) {
                            delete con;
                            string error_msg = "failed:account exist";
                            write_message(error_msg, [this, self]() {
                                read_operation();
                                });
                            cout << "注册失败：用户名 " << username_buf_ << " 已存在" << endl;
                        }
                        else {
                            delete con;
                            //read_phone_for_register();
                            string confirm_msg = "用户名可用，请输入手机号";
                            write_message(confirm_msg, [this, self]() {
                                read_phone_for_register();
                                });
                        }
                    }
                    catch (sql::SQLException& e) {
                        string error_msg = "服务器数据库错误: " + string(e.what());
                        write_message(error_msg, [this, self]() {
                            read_operation();
                            });
                    }
                }
                else {
                    handle_error("读取注册用户名时出错: " + (ec ? ec.message() : "连接关闭"));
                }
            }
        )
    );
}

void  Login::read_phone_for_register() {
    auto self = std::static_pointer_cast<Login>(shared_from_this());

    memset(data_, '\0', max_length);
    socket_.async_read_some(
        boost::asio::buffer(data_, max_length),
        boost::asio::bind_executor(strand_,
            [this, self](boost::system::error_code ec, size_t length) {
                if (!ec && length > 0) {
                    phone_buf_ = data_;
                    cout << "接收到手机号: " << phone_buf_ << endl;

                    string phone_confirm = "手机号已接收，请输入密码";
                    write_message(phone_confirm, [this, self]() {
                        read_password_for_register();
                        });
                }
                else {
                    handle_error("读取手机号时出错: " + (ec ? ec.message() : "连接关闭"));
                }
            }
        )
    );
}

void  Login::read_password_for_register() {
    auto self = std::static_pointer_cast<Login>(shared_from_this());

    memset(data_, '\0', max_length);
    socket_.async_read_some(
        boost::asio::buffer(data_, max_length),
        boost::asio::bind_executor(strand_,
            [this, self](boost::system::error_code ec, size_t length) {
                if (!ec && length > 0) {
                    password_buf_ = data_;
                    cout << "接收到密码，正在注册..." << endl;

                    try {
                        sql::Connection* con = create_connection();
                        unique_ptr<sql::PreparedStatement> register_stmt(
                            con->prepareStatement("INSERT INTO account (telephone, account_name, password) VALUES (?, ?, ?)")
                        );

                        register_stmt->setString(1, phone_buf_);
                        register_stmt->setString(2, username_buf_);
                        register_stmt->setString(3, password_buf_);
                        register_stmt->executeUpdate();

                        delete con;

                        string success_msg = "Register success";
                        write_message(success_msg, [this, self]() {
                            read_operation();
                            });
                        cout << "用户 " << username_buf_ << " 注册成功" << endl;
                    }
                    catch (sql::SQLException& e) {
                        string fail_msg = "注册失败：数据库错误 - " + string(e.what());
                        write_message(fail_msg, [this, self]() {
                            read_operation();
                            });
                        cout << "注册失败：" << e.what() << endl;
                    }
                }
                else {
                    handle_error("读取注册密码时出错: " + (ec ? ec.message() : "连接关闭"));
                }
            }
        )
    );
}