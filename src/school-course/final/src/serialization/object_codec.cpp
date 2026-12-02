#include "object_codec.h"

#include <sstream>


std::string encodeObject(const IsSerializable &object)
{
    std::ostringstream out;
    object.serialize(out);

    return out.str();
}


bool decodeObject(const std::string &data, IsSerializable &object)
{
    std::istringstream in(data);
    if (!object.deserialize(in)) return false;

    return (in >> std::ws).eof();
}
