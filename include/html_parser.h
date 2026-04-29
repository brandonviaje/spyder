#pragma once

#include <string>

class HTMLParser
{
private:
    struct WebPage
    {
        std::string url;
        std::string title;
        std::string content;
    };

public:
    void parseHTML();   

};