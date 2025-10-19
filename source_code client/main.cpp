#include "ConnectionTest0.h"
#include <QtWidgets/QApplication>
#include "head.h"
#include <asio.hpp>
#include <fstream>
#include <iostream>
#include <string>
using namespace std;

string spassword;
string sphone;
string sid;
string rpassword;
string rphone;
string rid;

int openWidget(int argc, char* argv[], std::shared_ptr<asio::ip::tcp::socket> sock)
{
    QApplication a(argc, argv);
    ConnectionTest0 w;
    w.setSocket(sock);
    w.setWindowTitle("ScuTalk Login");
    w.show();
    return a.exec();
}

int main(int argc, char *argv[])
{
    try 
    {
        asio::io_context io_context;
        std::shared_ptr<asio::ip::tcp::socket> sock = std::make_shared<asio::ip::tcp::socket>(io_context);
        tcp::resolver resolver(io_context);
        auto endpoints = resolver.resolve("8.138.153.160", "10086");
        asio::connect(*sock, endpoints);
        openWidget(argc, argv, sock);
    }
    catch (std::exception& e) 
    {
        cerr << "" << e.what() << endl;
    }
    getchar();
}