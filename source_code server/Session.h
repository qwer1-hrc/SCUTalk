#pragma once
#include <mysql_driver.h>
#include <mysql_connection.h>
#include <cppconn/statement.h>
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <cppconn/exception.h>
#include <iostream>
#include <boost/asio.hpp>
#include <memory>
#include <string>
#include <functional>

using boost::asio::ip::tcp;
const int max_length = 1024;
using namespace std;

// 会话类
class Session : public std::enable_shared_from_this<Session> {
public:
    Session(boost::asio::io_context& io_context)
        : socket_(io_context), strand_(io_context.get_executor()) {
    }

    virtual ~Session() {
        try {
            if (socket_.is_open()) {
                socket_.close();
            }
        }
        catch (...) {
            // 无异常不进行额外处理
        }
    }

    tcp::socket& socket() {
        return socket_;
    }

    void start();

protected: 
    void write_message(const string& message, std::function<void()> callback); 
    virtual void read_operation();
    void handle_error(const string& error_msg);
    sql::Connection* create_connection();


    tcp::socket socket_;
    using executor_type = boost::asio::io_context::executor_type;
    boost::asio::strand<executor_type> strand_;
    char data_[max_length];
    int error_count_ = 0;

    string username_;
    int user_id_ = 0;
};