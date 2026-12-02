#include "../common/plugin.h"


int main()
{
    auto names = pluginNames();
    if (names.empty()) return 1;

    for (const auto &name : names)
    {
        Plugin plugin(name);
        if (!plugin) return 1;
        auto print = reinterpret_cast<void (*)()>(plugin.symbol("Print"));
        if (!print) return 1;
        print();
    }
}
