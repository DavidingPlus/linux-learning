#include <iostream>


extern "C" void Print()
{
    std::cout << "Hello China!\n";
}

extern "C" void Help()
{
    std::cout << "Function ID 2 : This function will print hello china.\n";
}

extern "C" int GetID()
{
    return 2;
}
