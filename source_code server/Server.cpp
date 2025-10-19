#include "Server.h"

void Server::start_accept() {
    SessionPtr new_session = make_shared<View>(io_context_);

    acceptor_.async_accept(
        new_session->socket(),
        [this, new_session](boost::system::error_code ec) {
            if (!ec) {
                cout << "新客户端连接" << endl;
                new_session->start();
            }
            else {
                cerr << "接受连接失败: " << ec.message() << endl;
            }

            start_accept();
        }
    );
}