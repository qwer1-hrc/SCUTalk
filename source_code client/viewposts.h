#pragma once

#include <asio.hpp>
#include <vector>
#include <string>

using std::vector;
using std::string;

class posts
{
public:
    posts(string i = "", string a = "", string t1 = "",
        string t2 = "", string l = "")
        :id(i), author(a), title(t1), time(t2), likes(l)
    {

    }
    string id, author, title, time, likes;
};

class postsDetail
{
public:
    postsDetail(posts c, string a = "")
    {
        content = a;
        p = c;
    }
    postsDetail()
    {
        posts c;
        p = c;
        content = "";
    }

    void setImage(string loc)
    {
        Image.push_back(loc);
    }
    
    void setcontent(string c)
    {
        content = c;
    }

    void clear()
    {
        posts a;
        p = a;
        content = "";
        Image.clear();
    }

    posts p;
    string content;
    vector<string>Image;
};

extern std::vector<posts> postlist;  
extern postsDetail pd;
extern bool hasImage;
extern void view_posts(asio::ip::tcp::socket&);
extern void posts_detail(asio::ip::tcp::socket&, posts);
extern void recommend(asio::ip::tcp::socket&);
