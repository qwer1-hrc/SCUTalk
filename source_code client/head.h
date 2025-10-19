#pragma once
#include <iostream>
#include <asio.hpp>
#include <string>
#include <fstream>
#include <iomanip>

using asio::ip::tcp;
using namespace std;

class UserInfo
{
public:
	UserInfo(string a,string b,string c)
	{
		id = a;
		phone = b;
		password = c;
	}
	UserInfo()
	{
		id = "";
		phone = "";
		password = "";
	}

	void setid(string a) { id = a; }
	void setphone(string b) { phone = b; }
	void setpassword(string c) { password = c; }
	string getid() { return id; }
	string getphone() { return phone; }
	string getpassword() { return password; }

	void clear()
	{
		id = "";
		phone = "";
		password = "";
	}

private:
	string id, phone, password;
};

const int max_length = 8192;

extern void login(tcp::socket& socket);
extern void registration(tcp::socket& socket);
extern void exit(tcp::socket& socket);