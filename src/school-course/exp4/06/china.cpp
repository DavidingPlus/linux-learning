#include "printplugin.h"

#include <iostream>


class ChinaPlugin : public PrintPlugin
{

public:

    void help() const override { std::cout << "Function ID 2 : This function will print hello china.\n"; }

    void print() const override { std::cout << "Hello China!\n"; }

    int id() const override { return 2; }
};


extern "C" PrintPlugin *CreateObj()
{
    static ChinaPlugin plugin;
    return &plugin;
}
