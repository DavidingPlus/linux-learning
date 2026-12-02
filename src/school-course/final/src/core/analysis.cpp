#include "analysis.h"
#include "models/task_state.h"
#include "plugins/rule_set.h"

#include <chrono>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <thread>


bool analyze(TaskState &task, const std::string &path, const RuleSet &rules, const std::atomic<bool> &pause,
             const std::function<void(const TaskState &)> &progress, int delayMs)
{
    std::ifstream in(path);
    if (!in || !rules.ready()) return false;

    std::string line;
    for (int i = 0; i < task.next_record; ++i)
        if (!std::getline(in, line)) return false;

    task.status = "running";
    while (task.next_record < task.end_record)
    {
        if (pause)
        {
            task.status = "paused";
            return true;
        }

        if (!std::getline(in, line)) return false;

        std::istringstream recordIn(line);
        LogRecord record;
        if (!(recordIn >> std::quoted(record.timestamp) >> record.source >> record.level >> std::quoted(record.message)
                       >> record.status_code >> record.duration_ms)) return false;

        if ("INFO" == record.level) ++task.info_count;
        else if ("WARN" == record.level) ++task.warn_count;
        else if ("ERROR" == record.level) ++task.error_count;
        else return false;

        if (rules.matches(record)) ++task.anomaly_count;
        ++task.processed_count;
        ++task.next_record;

        if (0 == task.processed_count % 100 && progress) progress(task);
        if (delayMs > 0) std::this_thread::sleep_for(std::chrono::milliseconds(delayMs));
    }

    task.status = "done";
    return true;
}
