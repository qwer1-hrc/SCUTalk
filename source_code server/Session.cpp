#include"Session.h"

sql::Connection* Session::create_connection() {
    sql::mysql::MySQL_Driver* driver = sql::mysql::get_mysql_driver_instance();
    sql::Connection* con = driver->connect("tcp://127.0.0.1:3306", "root", "123456");
    con->setSchema("scutalk");
    return con;
}

void Session::start()
{
    username_ = " ";
    error_count_ = 0;
    read_operation();
}

void Session::read_operation()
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

                    if (op_str == "exit") {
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

void Session::write_message(const string& message, std::function<void()> callback) {
    auto self = shared_from_this();

    boost::asio::async_write(
        socket_,
        boost::asio::buffer(message, message.length()),
        boost::asio::bind_executor(strand_,
            [this, self, callback](boost::system::error_code ec, size_t /*length*/) {
                if (!ec) {
                    callback();
                }
                else {
                    handle_error("写入消息时出错: " + ec.message());
                }
            }
        )
    );
}

void Session::handle_error(const string& error_msg) {
    //cerr << error_msg << endl;
    error_count_++;

    if (error_count_ > 3 || !socket_.is_open()) {
        cout << "会话结束: " << error_msg << endl;
        if (socket_.is_open()) {
            socket_.close();
        }
    }
    else {
        read_operation();
    }
}