#include "comment_func.h"
#include "head.h"
#include "viewposts.h"
#include <asio.hpp>
#include <fstream>
#include <thread>
#include <chrono>


extern const int max_length1;
bool comment_success = false;
string CommentDetail = "";
vector<CommentContent>comlist(0);

void comment(tcp::socket& socket, posts p, string input_comment_content)
{
	
	char check_buffer[max_length1];
	// 发送操作类型
	string operation = "comment";
	asio::write(socket, asio::buffer(operation, operation.length()));

	string post_id = p.id;
	asio::write(socket, asio::buffer(post_id, post_id.length()));

	

	memset(check_buffer, '\0', max_length1);
	size_t check_len = socket.read_some(asio::buffer(check_buffer, max_length1));
	
	string comment_content = input_comment_content;
	asio::write(socket, asio::buffer(comment_content, comment_content.length()));

	

	char comment_result_buffer[max_length1];
	memset(comment_result_buffer, '\0', max_length1);
	size_t result_len = socket.read_some(asio::buffer(comment_result_buffer, max_length1));



	string a = comment_result_buffer;

	


	if (a == "content ok")
	{
		comment_success = true;
	}
	else
	{
		comment_success = false;
	}
}

void view_comments(tcp::socket& socket, string post_id) 
{
	comlist.clear();
	string operation = "view_comments";
	asio::write(socket, asio::buffer(operation, operation.length()));
	char comment_receive_buffer[max_length1];
	size_t receive_len = socket.read_some(asio::buffer(comment_receive_buffer, max_length1));
	//std::this_thread::sleep_for(std::chrono::milliseconds(100));
	asio::write(socket, asio::buffer(post_id, post_id.length()));

	char response[max_length];
	memset(response, '\0', max_length);
	size_t len = socket.read_some(asio::buffer(response, max_length));
	//file << comments_data << endl;

	string comments_data(response);
	ofstream ftest("C:\\Users\\user\\Desktop\\temp.txt");
	ftest << comments_data << endl;

	//ofstream file("C:\\Users\\user\\Desktop\\temp.txt");
	//file << comments_data<< endl;

	//ofstream Com("C:\\Users\\user\\Desktop\\ComFunTest.txt");
	//Com << comments_data << endl;

	CommentDetail = comments_data;
	string line;
	std::istringstream iss(comments_data);

	while (std::getline(iss, line)) {
		if (line.empty()) continue;

		std::istringstream line_stream(line);
		string  author, content, time;
		std::getline(line_stream, author, '|');
		std::getline(line_stream, time, '|');
		std::getline(line_stream, content, '|');
		CommentContent temp(author, time, content);
		comlist.push_back(temp);
	}
	
}