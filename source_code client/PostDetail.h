#pragma once

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <qtextedit.h>
#include <QVBoxLayout>
#include <QScrollArea>
#include <memory>
#include <asio.hpp>
#include "viewposts.h"
#include "head.h"
#include "send_post.h"

extern postsDetail pd;
extern bool hasImage;
extern void view_posts(asio::ip::tcp::socket&);
extern void posts_detail(asio::ip::tcp::socket&, posts);
extern void recommend(asio::ip::tcp::socket&);
extern bool comment_success;
extern string CommentDetail;

class PostDetail : public QWidget
{
    Q_OBJECT

public:
    explicit PostDetail(QWidget* parent = nullptr);

    void setPost(const posts& post);
    void setSocket(std::shared_ptr<asio::ip::tcp::socket> socket)
    {
        socket_ = socket;
    }
    void clearImages();

signals:
    void backToListClicked();

private:
    QLabel* contentLabel = nullptr;
    QVBoxLayout* mainLayout = nullptr;
    QWidget* imageContainer = nullptr;
    QVBoxLayout* imageLayout = nullptr;
    QPushButton* backButton = nullptr;
    std::shared_ptr<asio::ip::tcp::socket> socket_;

    
    QPushButton* likeButton = nullptr;
    QLabel* likeCountLabel = nullptr;
    QHBoxLayout* likeLayout = nullptr;

    
    QWidget* commentContainer = nullptr;
    QLabel* commentLabel = nullptr;
    QScrollArea* commentScroll = nullptr;
    QScrollArea* scroll = nullptr;
    QTextEdit* commentEdit = nullptr;
    QPushButton* submitCommentBtn = nullptr;
    posts Post_Detail_post;

    QScrollArea* scrollArea = new QScrollArea(this);
    QScrollArea* CommentscrollArea = nullptr;
    QWidget* commentWidget = nullptr;
    QVBoxLayout* commentLayout = nullptr;
};

