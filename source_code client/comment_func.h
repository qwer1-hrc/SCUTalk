#pragma once
#include <asio.hpp>
#include <iostream>
#include <string>
#include "head.h"
#include "viewposts.h"
using std::string;
using std::cout;

class CommentContent
{
public:
	CommentContent(string a = "", string b = "", string c = "")
		:author(a), time(b), content(c) {
	};

	void clear()
	{
		author = "";
		time = "";
		content = "";
	}

	string author, time, content;
};

void comment(tcp::socket&, posts,string);
const int max_length1 = 4096;
extern bool comment_success;
extern string CommentDetail;
extern vector<CommentContent>comlist;
void view_comments(tcp::socket&, string);