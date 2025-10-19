#pragma once
#include "Comment.h"
#include "UserRecommender.h"

class View : public Comment {
protected:
    using Comment::Comment;
    void read_operation() override;

    void send_posts_list(bool ifonly=0,int begin=1,int end=0);
    void send_post_detail();
    void send_post_images();
    void send_image_data(const string& image_path);

	void send_recommend_list();

    void send_image_sync(const string& image_path, std::streamsize file_size);
    void wait_for_image_confirmation();
    void handle_next_image();

private:
    int selected_post_id;
    vector<string> current_post_images;
    size_t current_image_index = 0;
};