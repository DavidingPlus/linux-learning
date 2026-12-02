#include "log.h"
#include "objects.h"
#include "plugin.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <thread>


bool parseAuthLine(const std::string &line, LogRecord &record)
{
    std::istringstream in(line);
    std::string user, event;
    record = LogRecord();
    record.source = "auth";
    if (!std::getline(in, record.timestamp, '|') || !std::getline(in, record.level, '|') ||
        !std::getline(in, user, '|') || !std::getline(in, event)) return false;
    record.message = user + " " + event;
    return !record.timestamp.empty() && !user.empty() && !event.empty() &&
           ("INFO" == record.level || "WARN" == record.level || "ERROR" == record.level);
}


bool parseHttpLine(const std::string &line, LogRecord &record)
{
    std::istringstream in(line);
    std::string method, path;
    record = LogRecord();
    record.source = "http";
    if (!(in >> record.timestamp >> method >> path >> record.status_code >> record.duration_ms)) return false;
    record.message = method + " " + path;
    record.level = record.status_code >= 500 ? "ERROR" : record.status_code >= 400 ? "WARN" : "INFO";
    return record.duration_ms >= 0;
}


bool prepareLogs(const std::string &dataDir, const std::string &outputDir)
{
    std::filesystem::create_directories(outputDir);
    for (const std::string source : {"auth", "http"})
    {
        std::ifstream in(dataDir + "/" + ("auth" == source ? "auth.log" : "access.log"));
        std::ofstream out(outputDir + "/" + source + ".log");
        if (!in || !out) return false;
        std::string line;
        while (std::getline(in, line))
        {
            LogRecord record;
            if (!("auth" == source ? parseAuthLine(line, record) : parseHttpLine(line, record))) return false;
            out << std::quoted(record.timestamp) << ' ' << record.source << ' ' << record.level << ' '
                << std::quoted(record.message) << ' ' << record.status_code << ' ' << record.duration_ms << '\n';
        }
        out.close();
        if (!in.eof() || !out) return false;
    }
    return true;
}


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
