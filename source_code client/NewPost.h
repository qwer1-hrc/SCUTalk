#pragma once

#include <QWidget>
#include <QLineEdit>
#include <QTextEdit>
#include <QPushButton>
#include <QLabel>
#include <QString>
#include <QStringList>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include "PostRoot.h"  
#include "send_post.h"
#include "viewposts.h"
using namespace std;


extern postsDetail Sendpd;
extern void view_posts(asio::ip::tcp::socket&);
extern void send_post(tcp::socket& socket);
extern void posts_detail(asio::ip::tcp::socket&, posts);
extern void recommend(asio::ip::tcp::socket&);

class NewPost : public QWidget {
    Q_OBJECT

public:
    explicit NewPost(QWidget* parent = nullptr);

    void setSocket(std::shared_ptr<asio::ip::tcp::socket> socket)
    {
        socket_ = socket;
    }

signals:
    //void postSubmitted(const posts& p, const postsDetail& detail);  // 提交成功后信号

private slots:
    void chooseImage();
    //void submitPost();

private:
    QLineEdit* titleEdit;
    QTextEdit* contentEdit;
    QPushButton* imageButton;
    QPushButton* submitButton;

    QStringList selectedImagePath;

    std::shared_ptr<asio::ip::tcp::socket> socket_;
};
