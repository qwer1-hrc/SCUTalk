#pragma once
#include <QWidget>
#include <QtWidgets/QWidget>
#include <asio.hpp>
#include "ui_regist.h"

class RegisterWidget : public QWidget
{
    Q_OBJECT

public:
    RegisterWidget(QWidget* parent = nullptr);
    ~RegisterWidget();

    void setSocket(std::shared_ptr<asio::ip::tcp::socket> socket)
    {
        rsocket_ = socket;
    }

    void regist(void)
    {

    }

private slots:
    void on_rregist_clicked(void);

signals:
    void backToLogin();

private:
    Ui::Form ui;
    std::shared_ptr<asio::ip::tcp::socket> rsocket_;
    
};

