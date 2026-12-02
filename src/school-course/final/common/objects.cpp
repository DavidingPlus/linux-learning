#include "objects.h"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <iostream>
#include <sstream>


bool TaskState::serialize(std::ostream &out) const
{
    return static_cast<bool>(out << std::quoted(task_id) << ' ' << std::quoted(source) << ' '
                                << begin_record << ' ' << end_record << ' ' << next_record << ' '
                                << processed_count << ' ' << info_count << ' ' << warn_count << ' '
                                << error_count << ' ' << anomaly_count << ' ' << std::quoted(rule_version) << ' '
                                << std::quoted(node_id) << ' ' << std::quoted(status));
}


bool TaskState::deserialize(std::istream &in)
{
    if (!(in >> std::quoted(task_id) >> std::quoted(source)
             >> begin_record >> end_record >> next_record >> processed_count
             >> info_count >> warn_count >> error_count >> anomaly_count
             >> std::quoted(rule_version) >> std::quoted(node_id) >> std::quoted(status))) return false;

    return validName(task_id) && ("auth" == source || "http" == source) &&
           begin_record >= 0 && end_record > begin_record && next_record >= begin_record && next_record <= end_record &&
           processed_count == next_record - begin_record && info_count >= 0 && warn_count >= 0 && error_count >= 0 &&
           static_cast<std::int64_t>(info_count) + warn_count + error_count == processed_count &&
           anomaly_count >= 0 && anomaly_count <= processed_count &&
           ("v1" == rule_version || "v2" == rule_version) && ("A" == node_id || "B" == node_id);
}


std::string TaskState::summary() const
{
    std::ostringstream out;
    out << "task=" << task_id << " node=" << node_id << " source=" << source << " version=" << rule_version
        << " processed=" << processed_count << " info=" << info_count << " warn=" << warn_count
        << " error=" << error_count << " anomaly=" << anomaly_count << " next=" << next_record << " status=" << status;
    return out.str();
}


void TaskState::print() const
{
    std::cout << summary() << '\n';
}


bool NodeState::serialize(std::ostream &out) const
{
    return static_cast<bool>(out << std::quoted(node_id) << ' ' << std::quoted(status) << ' ' << last_heartbeat << ' '
                                << std::quoted(task_id) << ' ' << std::quoted(rule_version));
}


bool NodeState::deserialize(std::istream &in)
{
    return static_cast<bool>(in >> std::quoted(node_id) >> std::quoted(status) >> last_heartbeat
                               >> std::quoted(task_id) >> std::quoted(rule_version));
}


void NodeState::print() const
{
    std::cout << "node=" << node_id << " status=" << status << " task=" << task_id
              << " version=" << rule_version << " heartbeat=" << last_heartbeat << '\n';
}


std::string encodeObject(const IsSerializable &object)
{
    std::ostringstream out;
    object.serialize(out);
    return out.str();
}


bool decodeObject(const std::string &data, IsSerializable &object)
{
    std::istringstream in(data);
    if (!object.deserialize(in)) return false;
    return (in >> std::ws).eof();
}


bool validName(const std::string &name)
{
    return !name.empty() && std::all_of(name.begin(), name.end(), [](unsigned char ch)
                                      { return std::isalnum(ch) || '_' == ch || '-' == ch; });
}
