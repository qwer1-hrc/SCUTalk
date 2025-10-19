#pragma once
#include "Login.h"
#include <chrono>
#include <iomanip>
#include <vector>
#include <fstream>
#include <filesystem>

const int image_length = 262144;
//帖子类
class Post : public Login {
protected:
	using Login::Login;
	void read_operation() override;
	void send_post_like();
	void read_post_info();
	void read_post_content_text();
	void read_image_request();
	void read_post_content_images();
	void receive_image_data_detail(std::ofstream& image_file, size_t total_size, size_t bytes_received);
	void read_more_images();

private:
	std::vector<string> image_paths;
	size_t current_image_index = 0;

	char data_image[image_length];
	string pub_time;
	string file_time;
	string post_title;
	string post_content;
	int like_num = 0;
	std::vector<std::string> images_path;
};
