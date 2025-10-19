#include "register.h"
#include <fstream>
#include "head.h"
#include "viewposts.h"
#include "PostRoot.h"
#include "ConnectionTest0.h"
#include <qmessagebox.h>
#include <thread>
#include <chrono>
using namespace std;

extern string rpassword;
extern string rid;
extern string rphone;
extern char registresult_buffer[max_length];
extern bool reUser;
extern UserInfo user;

int rwidgetcounter = 0;

RegisterWidget::RegisterWidget(QWidget* parent)
    : QWidget(parent)
{
    ui.setupUi(this);
    setWindowTitle("ScuTalk Registration");

    connect(ui.rreturn, &QPushButton::clicked, this, [=]() {
        emit backToLogin();  // 
        this->close();
        rwidgetcounter++;// 
        });

}

RegisterWidget::~RegisterWidget() {}


void RegisterWidget::on_rregist_clicked()
{
    bool right = 1;

    QString qid = ui.rusername->text();
    QString qphone = ui.rphone->text();
    QString qpassword = ui.rpassword->text();

    rid = qid.toStdString();
    rphone = qphone.toStdString();
    rpassword = qpassword.toStdString();

    user.setid(rid);
    user.setphone(rphone);
    user.setpassword(rpassword);

    if (rid == "" or rphone == "" or rpassword == "")
    {
        QMessageBox::information(this, "Error", "ID or phone number or password cannot be empty.");
        right = 0;
    }

    else if (rphone.size() != 11)
    {
        QMessageBox::information(this, "Error", "The phone number format is incorrect.");
        right = 0;
    }

    if (right)
    {
        registration(*rsocket_);

        string a = registresult_buffer;
        if (reUser)
        {
            QMessageBox::information(this, "Error", "The ID Already Exist.");
        }

        else
        {
            if (a == "Register success")
            {
                QMessageBox::information(this, "Tips", "Please Remember Your ID and ReLogin");

                ConnectionTest0* browse = new ConnectionTest0();
                emit backToLogin();  // 
                this->close();
            }
            else
            {
                QMessageBox::information(this, "Error", "Unknown Error");
            }
        }
    }

    
}