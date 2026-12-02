#include "serializer.h"
#include "object_type.h"
#include "models/node_state.h"
#include "models/report.h"
#include "models/task_state.h"

#include <fstream>
#include <sstream>


Serializer::Serializer()
{
    registerType(TaskObjectType, []() { return std::make_unique<TaskState>(); });
    registerType(NodeObjectType, []() { return std::make_unique<NodeState>(); });
    registerType(ReportObjectType, []() { return std::make_unique<Report>(); });
}


bool Serializer::registerType(int type, const ObjectFactory &factory)
{
    if (!factory || m_factories.end() != m_factories.find(type)) return false;

    m_factories[type] = factory;
    return true;
}


bool Serializer::serialize(std::ostream &out, const std::vector<std::unique_ptr<IsSerializable>> &objects) const
{
    out << "FINAL_STATE 1\n";

    for (const auto &object : objects)
    {
        if (!object || m_factories.end() == m_factories.find(object->type())) return false;

        out << object->type() << ' ';
        if (!object->serialize(out)) return false;
        out << '\n';
    }

    return static_cast<bool>(out);
}


bool Serializer::deserialize(std::istream &in, std::vector<std::unique_ptr<IsSerializable>> &objects) const
{
    std::string header;
    if (!std::getline(in, header) || "FINAL_STATE 1" != header) return false;

    std::vector<std::unique_ptr<IsSerializable>> restored;
    std::string line;

    while (std::getline(in, line))
    {
        std::istringstream record(line);
        int type;
        if (!(record >> type)) return false;

        auto factory = m_factories.find(type);
        if (m_factories.end() == factory) return false;

        auto object = factory->second();
        if (!object || !object->deserialize(record) || !(record >> std::ws).eof()) return false;

        restored.push_back(std::move(object));
    }

    if (!in.eof()) return false;

    objects.swap(restored);
    return true;
}


bool Serializer::serialize(const char *path, const std::vector<std::unique_ptr<IsSerializable>> &objects) const
{
    // 先完成编码再替换文件，避免对象编码失败时清空旧数据。
    std::ostringstream data;
    if (!serialize(data, objects)) return false;

    std::ofstream out(path);
    if (!(out << data.str())) return false;

    out.close();

    return static_cast<bool>(out);
}


bool Serializer::deserialize(const char *path, std::vector<std::unique_ptr<IsSerializable>> &objects) const
{
    std::ifstream in(path);
    return in && deserialize(in, objects);
}
