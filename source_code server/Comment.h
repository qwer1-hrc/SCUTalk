#pragma once
#include "Post.h"

class Comment : public Post
{
protected:
	using Post::Post;
	void send_comment_object();
	void send_comment_content();
	void read_operation() override;

	void view_comment();
private:
	string comment_content;
	string comment_time;
	int send_object;
	int send_user_id;
};

