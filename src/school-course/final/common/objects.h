#ifndef _FINAL_OBJECTS_H_
#define _FINAL_OBJECTS_H_

#include "isserializable.h"

#include <cstdint>
#include <string>


enum ObjectType
{
    TaskObjectType = 1,
    NodeObjectType = 2,
    ReportObjectType = 3
};


struct TaskState : public IsSerializable
{
    std::string task_id;
    std::string source;
    int begin_record = 0;
    int end_record = 0;
    int next_record = 0;
    int processed_count = 0;
    int info_count = 0;
    int warn_count = 0;
    int error_count = 0;
    int anomaly_count = 0;
    std::string rule_version;
    std::string node_id;
    std::string status = "pending";

    int type() const override { return TaskObjectType; }

    bool serialize(std::ostream &out) const override;

    bool deserialize(std::istream &in) override;

    void print() const override;

    std::string summary() const;
};


struct NodeState : public IsSerializable
{
    std::string node_id;
    std::string status = "idle";
    std::int64_t last_heartbeat = 0;
    std::string task_id;
    std::string rule_version;

    int type() const override { return NodeObjectType; }

    bool serialize(std::ostream &out) const override;

    bool deserialize(std::istream &in) override;

    void print() const override;
};


struct Report : public TaskState
{
    Report() = default;

    explicit Report(const TaskState &task) : TaskState(task) {}

    int type() const override { return ReportObjectType; }
};


std::string encodeObject(const IsSerializable &object);

bool decodeObject(const std::string &data, IsSerializable &object);

bool validName(const std::string &name);


#endif
