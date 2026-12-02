#include "../common/plugin.h"

#include <cstring>
#include <iostream>


int main(int argc, char **argv)
{
    if (argc != 2)
    {
        std::cerr << "usage: " << argv[0] << " help|ID\n";
        return 1;
    }

    auto names = pluginNames();
    if (names.empty()) return 1;
    for (const auto &name : names)
    {
        Plugin plugin(name);
        if (!plugin) return 1;
        if (std::strcmp(argv[1], "help") == 0)
        {
            auto help = reinterpret_cast<void (*)()>(plugin.symbol("Help"));
            if (!help) return 1;
            help();
        }
        else
        {
            auto getID = reinterpret_cast<int (*)()>(plugin.symbol("GetID"));
            auto print = reinterpret_cast<void (*)()>(plugin.symbol("Print"));
            if (!getID || !print) return 1;
            if (std::to_string(getID()) == argv[1])
            {
                print();
                return 0;
            }
        }
    }
    if (std::strcmp(argv[1], "help") != 0)
    {
        std::cerr << "unknown function ID: " << argv[1] << '\n';
        return 1;
    }
}
