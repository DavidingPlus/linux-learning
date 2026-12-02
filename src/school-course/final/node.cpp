#include "common/log.h"
#include "common/objects.h"
#include "common/plugin.h"
#include "common/socket.h"

#include <sys/socket.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>
#include <sstream>
#include <thread>


class Node
{

public:

    Node(int fd, const std::string &id) : m_fd(fd), m_id(id) {}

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


bool Node::send(MessageType type, const std::string &payload)
{
    std::lock_guard<std::mutex> lock(m_send_mutex);
    if (sendMessage(m_fd, type, payload)) return true;
    m_stop = true;
    shutdown(m_fd, SHUT_RDWR);
    return false;
}


bool Node::onPlugin(const std::string &payload)
{
    if (m_busy) return false;
    if (m_worker.joinable()) m_worker.join();

    size_t split = payload.find('\n');
    if (std::string::npos == split) return false;
    std::istringstream meta(payload.substr(0, split));
    std::string version, kind;
    if (!(meta >> version >> kind) || ("v1" != version && "v2" != version) || ("auth" != kind && "http" != kind)) return false;
    if (m_rules.version == version) return send(MessageType::PluginResult, version + " " + kind + " 1");

    if ("auth" == kind)
    {
        m_candidate = RuleSet();
        m_candidate.version = version;
    }
    if (m_candidate.version != version) return false;

    std::string directory = "runtime/" + m_id + "/" + version;
    std::filesystem::create_directories(directory);
    std::string path = directory + "/" + kind + ".so";
    std::ofstream out(path, std::ios::binary);
    out.write(payload.data() + split + 1, payload.size() - split - 1);
    out.close();
    auto rule = std::make_unique<Rule>();
    bool loaded = out && rule->load(path);
    if (loaded)
    {
        if ("auth" == kind) m_candidate.auth = std::move(rule);
        else m_candidate.http = std::move(rule);
        if (m_candidate.ready()) m_rules = std::move(m_candidate);
    }
    std::cout << "PLUGIN " << m_id << ' ' << version << ' ' << kind << " success=" << loaded << '\n';
    return send(MessageType::PluginResult, version + " " + kind + (loaded ? " 1" : " 0"));
}


bool Node::onTask(const std::string &payload)
{
    if (m_busy) return false;
    if (m_worker.joinable()) m_worker.join();
    if (!decodeObject(payload, m_task) || m_task.node_id != m_id || !m_rules.ready() ||
        m_task.rule_version != m_rules.version) return false;

    m_pause = false;
    m_busy = true;
    m_worker = std::thread([this]()
    {
        // shortcut: 两节点读取本机共享日志目录，跨主机部署时再传输日志文件。
        bool success = analyze(m_task, "runtime/logs/" + m_task.source + ".log", m_rules, m_pause,
                               [this](const TaskState &task) { send(MessageType::Progress, encodeObject(task)); });
        if (!success) m_task.status = "failed";
        m_busy = false;
        if ("paused" != m_task.status) send(MessageType::Report, encodeObject(Report(m_task)));
    });
    return true;
}


bool Node::onMigrate(const std::string &taskId)
{
    if (taskId != m_task.task_id) return false;
    m_pause = true;
    if (m_worker.joinable()) m_worker.join();
    // 任务恰好完成时已经发送报告，由中心释放预留的目标节点。
    if ("paused" != m_task.status) return true;

    std::string path = "runtime/" + m_id + "/" + taskId + ".checkpoint";
    std::ofstream out(path);
    if (!m_task.serialize(out)) return false;
    out.close();
    if (!out) return false;
    std::cout << "CHECKPOINT " << m_task.summary() << '\n';
    return send(MessageType::Checkpoint, encodeObject(m_task));
}


bool Node::run()
{
    if (!send(MessageType::Register, m_id)) return false;
    std::cout << "NODE " << m_id << " pid=" << getpid() << '\n';
    std::thread heartbeat([this]()
    {
        while (!m_stop)
        {
            if (!send(MessageType::Heartbeat, m_id)) break;
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    });

    bool success = true;
    MessageType type;
    std::string payload;
    while (recvMessage(m_fd, type, payload))
    {
        if (MessageType::Quit == type) break;
        if (MessageType::Plugin == type) success = onPlugin(payload);
        else if (MessageType::Analyze == type) success = onTask(payload);
        else if (MessageType::Migrate == type) success = onMigrate(payload);
        else success = false;
        if (!success) break;
    }

    m_stop = true;
    m_pause = true;
    if (m_worker.joinable()) m_worker.join();
    heartbeat.join();
    close(m_fd);
    return success;
}


int main(int argc, char **argv)
{
    std::cout << std::unitbuf;
    int port = 25300;
    if (argc > 2)
    {
        std::istringstream in(argv[2]);
        if (!(in >> port) || !(in >> std::ws).eof()) port = -1;
    }
    if (argc < 2 || argc > 3 || (std::string("A") != argv[1] && std::string("B") != argv[1]) || port <= 0 || port > 65535)
    {
        std::cerr << "usage: " << argv[0] << " A|B [port]\n";
        return EXIT_FAILURE;
    }
    int fd = connectServer(port);
    if (-1 == fd) return EXIT_FAILURE;
    Node node(fd, argv[1]);
    return node.run() ? EXIT_SUCCESS : EXIT_FAILURE;
}
