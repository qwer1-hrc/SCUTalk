#pragma once
#include "Session.h"

class Login : public Session
{
protected:
    using Session::Session;
    
    void start_login();
    void read_username_for_login();
    void read_password_for_login();
    
    void start_register();
    void read_username_for_register();
    void read_phone_for_register();
    void read_password_for_register();
    
    void read_operation() override;
private:
    string username_buf_;
    string password_buf_;
    string phone_buf_;
};

