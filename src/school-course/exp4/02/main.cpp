#include "../common/plugin.h"


int main()
{
    Plugin library("./libfunc.so");
    if (!library) return 1;

    auto print = reinterpret_cast<void (*)()>(library.symbol("Print"));
    if (!print) return 1;
    print();
}
