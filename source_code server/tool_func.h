#pragma once
#include"Post.h"
#include<ctime>
#include <boost/locale.hpp>

extern std::string getCurrentDateTime();
extern std::string gbk_to_utf8(const std::string& gbk_str);
extern std::string utf8_to_gbk(const std::string& utf8_str);