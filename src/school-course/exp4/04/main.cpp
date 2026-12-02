#include "../common/plugin.h"

#include <cstring>
#include <iostream>


int main(int argc, char **argv)
{
    if (argc != 2 || std::strcmp(argv[1], "help") != 0)
    {
        std::cerr << "usage: " << argv[0] << " help\n";
        return 1;
    }

    auto names = pluginNames();
    if (names.empty()) return 1;
    for (const auto &name : names)
    {
        Plugin plugin(name);
        if (!plugin) return 1;
        auto help = reinterpret_cast<void (*)()>(plugin.symbol("Help"));
        if (!help) return 1;
        help();
    }
}
