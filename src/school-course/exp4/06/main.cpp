#include "../common/plugin.h"
#include "printplugin.h"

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
        Plugin library(name);
        if (!library) return 1;
        auto create = reinterpret_cast<PrintPlugin *(*)()>(library.symbol("CreateObj"));
        if (!create) return 1;
        PrintPlugin *plugin = create();
        if (!plugin)
        {
            std::cerr << "failed to create plugin: " << name << '\n';
            return 1;
        }
        if (std::strcmp(argv[1], "help") == 0)
            plugin->help();
        else if (std::to_string(plugin->id()) == argv[1])
        {
            plugin->print();
            return 0;
        }
    }
    if (std::strcmp(argv[1], "help") != 0)
    {
        std::cerr << "unknown function ID: " << argv[1] << '\n';
        return 1;
    }
}
