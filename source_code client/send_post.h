#pragma once
#include "viewposts.h"
#include "head.h"
#include <asio.hpp>
#include <vector>
using std::vector;

extern bool send_more;
extern void image_send(tcp::socket& socket);
extern void send_post(tcp::socket& socket);
extern void like_func(tcp::socket& socket,string);
extern postsDetail Sendpd;