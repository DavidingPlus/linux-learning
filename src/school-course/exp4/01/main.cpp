#include "../common/plugin.h"


int main()
{
    Plugin library("./libfunctions.so");
    if (!library) return 1;

    auto f = reinterpret_cast<void (*)()>(library.symbol("f"));
    if (!f) return 1;
    f();
}
