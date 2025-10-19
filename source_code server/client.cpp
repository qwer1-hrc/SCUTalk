/*
#include "login_func.h"
#include <windows.h>  // 添加Windows API支持，用于CreateDirectoryA函数
bool send_more;
void image_send(tcp::socket& socket)
{
    string image_path;
    cout << "请输入图片完整路径: ";
    getline(cin, image_path);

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
    cout << "发送元数据: " << metadata << endl;
    boost::asio::write(socket, boost::asio::buffer(metadata, metadata.length()));

    // 等待服务器准备接收
    char response[max_length];
    memset(response, '\0', max_length);
    size_t len = socket.read_some(boost::asio::buffer(response, max_length));
    string response_str(response);
    if (response_str.find("ready_to_receive:") != 0) {
        cout << "服务器拒绝接收图片: " << response_str << endl;
        return;
    }

    // 开始读取和发送图片数据
    const int buffer_size = 8192;  // 8KB 缓冲区
    char* buffer = new char[buffer_size];
    std::streamsize bytes_sent = 0;

    cout << "开始发送图片..." << endl;

    while (image_file && bytes_sent < image_size) {
        // 读取一块数据
        image_file.read(buffer, buffer_size);
        std::streamsize bytes_read = image_file.gcount();

        if (bytes_read <= 0) break;

        // 使用全部数据发送，不截断
        boost::asio::write(socket, boost::asio::buffer(buffer, bytes_read));
        bytes_sent += bytes_read;

        // 显示发送进度
        double progress = (static_cast<double>(bytes_sent) / image_size) * 100.0;
        cout << "\r发送进度: " << std::fixed << std::setprecision(2) << progress << "%" << std::flush;
    }

    delete[] buffer;
    image_file.close();
    cout << "\n图片数据发送完毕，大小: " << bytes_sent << " 字节" << endl;

    // 等待服务器确认
    memset(response, '\0', max_length);
    len = socket.read_some(boost::asio::buffer(response, max_length));
    if (string(response) != "image_received") {
        cout << "图片发送失败: " << response << endl;
        return;
    }

    cout << "图片发送成功!" << endl;

    // 询问是否发送更多图片
    string more_images;
    cout << "是否要发送更多图片? (yes/no): ";
    getline(cin, more_images);

    if (more_images == "yes") {
        // 告诉服务器还有更多图片
        string more_msg = "more_images";
        boost::asio::write(socket, boost::asio::buffer(more_msg, more_msg.length()));

        // 等待服务器准备接收下一张图片
        memset(response, '\0', max_length);
        len = socket.read_some(boost::asio::buffer(response, max_length));
        if (string(response) != "ready_for_next_image") {
            cout << "服务器未准备好接收下一张图片: " << response << endl;
            return;
        }
    }
    else {
        // 告诉服务器没有更多图片了
        string done_msg = "no_more_images";
        boost::asio::write(socket, boost::asio::buffer(done_msg, done_msg.length()));
        send_more = false;
    }
}
// 添加发帖功能
void post(tcp::socket& socket) {
    // 发送操作类型
    string operation = "post";
    boost::asio::write(socket, boost::asio::buffer(operation, operation.length()));

    //创建buffer
    char response[max_length];
    memset(response, '\0', max_length);

    // 输入标题
    string title;
    cout << "请输入帖子标题: ";
    getline(cin, title);
    boost::asio::write(socket, boost::asio::buffer(title, title.length()));

    // 读取服务器响应
    memset(response, '\0', max_length);
    size_t len = socket.read_some(boost::asio::buffer(response, max_length));
    cout << response << endl;  // 应显示 "标题已接收，请输入帖子内容"

    // 输入帖子内容
    string content;
    cout << "请输入帖子内容: ";
    getline(cin, content);
    boost::asio::write(socket, boost::asio::buffer(content, content.length()));

    // 读取服务器响应
    memset(response, '\0', max_length);
    len = socket.read_some(boost::asio::buffer(response, max_length));
    cout << response << endl;  // 应显示 "已保存文本内容，是否发送图片(yes/no)"

    // 询问是否要发送图片
    string send_image;
    cout << "是否要发送图片? (yes/no): ";
    getline(cin, send_image);
    boost::asio::write(socket, boost::asio::buffer(send_image, send_image.length()));

    if (send_image == "yes") {
        // 读取服务器响应
        memset(response, '\0', max_length);
        len = socket.read_some(boost::asio::buffer(response, max_length));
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
    len = socket.read_some(boost::asio::buffer(response, max_length));
    cout << response << endl;  // 应显示 "帖子发布成功" 或错误信息
}
void like(tcp::socket& socket) {
	// 发送操作类型
	string operation = "like";
	boost::asio::write(socket, boost::asio::buffer(operation, operation.length()));
	// 输入帖子ID
	cout << "请输入要点赞的帖子ID: ";
	string post_id;
	getline(cin, post_id);
	// 发送帖子ID
	boost::asio::write(socket, boost::asio::buffer(post_id, post_id.length()));
	// 接收点赞结果
	char result_buffer[max_length];
	memset(result_buffer, '\0', max_length);
	size_t result_len = socket.read_some(boost::asio::buffer(result_buffer, max_length));
	cout << "\n" << result_buffer << endl;
}

// 浏览帖子功能

void view_posts(tcp::socket& socket) {
    // 发送操作类型
    string operation = "view_posts";
    boost::asio::write(socket, boost::asio::buffer(operation, operation.length()));

    // 接收帖子列表
    char response[max_length];
    memset(response, '\0', max_length);
    size_t len = socket.read_some(boost::asio::buffer(response, max_length));
    string posts_data(response);
    
    if (posts_data == "no_posts") {
        cout << "\n目前没有帖子\n" << endl;
        return;
    }
    
    // 显示帖子列表
    cout << "\n====== 帖子列表 ======" << endl;
    cout << "ID | 作者 | 标题 | 发布时间 | 点赞数" << endl;
    cout << "-----------------------------------" << endl;
    
    std::istringstream iss(posts_data);
    string line;
    vector<int> post_ids;
    
    while (std::getline(iss, line)) {
        std::istringstream line_stream(line);
        string id, author, title, time, likes;
        
        std::getline(line_stream, id, '|');
        std::getline(line_stream, author, '|');
        std::getline(line_stream, title, '|');
        std::getline(line_stream, time, '|');
        std::getline(line_stream, likes, '|');
        
        post_ids.push_back(std::stoi(id));
        cout << id << " | " << author << " | " << title << " | " << time << " | " << likes << endl;
    }
    
    cout << "\n输入帖子ID查看详情，或输入'back'返回: ";
    string choice;
    getline(cin, choice);
    
    if (choice == "back") {
        // 通知服务器返回
        boost::asio::write(socket, boost::asio::buffer(choice, choice.length()));
        return;
    }
    
    // 发送所选帖子ID
    boost::asio::write(socket, boost::asio::buffer(choice, choice.length()));
    
    // 接收帖子详情
    memset(response, '\0', max_length);
    len = socket.read_some(boost::asio::buffer(response, max_length));
    string post_detail(response);
    
    if (post_detail.find("POST_DETAIL") != 0) {
        cout << post_detail << endl;
        return;
    }
    
    // 显示帖子详情
    cout << "\n" << post_detail << endl;
    
    // 检查是否有图片
    if (post_detail.find("HAS_IMAGES") != string::npos) {
        cout << "该帖子包含图片，是否查看? (yes/no): ";
        string view_images;
        getline(cin, view_images);
        
        if (view_images == "yes") {
            // 请求获取图片
            string request = "request_images";
            boost::asio::write(socket, boost::asio::buffer(request, request.length()));
            
            // 接收图片数量
            memset(response, '\0', max_length);
            len = socket.read_some(boost::asio::buffer(response, max_length));
            string img_count_data(response);
            
            if (img_count_data.find("image_count:") != 0) {
                cout << "获取图片失败: " << img_count_data << endl;
                return;
            }
            
            int image_count = std::stoi(img_count_data.substr(12));
            cout << "帖子包含 " << image_count << " 张图片" << endl;
            
            // 告诉服务器准备接收图片
            string ready_msg = "ready_for_images";
            boost::asio::write(socket, boost::asio::buffer(ready_msg, ready_msg.length()));
              // 创建保存图片的目录
            // 使用Windows API创建目录而不是std::filesystem
            if (!CreateDirectoryA("received_images", NULL) && 
                GetLastError() != ERROR_ALREADY_EXISTS) {
                cout << "无法创建目录: received_images" << endl;
            }
            
            // 接收每张图片
            for (int i = 0; i < image_count; i++) {
                // 接收图片元数据
                memset(response, '\0', max_length);
                len = socket.read_some(boost::asio::buffer(response, max_length));
                string metadata(response);
                
                if (metadata.find("all_images_sent") == 0) {
                    cout << "所有图片接收完毕" << endl;
                    break;
                }
                
                // 解析元数据
                size_t colon_pos = metadata.find(':');
                if (colon_pos == string::npos) {
                    cout << "无效的图片元数据: " << metadata << endl;
                    continue;
                }
                
                string image_name = metadata.substr(0, colon_pos);
                uint64_t image_size = std::stoull(metadata.substr(colon_pos + 1));
                
                cout << "接收图片 " << (i+1) << "/" << image_count << ": " << image_name << " (" << image_size << " 字节)" << endl;
                
                // 创建保存路径
                string save_path = "received_images/" + image_name;
                
                // 告诉服务器准备接收
                string ready_msg = "ready_to_receive:" + save_path;
                boost::asio::write(socket, boost::asio::buffer(ready_msg, ready_msg.length()));
                
                // 创建文件
                std::ofstream image_file(save_path, std::ios::binary | std::ios::trunc);
                if (!image_file) {
                    cout << "无法创建文件: " << save_path << endl;
                    continue;
                }
                
                // 接收图片数据
                const size_t buffer_size = 8192; // 使用固定大小的缓冲区
                char* buffer = new char[buffer_size]; // 动态分配内存避免栈溢出
                uint64_t bytes_received = 0;
                
                try {
                    while (bytes_received < image_size) {
                        size_t bytes_to_read = std::min(buffer_size, static_cast<size_t>(image_size - bytes_received));
                        
                        // 使用error_code来捕获错误
                        boost::system::error_code ec;
                        size_t len = socket.read_some(boost::asio::buffer(buffer, bytes_to_read), ec);
                        
                        if (ec) {
                            cout << "\n接收数据错误: " << ec.message() << endl;
                            break;
                        }
                        
                        if (len > 0) {
                            image_file.write(buffer, len);
                            if (!image_file.good()) {
                                cout << "\n文件写入错误" << endl;
                                break;
                            }
                            
                            bytes_received += len;
                            
                            // 显示接收进度
                            double progress = (static_cast<double>(bytes_received) / image_size) * 100.0;
                            cout << "\r接收进度: " << std::fixed << std::setprecision(2) << progress << "%" << std::flush;
                        }
                        else {
                            cout << "\n连接关闭，数据接收中断" << endl;
                            break;
                        }
                    }
                }
                catch (std::exception& e) {
                    cout << "\n接收图片时发生错误: " << e.what() << endl;
                }
                
                delete[] buffer; // 释放动态分配的内存
                image_file.close();
                
                if (bytes_received == image_size) {
                    cout << "\n图片保存至: " << save_path << endl;
                    
                    // 发送接收确认
                    string confirm_msg = "image_received";
                    boost::asio::write(socket, boost::asio::buffer(confirm_msg, confirm_msg.length()));
                }
                else {
                    cout << "\n图片接收不完整，已接收: " << bytes_received << "/" << image_size << " 字节" << endl;
                    
                    // 即使接收不完整也发送确认以维持协议流程
                    string confirm_msg = "image_received";
                    boost::asio::write(socket, boost::asio::buffer(confirm_msg, confirm_msg.length()));
                }
            }
            
            cout << "所有图片接收完毕" << endl;
        }
    }
}

// 在main函数中添加发帖选项
int main() {
    try {
        // 创建IO上下文和套接字
        boost::asio::io_context io_context;
        tcp::socket socket(io_context);

        // 连接到服务器
        cout << "正在连接到服务器..." << endl;
        tcp::resolver resolver(io_context);
        auto endpoints = resolver.resolve("127.0.0.1", "10086");
        boost::asio::connect(socket, endpoints);

        cout << "连接成功！" << endl;

        while (true) {
            cout << "\n====== 聊天系统 ======" << endl;
            cout << "1. 登录" << endl;
            cout << "2. 注册" << endl;
            cout << "3. 发帖" << endl;
            cout << "4. 点赞" << endl;
            cout << "5. 浏览帖子" << endl;
            cout << "6. 退出" << endl;
            cout << "请选择操作: ";

            string choice;
            getline(cin, choice);

            if (choice == "1") {
                login(socket);
            }
            else if (choice == "2") {
                registration(socket);
            }
            else if (choice == "3") {
                post(socket);
            }
            else if (choice == "4") {
                like(socket);
            }
            else if (choice == "5") {
                view_posts(socket);
            }
            else if (choice == "6") {
                cout << "谢谢使用，再见！" << endl;
                exit(socket);
                break;
            }
            else {
                cout << "无效选择，请重试" << endl;
            }
        }
    }
    catch (std::exception& e) {
        cerr << "错误: " << e.what() << endl;
    }

    cout << "按任意键退出..." << endl;
    getchar();
    return 0;
}
*/