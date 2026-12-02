#include "log.h"

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>


// 解析登录日志：时间、级别、用户和事件。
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
    record.level = record.status_code >= 500 ? "ERROR" : record.status_code >= 400 ? "WARN"
                                                                                   : "INFO";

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
