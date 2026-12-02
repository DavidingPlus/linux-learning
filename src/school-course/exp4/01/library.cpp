#include <iostream>


extern "C" void f()
{
    std::cout << "f()\n";
}

extern "C" void g()
{
    std::cout << "g()\n";
}
