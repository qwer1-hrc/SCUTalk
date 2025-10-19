#include "viewposts.h"
#include "PostDetail.h"
#include "PostRoot.h"
#include "comment_func.h"
#include <asio.hpp>
#include <comment_func.h>
#include <QPixmap>
#include <qmessagebox.h>
#include <QDebug>
#include <fstream>
using std::ofstream;

//extern class postDetail;
extern postsDetail pd; 
extern bool hasImage;               
extern void view_posts(asio::ip::tcp::socket&);
extern void posts_detail(asio::ip::tcp::socket&, posts);
extern void recommend(asio::ip::tcp::socket&);
extern bool comment_success;
extern string CommentDetail;

PostDetail::PostDetail(QWidget* parent)
    : QWidget(parent)
{
    this->resize(800, 600);
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    QWidget* contentWidget = new QWidget();
    QVBoxLayout* contentLayout = new QVBoxLayout(contentWidget);
    
    contentLabel = new QLabel(this);
    contentLabel->setWordWrap(true);

    contentLayout->addWidget(contentLabel);

    imageLayout = new QVBoxLayout();
    contentLayout->addLayout(imageLayout);

    QPushButton* likeBtn = new QPushButton("like", this);
    QPushButton* commentBtn = new QPushButton("comment", this);
    QHBoxLayout* actionLayout = new QHBoxLayout();
    actionLayout->addWidget(likeBtn);
    actionLayout->addWidget(commentBtn);
    contentLayout->addLayout(actionLayout);

    // 评论编辑框 + 提交按钮（默认隐藏）
    commentEdit = new QTextEdit(this);
    submitCommentBtn = new QPushButton("submit", this);
    commentEdit->hide();
    submitCommentBtn->hide();

    contentLayout->addWidget(commentEdit);
    contentLayout->addWidget(submitCommentBtn);

    //QString QstringCommentDetail = QString::fromStdString(CommentDetail);
    //QLabel* CommentDetailLabel = new QLabel(QstringCommentDetail);

    // 评论展示区域
    contentLayout->addWidget(new QLabel("Comment: ", this));
    
    commentLayout = new QVBoxLayout();
    contentLayout->addLayout(commentLayout);
    //commentLayout->addWidget(CommentDetailLabel);

    // 返回按钮
    QPushButton* backBtn = new QPushButton("Return", this);
    backBtn->setFixedSize(120, 40);
    contentLayout->addWidget(backBtn);

    // 滚动区域
    QScrollArea* scrollArea = new QScrollArea();
    scrollArea->setWidgetResizable(true);
    scrollArea->setWidget(contentWidget);
    mainLayout->addWidget(scrollArea);

    connect(likeBtn, &QPushButton::clicked, this, [=]() {
        like_func(*socket_, Post_Detail_post.id);
        });

    // 信号槽绑定
    connect(commentBtn, &QPushButton::clicked, this, [=]() {
        commentEdit->setVisible(!commentEdit->isVisible());
        submitCommentBtn->setVisible(!submitCommentBtn->isVisible());
        });

    connect(submitCommentBtn, &QPushButton::clicked, this, [=]() {
        QString newComment = commentEdit->toPlainText().trimmed();

        string stdcomment = newComment.toStdString();

        comment(*socket_,Post_Detail_post ,stdcomment);

        if (!newComment.isEmpty()) {
            //QLabel* commentLabel = new QLabel(newComment, this);
            //commentLayout->addWidget(commentLabel);
            commentEdit->clear();
            commentEdit->hide();
            submitCommentBtn->hide();

            if (comment_success)
            {
                QMessageBox::information(this, "Comment Success", "Your comment has been posted successfully!");
            }

        }
        });

    connect(backBtn, &QPushButton::clicked, this, [=]() {
        
        
        
        PostRoot* newPostRoot = new PostRoot();
        newPostRoot->setSocket(socket_);
        view_posts(*socket_);
        newPostRoot->setWindowTitle(QString::fromStdString("ScuTalk"));
        this->close();
        newPostRoot->show();
        });

    connect(likeBtn, &QPushButton::clicked, this, [=]() {
        QMessageBox::information(this, "Like", "Thank for your like!");
        });
}

void PostDetail::clearImages()
{
    

    QLayoutItem* child;
    while ((child = imageLayout->takeAt(0)) != nullptr) {
        if (child->widget()) {
            child->widget()->deleteLater();
        }
        delete child;
    }
}

void PostDetail::setPost(const posts& post)
{
    
    Post_Detail_post = post;

    this->setWindowTitle(QString::fromStdString("Post Detail: " + post.title));

    posts_detail(*socket_, post);
    view_comments(*socket_, post.id);

    // 设置作者和内容（如果有）
    if (contentLabel) {
        contentLabel->setText(QString::fromStdString(pd.content));
    }

    // 清空旧图片控件，确保不会重复添加
    QLayoutItem* child;
    while ((child = imageLayout->takeAt(0)) != nullptr) {
        if (child->widget()) {
            child->widget()->deleteLater();
        }
        delete child;
    }

    // 加载当前帖子图片
    for (const std::string& path : pd.Image) {
        if (path.empty()) continue;

        QLabel* imageLabel = new QLabel(this);
        QPixmap pix(QString::fromStdString(path));
        if (!pix.isNull()) {
            imageLabel->setPixmap(pix.scaled(800, 600, Qt::KeepAspectRatio));
            imageLayout->addWidget(imageLabel);
        }
        else {
            //qDebug() << "加载图片失败：" << QString::fromStdString(path);
        }
    }

    QVBoxLayout* CommentmainLayout = new QVBoxLayout(this);  // 主布局
    // 遍历 comlist，将评论显示出来
    //ofstream Com("C:\\Users\\user\\Desktop\\ComTest.txt");

    for (const CommentContent& c : comlist) {
        QString commentText = QString("Author: %1\nTime: %2\nContent: %3")
            .arg(QString::fromStdString(c.author))
            .arg(QString::fromStdString(c.time))
            .arg(QString::fromStdString(c.content));

        //Com << c.author << '\t' << c.time << '\t' << c.content << endl;

        QLabel* commentLabel = new QLabel(commentText, this);
        commentLabel->setWordWrap(true);
        commentLabel->setStyleSheet("border: 1px solid gray; padding: 6px; margin: 4px;");

        commentLayout->addWidget(commentLabel);
    }

    
}

