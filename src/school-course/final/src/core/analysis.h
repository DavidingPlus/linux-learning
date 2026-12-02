#ifndef _FINAL_CORE_ANALYSIS_H_
#define _FINAL_CORE_ANALYSIS_H_

#include <atomic>
#include <functional>
#include <string>


struct TaskState;
struct RuleSet;

bool analyze(TaskState &task, const std::string &path, const RuleSet &rules, const std::atomic<bool> &pause,
             const std::function<void(const TaskState &)> &progress, int delayMs = 5);


#endif
