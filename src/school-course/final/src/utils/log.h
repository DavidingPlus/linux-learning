#ifndef _FINAL_UTILS_LOG_H_
#define _FINAL_UTILS_LOG_H_

#include "models/log_record.h"

#include <string>


bool parseAuthLine(const std::string &line, LogRecord &record);

bool parseHttpLine(const std::string &line, LogRecord &record);

bool prepareLogs(const std::string &dataDir, const std::string &outputDir);


#endif
