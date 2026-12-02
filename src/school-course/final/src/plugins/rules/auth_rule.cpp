#include "plugins/plugin_api.h"


extern "C" int api_version() { return 1; }


extern "C" int inspect(const LogRecord *record)
{
    return "auth" == record->source && std::string::npos != record->message.find("LOGIN_FAILED");
}
