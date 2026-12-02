#include "printplugin.h"

#include <iostream>


class WorldPlugin : public PrintPlugin
{

public:

    void help() const override { std::cout << "Function ID 1 : This function will print hello world.\n"; }

    void print() const override { std::cout << "Hello World!\n"; }

    int id() const override { return 1; }
};


extern "C" PrintPlugin *CreateObj()
{
    static WorldPlugin plugin;
    return &plugin;
}
