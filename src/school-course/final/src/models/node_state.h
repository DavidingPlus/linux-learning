#ifndef _FINAL_MODELS_NODE_STATE_H_
#define _FINAL_MODELS_NODE_STATE_H_

#include "serialization/isserializable.h"

#include <cstdint>
#include <string>


struct NodeState : public IsSerializable
{
    std::string node_id;
    std::string status = "idle";
    std::int64_t last_heartbeat = 0;
    std::string task_id;
    std::string rule_version;

    int type() const override;

    bool serialize(std::ostream &out) const override;

    bool deserialize(std::istream &in) override;

    void print() const override;
};


#endif
