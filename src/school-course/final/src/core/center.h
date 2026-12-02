#ifndef _FINAL_CORE_CENTER_H_
#define _FINAL_CORE_CENTER_H_

#include "connection.h"
#include "models/report.h"
#include "models/task_state.h"
#include "utils/socket.h"

#include <atomic>
#include <map>
#include <mutex>
#include <string>


class Center
{

public:

    bool run(int listener);


private:

    void print(const std::string &line);

    bool send(int node, MessageType type, const std::string &payload);

    void receive(int node);

    bool allIdle() const;

    void status();

    void update(const std::string &version);

    void startTask(TaskState task);

    void migrate(const std::string &taskId, const std::string &targetId);

    void save(const std::string &path);

    void load(const std::string &path);

    Connection m_nodes[2];

    std::map<std::string, TaskState> m_tasks;

    std::map<std::string, Report> m_reports;

    std::map<std::string, int> m_migrations;

    std::mutex m_mutex;

    std::mutex m_output_mutex;

    std::atomic<bool> m_stop{false};
};


#endif
