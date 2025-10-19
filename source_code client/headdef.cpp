#include "head.h"
//#include <boost/asio.hpp>
#include <asio.hpp>
#include <vector>
#include <qmessagebox.h>

char result_buffer[max_length];
char registresult_buffer[max_length];
bool reUser = false;

UserInfo user;

void login(tcp::socket& socket) 
{
    
    string operation = "login";
    asio::write(socket, asio::buffer(operation, operation.length()));

    // 输入用户名
    
    string username = user.getid();
    //getline(fid, username);

    // 发送用户名
    asio::write(socket, asio::buffer(username, username.length()));

    // 接收服务器确认
    char confirm_buffer[max_length];
    memset(confirm_buffer, '\0', max_length);
    size_t confirm_len = socket.read_some(asio::buffer(confirm_buffer, max_length));
    cout << confirm_buffer << endl;

    // 输入密码
    //cout << "请输入密码: ";
    string password = user.getpassword();
    //getline(fpassword, password);

    // 发送密码
    asio::write(socket, asio::buffer(password, password.length()));

    // 接收登录结果
    
    memset(result_buffer, '\0', max_length);
    size_t result_len = socket.read_some(asio::buffer(result_buffer, max_length));

    cout << "\n" << result_buffer << endl;
    user.clear();
}

// 注册函数
void registration(tcp::socket& socket) {
    // 发送操作类型
    ifstream fid("SCUT_TALK_REGISTER_id.txt");
    ifstream fphone("SCUT_TALK_REGISTER_phone.txt");
    ifstream fpassword("SCUT_TALK_REGISTER_password.txt");

    string operation = "register";
    asio::write(socket, asio::buffer(operation, operation.length()));

    // 输入用户名
    string username = user.getid();
    //getline(fid, username);

    // 发送用户名
    asio::write(socket, asio::buffer(username, username.length()));

    // 接收用户名检查结果
    char username_check[max_length];
    memset(username_check, '\0', max_length);
    size_t check_len = socket.read_some(asio::buffer(username_check, max_length));
    cout << username_check << endl;

    // 检查用户名是否可用
    string check_result(username_check);
    if (check_result == "failed:account exist") 
    {
        reUser = true;
        return; // 用户名已存在，退出注册流程
    }

    // 输入手机号
    string phone = user.getphone();
    //getline(fphone, phone);

    // 发送手机号
    asio::write(socket, asio::buffer(phone, phone.length()));

    // 接收手机号确认
    char phone_confirm[max_length];
    memset(phone_confirm, '\0', max_length);
    size_t phone_len = socket.read_some(asio::buffer(phone_confirm, max_length));
    cout << phone_confirm << endl;

    // 输入密码
    string password = user.getpassword();
    //getline(fpassword, password);

    // 发送密码
    asio::write(socket, asio::buffer(password, password.length()));

    // 接收注册结果
    memset(registresult_buffer, '\0', max_length);
    size_t registresult_len = socket.read_some(asio::buffer(registresult_buffer, max_length));

    //cout << "\n" << registresult_buffer << endl;

    user.clear();
}
void exit(tcp::socket& socket)
{
    string operation = "exit";
    asio::write(socket, asio::buffer(operation, operation.length()));
}

