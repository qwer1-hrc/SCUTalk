#pragma once
#include <memory>
#include <iostream>
#include "Login.h"
#include "Post.h"
#include "Comment.h"
#include "View.h"

using namespace std;
using boost::asio::ip::tcp;

// 服务器类，处理新连接
class Server {
public:
    using SessionPtr = std::shared_ptr<View>;
    Server(boost::asio::io_context& io_context, short port)//上下文服务只能进行拷贝构造
        : io_context_(io_context),
        acceptor_(io_context, tcp::endpoint(tcp::v4(), port)) 
    {
        start_accept();
    }
private:
    void start_accept();

    boost::asio::io_context& io_context_;
    boost::asio::ip::tcp::acceptor acceptor_;
};