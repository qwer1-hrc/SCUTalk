#pragma once

#include "ui_PostRoot.h"
#include "head.h"
#include "PostDetail.h"
#include "viewposts.h"
#include <QWidget>
#include <vector>
#include <asio.hpp>
#include <QVBoxLayout>

extern std::vector<posts> postlist;
extern void view_posts(asio::ip::tcp::socket&);
extern void posts_detail(asio::ip::tcp::socket&, posts);
extern void recommend(asio::ip::tcp::socket&);

extern vector<posts>postlist;
extern int viewModeChoose;

class PostRoot : public QWidget
{
    Q_OBJECT

public:
    explicit PostRoot(QWidget* parent = nullptr);
    void setSocket(std::shared_ptr<asio::ip::tcp::socket> socket)
    {
        socket_ = socket;
    }
    void setPosts(const std::vector<posts>&);
signals:
    void postClicked(const posts& post);

private slots:

private:
    Ui::PostRootClass ui;
    QVBoxLayout* layout;
    PostDetail* postDetail = nullptr;
    std::shared_ptr<asio::ip::tcp::socket> socket_;
};

