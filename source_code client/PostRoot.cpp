// PostRoot.cpp
#include "PostRoot.h"
#include "NewPost.h"
#include "viewposts.h"
#include "comment_func.h"
#include <QPushButton>
#include <QScrollArea>
#include <QLabel>
#include <QDebug>

extern std::vector<posts> postlist;
extern void view_posts(asio::ip::tcp::socket&);
extern void posts_detail(asio::ip::tcp::socket&, posts);
extern void recommend(asio::ip::tcp::socket&);

PostRoot::PostRoot(QWidget* parent)
    : QWidget(parent)
{
    this->setWindowTitle(QString::fromStdString("ScuTalk"));
    //viewModeChoose = 1;
    this->resize(600, 500);
    

    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    // 顶部按钮栏
    QHBoxLayout* topBarLayout = new QHBoxLayout();
    QPushButton* postButton = new QPushButton("New Post");
    QPushButton* refreshButton = new QPushButton("ReNew");
    QPushButton* ModeChooseButtonRecommend = new QPushButton();
    
    ModeChooseButtonRecommend->setText("Recommend");

    connect(postButton, &QPushButton::clicked, this, [=]() {
        // 弹出一个新的发帖窗口
        NewPost* newPostWindow = new NewPost();
        newPostWindow->setSocket(this->socket_);
        newPostWindow->setAttribute(Qt::WA_DeleteOnClose);  // 关闭时自动释放内存
        newPostWindow->setWindowModality(Qt::ApplicationModal);  // 模态窗口，阻止操作主窗口
        newPostWindow->show();
        this->close();
        });

    connect(ModeChooseButtonRecommend, &QPushButton::clicked, this, [=]() {
        // 弹出一个新的发帖窗口
        recommend(*socket_);
        PostRoot* newPostRoot = new PostRoot();
        newPostRoot->setSocket(socket_);
        newPostRoot->setPosts(postlist);
        this->close();
        newPostRoot->show();
        });
    connect(refreshButton, &QPushButton::clicked, this, [=]() {
        // 弹出一个新的发帖窗口
        view_posts(*socket_);
        PostRoot* newPostRoot = new PostRoot();
        
        newPostRoot->setSocket(socket_);
        newPostRoot->setPosts(postlist);
        this->close();
        newPostRoot->show();
        });

    topBarLayout->addWidget(postButton);
    topBarLayout->addWidget(refreshButton);
    topBarLayout->addWidget(ModeChooseButtonRecommend);
    topBarLayout->addStretch();

    mainLayout->addLayout(topBarLayout);

    // 可滚动帖子区域
    QWidget* container = new QWidget();
    layout = new QVBoxLayout(container);
    container->setLayout(layout);

    QScrollArea* scroll = new QScrollArea(this);
    scroll->setWidget(container);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    mainLayout->addWidget(scroll);
    this->setLayout(mainLayout);

    setPosts(postlist);
    
    ui.setupUi(this);
}

void PostRoot::setPosts(const std::vector<posts>& nowposts)
{
    // 清除旧的帖子项
    this->setWindowTitle(QString::fromStdString("ScuTalk"));
    QLayoutItem* child;
    while ((child = layout->takeAt(0)) != nullptr) {
        if (child->widget()) {
            delete child->widget();
        }
        delete child;
    }
    
    for (const posts& post : nowposts) {
        QWidget* postWidget = new QWidget();
        QVBoxLayout* vlayout = new QVBoxLayout(postWidget);
        vlayout->setContentsMargins(10, 5, 10, 5);

        // 标题按钮
        QPushButton* titleBtn = new QPushButton(QString::fromStdString(post.title));
        //postButtons.push_back(titleBtn);
        titleBtn->setStyleSheet("text-align: left; font-size: 16px; padding: 6px;");
        titleBtn->setCursor(Qt::PointingHandCursor);

        connect(titleBtn, &QPushButton::clicked, this, [this, post]() {
            //qDebug() << "click post" << QString::fromStdString(post.title)
                //<< "ID:" << post.id;

            if (!postDetail) {
                postDetail = new PostDetail();
                connect(postDetail, &PostDetail::backToListClicked, this, [this]() {
                    postDetail->close();
                    this->show();
                    });
            }
            postDetail->setSocket(socket_);
            postDetail->setPost(post);
            this->close();
            postDetail->show();
            });

        QLabel* infoLabel = new QLabel(QString("%1  %2")
            .arg(QString::fromStdString(post.author))
            .arg(QString::fromStdString(post.time)));
        infoLabel->setStyleSheet("color: gray; font-size: 12px;");

        vlayout->addWidget(titleBtn);
        vlayout->addWidget(infoLabel);

        layout->addWidget(postWidget);
    }

    layout->addStretch();
}
