#include "ConnectionTest0.h"
#include "head.h"
#include "viewposts.h"
#include "PostRoot.h"
#include <qmessagebox.h>
#include <asio.hpp>
#include <qwidget.h>
#include <fstream>
#include <string>

using std::string;
using std::cout;
using std::ofstream;

extern char result_buffer[8192];
extern UserInfo user;
extern string spassword;
extern string sphone;
extern string sid;
extern int rwidgetcounter;

ConnectionTest0::ConnectionTest0(QWidget *parent)
    : QWidget(parent)
{
    
    ui.setupUi(this);

    connect(ui.registButton, &QPushButton::clicked, this, [=]() {
        if(rwidgetcounter == 0)
            registerWindow = new RegisterWidget();

        registerWindow->setSocket(socket_);
        // 注册窗口发出返回信号时，重新显示登录界面
        connect(registerWindow, &RegisterWidget::backToLogin, this, [=]() {
            this->show();
            });

        
        registerWindow->show();
        this->hide();  // 登录窗口隐藏
        }); // 这里是 connect(...); 的结尾
    
    delete registerWindow;
}

ConnectionTest0::~ConnectionTest0()
{}

void ConnectionTest0::on_pushButton_clicked()
{
    //ofstream fid("SCUK_TALK_LOGIN_id.txt");
    //ofstream fphone("SCUK_TALK_LOGIN_phone.txt");
    //ofstream fpassword("SCUK_TALK_LOGIN_password.txt");

    QString qid = ui.idnumber->text();
    QString qphone = ui.phone->text();
    QString qpassword = ui.password->text();

    sid = qid.toStdString();
    sphone = qphone.toStdString();
    spassword = qpassword.toStdString();

    user.setid(sid);
    user.setphone(sphone);
    user.setpassword(spassword);

    //fid << sid << endl;
    //fphone << sphone << endl;
    //fpassword << spassword << endl;

    login(*socket_);

    string returnstring = "Login success";
    int length = returnstring.size();
    int counter = 0;

    for (int i = 0; i < returnstring.size(); i++)
    {
        if (result_buffer[i] == returnstring[i])
        {
            counter++;
        }
        else { break; }
    }
   
    if (counter == length)
    {
        view_posts(*socket_);
        PostRoot* browse = new PostRoot();// 创建新窗口
        browse->setSocket(socket_);
        browse->setWindowTitle(QString::fromStdString("ScuTalk"));
        browse->show();                             // 显示它

        this->close();

        //loginfile << "success" << endl;
    }
    else
    {
        QMessageBox::information(this, "Error", "ID or Password Error!");
        //loginfile << "error" << endl;
    }
}

void ConnectionTest0::on_registButton_clicked()
{
    
}