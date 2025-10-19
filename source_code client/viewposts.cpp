#include "viewposts.h"
#include "head.h"
#include <iostream>
#include <filesystem>
#include <string>
#include <iomanip>
#include <asio.hpp>
#include <thread>
#include <chrono>
#include <string>
using std::cout;
using std::vector;
using std::string;
namespace fs = std::filesystem;



vector<posts> postlist(0);
postsDetail pd;
bool hasImage = 0;

void view_posts(asio::ip::tcp::socket& socket) {
    postlist.clear();

    string operation = "";
    
    operation = "view_posts";
    
    asio::write(socket, asio::buffer(operation, operation.length()));

    // 接收帖子列表
    char response[max_length];
    memset(response, '\0', max_length);
    size_t len = socket.read_some(asio::buffer(response, max_length));
    string posts_data(response);

    if (posts_data == "no_posts") {
        return;
    }

    std::istringstream iss(posts_data);
    string line;
    vector<int> post_ids;

    while (std::getline(iss, line)) {
        if (line.empty()) continue;

        std::istringstream line_stream(line);
        string id, author, title, time, likes;

        std::getline(line_stream, id, '|');
        std::getline(line_stream, author, '|');
        std::getline(line_stream, title, '|');
        std::getline(line_stream, time, '|');
        std::getline(line_stream, likes, '|');

        post_ids.push_back(std::stoi(id));

        posts temple(id, author, title, time, likes);

        postlist.push_back(temple);
    }

    string choice = "back";
  
    asio::write(socket, asio::buffer(choice, choice.length()));

    if (choice == "back") {
        return;
    }
}

void posts_detail(asio::ip::tcp::socket& socket, posts p)
{
    
    string choice = p.id;

    pd.clear();
    

    string operation = "view_posts";
    // 发送操作类型
    asio::write(socket, asio::buffer(operation, operation.length()));

    // 接收帖子列表
    char response[max_length];
    memset(response, '\0', max_length);
    size_t len = socket.read_some(asio::buffer(response, max_length));
    string posts_data(response);

    if (posts_data == "no_posts") {
        return;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    

    asio::write(socket, asio::buffer(choice, choice.length()));

    if (choice == "back") {
        return;
    }

    memset(response, '\0', max_length);
    len = socket.read_some(asio::buffer(response, max_length));
    string post_detail(response);

    //ofstream ftest("C:\\Users\\user\\Desktop\\temp.txt");
    //ftest << post_detail << endl;

    const std::string key1 = "POST_DETAIL";
    const std::string key2 = "HAS_IMAGES";

    size_t pos1 = post_detail.find(key1);
    size_t pos2 = post_detail.find(key2);

    if (pos1 != std::string::npos) {
        std::string content;
        std::string imageInfo;

        if (pos2 != std::string::npos && pos2 > pos1) {
            // 提取中间部分（不含关键词）
            size_t contentStart = pos1 + key1.length();
            size_t contentLength = pos2 - contentStart;
            content = post_detail.substr(contentStart, contentLength);
            imageInfo = post_detail.substr(pos2 + key2.length());
        }
        else {
            // 没有图片信息，只提取内容
            content = post_detail.substr(pos1 + key1.length());
        }

        pd.setcontent(content);

    }

    if (post_detail.find("HAS_IMAGES") != string::npos) {
        
        string view_images = "yes";
        

        if (view_images == "yes") {
            // 请求获取图片
            string request = "request_images";
            asio::write(socket, asio::buffer(request, request.length()));

            // 接收图片数量
            memset(response, '\0', max_length);
            len = socket.read_some(asio::buffer(response, max_length));
            string img_count_data(response);

            if (img_count_data.find("image_count:") != 0) {
                return;
            }

            int image_count = std::stoi(img_count_data.substr(12));
            
            // 告诉服务器准备接收图片
            string ready_msg = "ready_for_images";
            asio::write(socket, asio::buffer(ready_msg, ready_msg.length()));

            // 创建保存图片的目录
            fs::path dir_path = fs::current_path() / "received_images" / p.id ;
            string dirpath = dir_path.string();
            try {
                std::filesystem::create_directories(dirpath);
            }
            catch (const std::filesystem::filesystem_error& e) {
                //std::cerr << "创建目录失败: " << e.what() << std::endl;
            }

            // 接收每张图片
            for (int i = 0; i < image_count; i++) {
                // 接收图片元数据
                memset(response, '\0', max_length);
                len = socket.read_some(asio::buffer(response, max_length));
                string metadata(response);

                if (metadata.find("all_images_sent") == 0) {
                    break;
                }

                // 解析元数据
                size_t colon_pos = metadata.find(':');
                if (colon_pos == string::npos) {
                    
                    continue;
                }

                string image_name = metadata.substr(0, colon_pos);
                uint64_t image_size = std::stoull(metadata.substr(colon_pos + 1));

                //cout << "接收图片 " << (i + 1) << "/" << image_count << ": " << image_name << " (" << image_size << " 字节)" << endl;

                // 创建保存路径
                fs::path savepath = fs::current_path() / "received_images" / p.id / image_name;
                //string  = "SCUTalk/received_images/post" + p.id + "/" + image_name;
                string save_path = savepath.string();
                pd.setImage(save_path);

                string ready_msg = "ready_to_receive:" + save_path;
                asio::write(socket, asio::buffer(ready_msg, ready_msg.length()));

                // 创建文件
                std::ofstream image_file(save_path, std::ios::binary | std::ios::trunc);
                if (!image_file) 
                {
                    
                    continue;
                }

                // 接收图片数据
                const size_t buffer_size = 8192;
                char* buffer = new char[buffer_size];
                uint64_t bytes_received = 0;

                try {
                    while (bytes_received < image_size) {
                        size_t bytes_to_read = std::min(buffer_size, static_cast<size_t>(image_size - bytes_received));

                        std::error_code ec;
                        size_t len = socket.read_some(asio::buffer(buffer, bytes_to_read), ec);

                        if (ec) {
                            
                            break;
                        }

                        if (len > 0) {
                            image_file.write(buffer, len);
                            if (!image_file.good()) {
                                
                                break;
                            }

                            bytes_received += len;

                            // 显示接收进度
                            double progress = (static_cast<double>(bytes_received) / image_size) * 100.0;
                           
                            
                        }
                        else {
                            
                            break;
                        }
                    }
                }
                catch (std::exception& e) {
                
                }

                delete[] buffer;
                image_file.close();

                if (bytes_received == image_size) {
                    // 发送接收确认
                    string confirm_msg = "image_received";
                    asio::write(socket, asio::buffer(confirm_msg, confirm_msg.length()));
                }
                else {
                    //cout << "picture not complete: " << bytes_received << "/" << image_size << " bytes" << endl;

                    string confirm_msg = "image_received";
                    asio::write(socket, asio::buffer(confirm_msg, confirm_msg.length()));
                }
            }
          
        }
    }
    
    
}

void recommend(tcp::socket& socket) 
{
    postlist.clear();
    string operation = "recommend";
    asio::write(socket, asio::buffer(operation, operation.length()));

    char response[max_length];
    memset(response, '\0', max_length);
    size_t len = socket.read_some(asio::buffer(response, max_length));
    string res(response);
    //res = utf8_to_gbk(res);
    
    string line;
    vector<int> post_ids;
    std::istringstream iss(res);

    while (std::getline(iss, line)) {
        if (line.empty()) continue;

        std::istringstream line_stream(line);
        string id, author, title, time, likes;

        std::getline(line_stream, id, '|');
        std::getline(line_stream, title, '|');
        std::getline(line_stream, author, '|');
        std::getline(line_stream, time, '|');
        std::getline(line_stream, likes, '|');

        post_ids.push_back(std::stoi(id));

        posts temple(id, author, title, time, likes);

        postlist.push_back(temple);
    }
}