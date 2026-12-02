#include "node_state.h"
#include "serialization/object_type.h"

#include <iomanip>
#include <iostream>


int NodeState::type() const
{
    return NodeObjectType;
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
