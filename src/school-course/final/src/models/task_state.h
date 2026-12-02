#ifndef _FINAL_MODELS_TASK_STATE_H_
#define _FINAL_MODELS_TASK_STATE_H_

#include "serialization/isserializable.h"

#include <string>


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

    int type() const override;

    bool serialize(std::ostream &out) const override;

    bool deserialize(std::istream &in) override;

    void print() const override;

    std::string summary() const;
};


#endif
