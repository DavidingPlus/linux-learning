#include "validation.h"

#include <algorithm>
#include <cctype>


bool validName(const std::string &name)
{
    return !name.empty() && std::all_of(name.begin(), name.end(), [](unsigned char ch)
                                      { return std::isalnum(ch) || '_' == ch || '-' == ch; });
}
