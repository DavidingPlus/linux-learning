#include <iostream>


extern "C" void Print()
{
    std::cout << "Hello World!\n";
}

extern "C" void Help()
{
    std::cout << "Function ID 1 : This function will print hello world.\n";
}

extern "C" int GetID()
{
    return 1;
}
