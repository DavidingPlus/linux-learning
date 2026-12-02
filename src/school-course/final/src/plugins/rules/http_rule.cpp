#include "plugins/plugin_api.h"


extern "C" int api_version() { return 1; }


extern "C" int inspect(const LogRecord *record)
{
    return "http" == record->source && (record->status_code >= 500 || record->duration_ms > HTTP_THRESHOLD);
}
