#ifndef _FINAL_SERIALIZATION_OBJECT_CODEC_H_
#define _FINAL_SERIALIZATION_OBJECT_CODEC_H_

#include "isserializable.h"

#include <string>


std::string encodeObject(const IsSerializable &object);

bool decodeObject(const std::string &data, IsSerializable &object);


#endif
