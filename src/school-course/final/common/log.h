#ifndef _FINAL_LOG_H_
#define _FINAL_LOG_H_

#include <atomic>
#include <functional>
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


struct TaskState;
class RuleSet;

bool parseAuthLine(const std::string &line, LogRecord &record);

bool parseHttpLine(const std::string &line, LogRecord &record);

bool prepareLogs(const std::string &dataDir, const std::string &outputDir);

bool analyze(TaskState &task, const std::string &path, const RuleSet &rules, const std::atomic<bool> &pause,
             const std::function<void(const TaskState &)> &progress, int delayMs = 5);


#endif
