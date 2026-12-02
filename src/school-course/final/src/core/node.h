#ifndef _FINAL_CORE_NODE_H_
#define _FINAL_CORE_NODE_H_

#include "models/task_state.h"
#include "plugins/rule_set.h"
#include "utils/socket.h"

#include <atomic>
#include <mutex>
#include <string>
#include <thread>


class Node
{

public:

    Node(int fd, const std::string &id);

    bool run();


private:

    bool send(MessageType type, const std::string &payload);

    bool onPlugin(const std::string &payload);

    bool onTask(const std::string &payload);

    bool onMigrate(const std::string &taskId);

    int m_fd;

    std::string m_id;

    std::mutex m_send_mutex;

    std::atomic<bool> m_stop{false};

    std::atomic<bool> m_pause{false};

    std::atomic<bool> m_busy{false};

    std::thread m_worker;

    TaskState m_task;

    RuleSet m_rules;

    RuleSet m_candidate;
};


#endif
