#pragma once

#include <QtWidgets/QWidget>
#include <asio.hpp>
#include "ui_ConnectionTest0.h"
#include "register.h"

class ConnectionTest0 : public QWidget
{
    Q_OBJECT

public:
    ConnectionTest0(QWidget* parent = nullptr);

    ~ConnectionTest0();

    void setSocket(std::shared_ptr<asio::ip::tcp::socket> socket)
    {
        socket_ = socket;
    }

private slots:
    void on_pushButton_clicked();
    void on_registButton_clicked();

private:
    RegisterWidget* registerWindow = nullptr;
    Ui::ConnectionTest0Class ui;
    Ui::Form registui;
    std::shared_ptr<asio::ip::tcp::socket> socket_;
    
};
