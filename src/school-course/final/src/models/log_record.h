#ifndef _FINAL_MODELS_LOG_RECORD_H_
#define _FINAL_MODELS_LOG_RECORD_H_

#include <string>


struct LogRecord
{
    std::string timestamp;
    std::string source;
    std::string level;
    std::string message;
    int status_code = 0;
    int duration_ms = 0;
};


#endif
