#include "common/log.h"
#include "common/objects.h"
#include "common/serializer.h"
#include "common/socket.h"

#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

#include <atomic>
#include <cerrno>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <mutex>
#include <sstream>
#include <thread>


struct Connection
{
    int fd = -1;
    NodeState state;
    std::mutex send_mutex;
    std::thread receiver;
    std::string pending_version;
    int plugin_results = 0;
    bool update_failed = false;
};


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


void Center::print(const std::string &line)
{
    std::lock_guard<std::mutex> lock(m_output_mutex);
    std::cout << line << '\n';
}


bool Center::send(int node, MessageType type, const std::string &payload)
{
    std::lock_guard<std::mutex> lock(m_nodes[node].send_mutex);
    if (sendMessage(m_nodes[node].fd, type, payload)) return true;
    shutdown(m_nodes[node].fd, SHUT_RDWR);
    print("ERROR send failed node=" + m_nodes[node].state.node_id);
    return false;
}


bool Center::allIdle() const
{
    return m_migrations.empty() && "idle" == m_nodes[0].state.status && "idle" == m_nodes[1].state.status;
}


void Center::receive(int node)
{
    auto &connection = m_nodes[node];
    MessageType type;
    std::string payload;
    while (recvMessage(connection.fd, type, payload))
    {
        if (MessageType::Heartbeat == type)
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            connection.state.last_heartbeat = std::time(nullptr);
        }
        else if (MessageType::PluginResult == type)
        {
            std::istringstream in(payload);
            std::string version, kind;
            int success;
            if (!(in >> version >> kind >> success)) break;
            std::lock_guard<std::mutex> lock(m_mutex);
            if (version != connection.pending_version) break;
            connection.update_failed = connection.update_failed || 1 != success;
            ++connection.plugin_results;
            print("PLUGIN_RESULT " + connection.state.node_id + " " + payload);
            if (2 == connection.plugin_results)
            {
                if (!connection.update_failed) connection.state.rule_version = version;
                connection.state.status = "idle";
                print((connection.update_failed ? "RULE_FAILED " : "RULE_READY ") + connection.state.node_id + " " + version);
            }
        }
        else if (MessageType::Progress == type || MessageType::Report == type || MessageType::Checkpoint == type)
        {
            TaskState task;
            if (!decodeObject(payload, task)) break;
            int target = -1;
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                auto current = m_tasks.find(task.task_id);
                if (m_tasks.end() == current || current->second.node_id != connection.state.node_id) break;
                m_tasks[task.task_id] = task;
                if (MessageType::Progress == type) print("PROGRESS " + task.summary());
                else if (MessageType::Report == type)
                {
                    m_reports[task.task_id] = Report(task);
                    connection.state.status = "idle";
                    connection.state.task_id.clear();
                    auto pending = m_migrations.find(task.task_id);
                    if (m_migrations.end() != pending)
                    {
                        m_nodes[pending->second].state.status = "idle";
                        m_nodes[pending->second].state.task_id.clear();
                        m_migrations.erase(pending);
                    }
                    print("REPORT " + task.summary());
                }
                else
                {
                    auto pending = m_migrations.find(task.task_id);
                    if (m_migrations.end() == pending) break;
                    target = pending->second;
                    m_migrations.erase(pending);
                    connection.state.status = "idle";
                    connection.state.task_id.clear();
                    print("CHECKPOINT " + task.summary());
                    task.node_id = m_nodes[target].state.node_id;
                    task.status = "running";
                    m_tasks[task.task_id] = task;
                    m_nodes[target].state.status = "busy";
                }
            }
            if (-1 != target)
            {
                std::ofstream out("runtime/checkpoints/" + task.task_id + ".checkpoint");
                if (!task.serialize(out)) print("ERROR checkpoint file");
                print("RESUME " + task.summary());
                send(target, MessageType::Analyze, encodeObject(task));
            }
        }
        else break;
    }

    std::lock_guard<std::mutex> lock(m_mutex);
    connection.state.status = "offline";
    if (!m_stop) print("DISCONNECTED " + connection.state.node_id);
}


void Center::status()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    for (const auto &node : m_nodes) print("NODE_STATE " + encodeObject(node.state));
    for (const auto &entry : m_tasks) print("TASK_STATE " + entry.second.summary());
    print("STATUS_END");
}


void Center::update(const std::string &version)
{
    if ("v1" != version && "v2" != version)
    {
        print("ERROR update v1|v2");
        return;
    }
    std::string payloads[2];
    int index = 0;
    for (const std::string kind : {"auth", "http"})
    {
        std::string path = "plugins/lib" + kind + "_rule" + ("http" == kind ? "_" + version : "") + ".so";
        std::ifstream in(path, std::ios::binary);
        if (!in)
        {
            print("ERROR cannot open " + path);
            return;
        }
        payloads[index++] = version + " " + kind + "\n" + std::string(std::istreambuf_iterator<char>(in), {});
    }
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (!allIdle())
        {
            print("ERROR update requires two idle nodes");
            return;
        }
        for (auto &node : m_nodes)
        {
            node.state.status = "updating";
            node.pending_version = version;
            node.plugin_results = 0;
            node.update_failed = false;
        }
    }
    for (int node = 0; node < 2; ++node)
        for (const auto &payload : payloads)
            if (!send(node, MessageType::Plugin, payload)) return;
}


void Center::startTask(TaskState task)
{
    int node = "A" == task.node_id ? 0 : "B" == task.node_id ? 1 : -1;
    if (-1 == node || !validName(task.task_id) || ("auth" != task.source && "http" != task.source) ||
        task.begin_record < 0 || task.end_record <= task.begin_record)
    {
        print("ERROR invalid task");
        return;
    }
    std::ifstream in("runtime/logs/" + task.source + ".log");
    std::string line;
    int count = 0;
    while (std::getline(in, line)) ++count;
    if (task.end_record > count)
    {
        print("ERROR task range exceeds log size");
        return;
    }
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto &state = m_nodes[node].state;
        if ("idle" != state.status || state.rule_version.empty() || m_tasks.count(task.task_id) || !m_migrations.empty())
        {
            print("ERROR node busy, rules missing, duplicate task or migration pending");
            return;
        }
        task.next_record = task.begin_record;
        task.rule_version = state.rule_version;
        task.status = "running";
        state.status = "busy";
        state.task_id = task.task_id;
        m_tasks[task.task_id] = task;
    }
    print("START " + task.summary());
    send(node, MessageType::Analyze, encodeObject(task));
}


void Center::migrate(const std::string &taskId, const std::string &targetId)
{
    int target = "A" == targetId ? 0 : "B" == targetId ? 1 : -1;
    int source;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto task = m_tasks.find(taskId);
        if (-1 == target || m_tasks.end() == task || "running" != task->second.status || !m_migrations.empty() ||
            "idle" != m_nodes[target].state.status || task->second.rule_version != m_nodes[target].state.rule_version)
        {
            print("ERROR migration requires a running task and an idle target with the same rules");
            return;
        }
        source = "A" == task->second.node_id ? 0 : 1;
        m_migrations[taskId] = target;
        m_nodes[target].state.status = "reserved";
        m_nodes[target].state.task_id = taskId;
    }
    print("MIGRATE task=" + taskId + " target=" + targetId);
    send(source, MessageType::Migrate, taskId);
}


void Center::save(const std::string &path)
{
    std::vector<std::unique_ptr<IsSerializable>> objects;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (!allIdle())
        {
            print("ERROR save requires idle nodes");
            return;
        }
        for (const auto &entry : m_tasks) objects.push_back(std::make_unique<TaskState>(entry.second));
        for (const auto &node : m_nodes) objects.push_back(std::make_unique<NodeState>(node.state));
        for (const auto &entry : m_reports) objects.push_back(std::make_unique<Report>(entry.second));
    }
    print(Serializer().serialize(path.c_str(), objects) ? "SAVED " + path : "ERROR save " + path);
}


void Center::load(const std::string &path)
{
    std::vector<std::unique_ptr<IsSerializable>> objects;
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!allIdle() || !Serializer().deserialize(path.c_str(), objects))
    {
        print("ERROR load requires idle nodes and a valid state file");
        return;
    }
    // 文件里的节点是历史快照，不能覆盖仍然在线的连接和规则状态。
    m_tasks.clear();
    m_reports.clear();
    for (const auto &object : objects)
    {
        if (TaskObjectType == object->type())
        {
            const auto &task = static_cast<const TaskState &>(*object);
            m_tasks[task.task_id] = task;
        }
        else if (ReportObjectType == object->type())
        {
            const auto &report = static_cast<const Report &>(*object);
            m_reports[report.task_id] = report;
        }
        print("RESTORED type=" + std::to_string(object->type()) + " " + encodeObject(*object));
    }
    print("LOADED " + path + " objects=" + std::to_string(objects.size()));
}


bool Center::run(int listener)
{
    bool success = true;
    for (int i = 0; i < 2; ++i)
    {
        int fd = acceptClient(listener);
        MessageType type;
        std::string id;
        if (-1 == fd || !recvMessage(fd, type, id) || MessageType::Register != type || ("A" != id && "B" != id))
        {
            if (-1 != fd) close(fd);
            success = false;
            break;
        }
        int node = "A" == id ? 0 : 1;
        if (-1 != m_nodes[node].fd)
        {
            close(fd);
            success = false;
            break;
        }
        m_nodes[node].fd = fd;
        m_nodes[node].state.node_id = id;
        m_nodes[node].state.last_heartbeat = std::time(nullptr);
        print("REGISTER " + id);
        m_nodes[node].receiver = std::thread(&Center::receive, this, node);
    }
    close(listener);

    if (success)
    {
        print("READY commands: status | update v1|v2 | run ID A|B auth|http BEGIN END | migrate ID A|B | save PATH | load PATH | quit");
        std::string line;
        while (std::getline(std::cin, line))
        {
            std::istringstream in(line);
            std::string command, argument, target;
            in >> command;
            if ("status" == command) status();
            else if ("update" == command && in >> argument) update(argument);
            else if ("run" == command)
            {
                TaskState task;
                if (in >> task.task_id >> task.node_id >> task.source >> task.begin_record >> task.end_record) startTask(task);
                else print("ERROR run ID A|B auth|http BEGIN END");
            }
            else if ("migrate" == command && in >> argument >> target) migrate(argument, target);
            else if ("save" == command && in >> argument) save(argument);
            else if ("load" == command && in >> argument) load(argument);
            else if ("quit" == command)
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                if (allIdle() || "offline" == m_nodes[0].state.status || "offline" == m_nodes[1].state.status) break;
                print("ERROR wait for tasks and plugin updates before quit");
            }
            else print("ERROR unknown command or arguments");
        }
    }

    m_stop = true;
    for (int node = 0; node < 2; ++node)
    {
        if (-1 == m_nodes[node].fd) continue;
        send(node, MessageType::Quit, "");
        shutdown(m_nodes[node].fd, SHUT_RDWR);
    }
    for (auto &node : m_nodes)
    {
        if (node.receiver.joinable()) node.receiver.join();
        if (-1 != node.fd) close(node.fd);
    }
    return success;
}


int main(int argc, char **argv)
{
    std::cout << std::unitbuf;
    int port = 25300;
    if (argc > 1)
    {
        std::istringstream in(argv[1]);
        if (!(in >> port) || !(in >> std::ws).eof()) port = -1;
    }
    if (argc > 2 || port < 0 || port > 65535)
    {
        std::cerr << "usage: " << argv[0] << " [port]\n";
        return EXIT_FAILURE;
    }

    std::filesystem::create_directories("runtime/checkpoints");
    pid_t pid = fork();
    if (pid < 0) return EXIT_FAILURE;
    if (0 == pid)
    {
        bool success = prepareLogs("data", "runtime/logs");
        std::cout << "PREPARE child=" << getpid() << " parent=" << getppid() << " success=" << success << '\n';
        return success ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    int status;
    while (-1 == waitpid(pid, &status, 0))
        if (EINTR != errno) return EXIT_FAILURE;
    if (!WIFEXITED(status) || 0 != WEXITSTATUS(status)) return EXIT_FAILURE;
    std::cout << "PREPARED parent=" << getpid() << " child=" << pid << " exit=" << WEXITSTATUS(status) << '\n';

    int listener = listenServer(port);
    if (-1 == listener) return EXIT_FAILURE;
    sockaddr_in address = {};
    socklen_t size = sizeof(address);
    if (-1 == getsockname(listener, reinterpret_cast<sockaddr *>(&address), &size))
    {
        close(listener);
        return EXIT_FAILURE;
    }
    std::cout << "LISTENING port=" << ntohs(address.sin_port) << '\n';
    Center center;
    return center.run(listener) ? EXIT_SUCCESS : EXIT_FAILURE;
}
