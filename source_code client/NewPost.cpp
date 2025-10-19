#include "NewPost.h"
#include <qmessagebox.h>
#include <asio.hpp>
#include "viewposts.h"
#include "send_post.h"
#include "comment_func.h"
#include "viewposts.h"
#include "PostRoot.h"

//extern class postsDetail;
extern postsDetail Sendpd;
extern void view_posts(asio::ip::tcp::socket&);
extern void send_post(tcp::socket& socket);
extern void posts_detail(asio::ip::tcp::socket&, posts);
extern void recommend(asio::ip::tcp::socket&);

NewPost::NewPost(QWidget* parent)
    : QWidget(parent) {
    setWindowTitle("New Post");

    QVBoxLayout* layout = new QVBoxLayout(this);

    titleEdit = new QLineEdit(this);
    titleEdit->setPlaceholderText("Title");

    contentEdit = new QTextEdit(this);
    contentEdit->setPlaceholderText("Content");

    imageButton = new QPushButton("picture", this);
    submitButton = new QPushButton("submit", this);

    connect(submitButton, &QPushButton::clicked, this, [=]() {
        std::string qt_post_title = titleEdit->text().toStdString();
        std::string qt_post_content = contentEdit->toPlainText().toStdString();
        Sendpd.p.title = qt_post_title;
        Sendpd.content = qt_post_content;
        send_post(*socket_);
        view_posts(*socket_);
        //下述与返回按钮相同
        

        QMessageBox::information(this, "Post Submitted", "Your post has been submitted successfully.");

        PostRoot* newPostWindow = new PostRoot();
        newPostWindow->setSocket(this->socket_);
        newPostWindow->setAttribute(Qt::WA_DeleteOnClose);  // 关闭时自动释放内存
        newPostWindow->setWindowModality(Qt::ApplicationModal);  // 模态窗口，阻止操作主窗口


        newPostWindow->setPosts(postlist);
        newPostWindow->show();
        this->close();
        });

    QPushButton* backBtn = new QPushButton("Return");
    connect(backBtn, &QPushButton::clicked, this, [=]() {
       
            // 弹出一个新的发帖窗口
            view_posts(*socket_);
            PostRoot* newPostWindow = new PostRoot();
            newPostWindow->setSocket(this->socket_);
            newPostWindow->setAttribute(Qt::WA_DeleteOnClose);  // 关闭时自动释放内存
            newPostWindow->setWindowModality(Qt::ApplicationModal);  // 模态窗口，阻止操作主窗口
            
            
            newPostWindow->setPosts(postlist);
            newPostWindow->show();
            this->close();
            
        });
    

    layout->addWidget(new QLabel("title"));
    layout->addWidget(titleEdit);
    layout->addWidget(new QLabel("content"));
    layout->addWidget(contentEdit);
    layout->addWidget(imageButton);
    layout->addWidget(submitButton);
    layout->addWidget(backBtn);

    connect(imageButton, &QPushButton::clicked, this, &NewPost::chooseImage);
    //connect(submitButton, &QPushButton::clicked, this, &NewPost::submitPost);

    this->resize(800, 600);
}

void NewPost::chooseImage() {
    QStringList files = QFileDialog::getOpenFileNames(this,
        "Choose picture",
        "",
        "picture file(*.png *.jpg *.jpeg *.bmp)");

    if (!files.isEmpty()) {
        selectedImagePath = files;
        QMessageBox::information(this, "Alredy chose: ", QString("%1 picture").arg(selectedImagePath.size()));
    }

    for (const QString& path : selectedImagePath) {
        Sendpd.Image.push_back(path.toStdString());
    }
}


