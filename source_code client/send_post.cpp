#include "send_post.h"
#include "head.h"
#include <asio.hpp>

postsDetail Sendpd;
bool send_more;
void image_send(tcp::socket& socket)
{
    string image_path = Sendpd.Image.back();
    //cout << "请输入图片完整路径: ";
    //getline(cin, image_path);

    // 尝试打开图片文件
    std::ifstream image_file(image_path, std::ios::binary | std::ios::ate);
    if (!image_file) {
        cout << "无法打开图片文件: " << image_path << endl;
        return;
    }

    // 获取文件大小
    std::streamsize image_size = image_file.tellg();
    image_file.seekg(0, std::ios::beg);

    // 获取文件名 - 修正文件名提取逻辑
    size_t last_slash_pos = image_path.find_last_of("\\/");
    string image_name = (last_slash_pos != std::string::npos) ?
        image_path.substr(last_slash_pos + 1) : image_path;

    // 发送图片元数据 (文件名和大小)
    string metadata = image_name + ":" + std::to_string(image_size);
    //cout << "发送元数据: " << metadata << endl;
    asio::write(socket, asio::buffer(metadata, metadata.length()));

    // 等待服务器准备接收
    char response[max_length];
    memset(response, '\0', max_length);
    size_t len = socket.read_some(asio::buffer(response, max_length));
    string response_str(response);
    if (response_str.find("ready_to_receive:") != 0) {
        //cout << "服务器拒绝接收图片: " << response_str << endl;
        return;
    }

    // 开始读取和发送图片数据
    const int buffer_size = 8192;  // 8KB 缓冲区
    char* buffer = new char[buffer_size];
    std::streamsize bytes_sent = 0;

    //cout << "开始发送图片..." << endl;

    while (image_file && bytes_sent < image_size) {
        // 读取一块数据
        image_file.read(buffer, buffer_size);
        std::streamsize bytes_read = image_file.gcount();

        if (bytes_read <= 0) break;

        // 使用全部数据发送，不截断
        asio::write(socket, asio::buffer(buffer, bytes_read));
        bytes_sent += bytes_read;

        // 显示发送进度
        double progress = (static_cast<double>(bytes_sent) / image_size) * 100.0;
        //cout << "\r发送进度: " << std::fixed << std::setprecision(2) << progress << "%" << std::flush;
    }

    delete[] buffer;
    image_file.close();
    //cout << "\n图片数据发送完毕，大小: " << bytes_sent << " 字节" << endl;

    // 等待服务器确认
    memset(response, '\0', max_length);
    len = socket.read_some(asio::buffer(response, max_length));
    if (string(response) != "image_received") {
        //cout << "图片发送失败: " << response << endl;
        return;
    }

    Sendpd.Image.pop_back();
    //cout << "图片发送成功!" << endl;
    
    // 询问是否发送更多图片
    string more_images;

    if (Sendpd.Image.size() != 0)
    {
        more_images = "yes";
    }
    else
    {
        more_images = "no";
    }

    //此处加入image的判断逻辑

    /*cout << "是否要发送更多图片? (yes/no): ";
    getline(cin, more_images);*/

    if (more_images == "yes") {
        // 告诉服务器还有更多图片
        string more_msg = "more_images";
        asio::write(socket, asio::buffer(more_msg, more_msg.length()));

        // 等待服务器准备接收下一张图片
        memset(response, '\0', max_length);
        len = socket.read_some(asio::buffer(response, max_length));
        if (string(response) != "ready_for_next_image") {
            //cout << "服务器未准备好接收下一张图片: " << response << endl;
            return;
        }
    }
    else {
        // 告诉服务器没有更多图片了
        string done_msg = "no_more_images";
        asio::write(socket, asio::buffer(done_msg, done_msg.length()));
        send_more = false;
    }
}

// 添加发帖功能
void send_post(tcp::socket& socket) 
{
    // 发送操作类型
    string operation = "post";
    asio::write(socket, asio::buffer(operation, operation.length()));

    //创建buffer
    char response[max_length];
    memset(response, '\0', max_length);

    // 输入标题
    string title = Sendpd.p.title;
    //cout << "请输入帖子标题: ";
    //getline(cin, title);
    asio::write(socket,asio::buffer(title, title.length()));

    // 读取服务器响应
    memset(response, '\0', max_length);
    size_t len = socket.read_some(asio::buffer(response, max_length));
    //cout << response << endl;  // 应显示 "标题已接收，请输入帖子内容"

    // 输入帖子内容
    string content = Sendpd.content;
    //cout << "请输入帖子内容: ";
    //getline(cin, content);
    asio::write(socket, asio::buffer(content, content.length()));

    // 读取服务器响应
    memset(response, '\0', max_length);
    len = socket.read_some(asio::buffer(response, max_length));
    cout << response << endl;  // 应显示 "已保存文本内容，是否发送图片(yes/no)"

    // 询问是否要发送图片
    string send_image;

    //std::ofstream sptest("C:\\Users\\user\\Desktop\\send_post_test.txt");

    if (Sendpd.Image.size() != 0)
    {
        send_image = "yes";


        for (const string& item : Sendpd.Image)
        {
            //sptest << item << std::endl;
        }
    }
    else
    {
        send_image = "no";
    }

    asio::write(socket, asio::buffer(send_image, send_image.length()));

    if (send_image == "yes") {
        // 读取服务器响应
        memset(response, '\0', max_length);
        len = socket.read_some(asio::buffer(response, max_length));
        if (string(response) != "ready_for_image") {
            cout << "服务器未准备好接收图片: " << response << endl;
            return;
        }

        // 发送图片
        send_more = true;
        while (send_more) {
            // 输入图片路径
            image_send(socket);
        }
    }

    // 读取最终结果
    memset(response, '\0', max_length);
    len = socket.read_some(asio::buffer(response, max_length));

    Sendpd.clear();
}

void like_func(tcp::socket& socket,string id) {
    // 发送操作类型
    string operation = "like";
    asio::write(socket, asio::buffer(operation, operation.length()));
    // 输入帖子ID
    //cout << "请输入要点赞的帖子ID: ";
    string post_id = id;
    //getline(cin, post_id);
    // 发送帖子ID
    asio::write(socket, asio::buffer(post_id, post_id.length()));
    // 接收点赞结果
    char result_buffer[max_length];
    memset(result_buffer, '\0', max_length);
    size_t result_len = socket.read_some(asio::buffer(result_buffer, max_length));
    cout << "\n" << result_buffer << endl;
}