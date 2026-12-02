#include "core/analysis.h"
#include "models/node_state.h"
#include "models/report.h"
#include "models/task_state.h"
#include "plugins/rule_set.h"
#include "serialization/object_codec.h"
#include "serialization/object_type.h"
#include "serialization/serializer.h"
#include "utils/log.h"
#include "utils/socket.h"

#include <gtest/gtest.h>

#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

#include <atomic>
#include <filesystem>
#include <sstream>
#include <thread>


static RuleSet loadRules(const std::string &version)
{
    RuleSet rules;
    rules.version = version;
    rules.auth = std::make_unique<Rule>();
    rules.http = std::make_unique<Rule>();

    EXPECT_TRUE(rules.auth->load("plugins/libauth_rule.so"));
    EXPECT_TRUE(rules.http->load("plugins/libhttp_rule_" + version + ".so"));

    return rules;
}


static TaskState makeTask(const std::string &source, const std::string &version)
{
    TaskState task;
    task.task_id = "test";
    task.node_id = "A";
    task.source = source;
    task.rule_version = version;
    task.end_record = 1000;

    return task;
}


TEST(LogTest, ParseBothFormats)
{
    LogRecord record;
    ASSERT_TRUE(parseAuthLine("2026-12-01T10:00:00|WARN|Alice User|LOGIN_FAILED", record));
    EXPECT_EQ("auth", record.source);
    EXPECT_EQ("WARN", record.level);
    EXPECT_EQ("Alice User LOGIN_FAILED", record.message);

    ASSERT_TRUE(parseHttpLine("2026-12-01T10:00:00 GET /api 503 1500", record));
    EXPECT_EQ("http", record.source);
    EXPECT_EQ("ERROR", record.level);
    EXPECT_EQ("GET /api", record.message);
    EXPECT_EQ(503, record.status_code);
    EXPECT_EQ(1500, record.duration_ms);

    EXPECT_FALSE(parseAuthLine("incomplete", record));
    EXPECT_FALSE(parseHttpLine("incomplete", record));
}


TEST(PluginTest, SourcesThresholdsAndFailedLoad)
{
    auto v1 = loadRules("v1");
    auto v2 = loadRules("v2");

    LogRecord record;
    ASSERT_TRUE(parseAuthLine("now|WARN|alice|LOGIN_FAILED", record));
    EXPECT_TRUE(v1.auth->matches(record));
    EXPECT_FALSE(v1.http->matches(record));

    ASSERT_TRUE(parseHttpLine("now GET /index 200 500", record));
    EXPECT_FALSE(v1.auth->matches(record));
    EXPECT_FALSE(v2.matches(record));

    record.duration_ms = 501;
    EXPECT_FALSE(v1.matches(record));
    EXPECT_TRUE(v2.matches(record));

    record.duration_ms = 1000;
    EXPECT_FALSE(v1.matches(record));

    record.duration_ms = 1001;
    EXPECT_TRUE(v1.matches(record));

    EXPECT_FALSE(v1.http->load("plugins/missing.so"));
    EXPECT_TRUE(v1.matches(record));
}


TEST(SerializerTest, MixedObjectsAndQuotedStrings)
{
    auto task = makeTask("http", "v1");

    auto node = std::make_unique<NodeState>();
    node->node_id = "A";
    node->task_id = "task with spaces and \"quotes\"";

    std::vector<std::unique_ptr<IsSerializable>> objects;
    objects.push_back(std::make_unique<TaskState>(task));
    objects.push_back(std::move(node));
    objects.push_back(std::make_unique<Report>(task));

    Serializer serializer;
    std::stringstream data;
    ASSERT_TRUE(serializer.serialize(data, objects));

    std::vector<std::unique_ptr<IsSerializable>> restored;
    ASSERT_TRUE(serializer.deserialize(data, restored));
    ASSERT_EQ(objects.size(), restored.size());

    for (size_t i = 0; i < objects.size(); ++i)
    {
        EXPECT_EQ(objects[i]->type(), restored[i]->type());
        EXPECT_EQ(encodeObject(*objects[i]), encodeObject(*restored[i]));
    }

    std::istringstream invalid("FINAL_STATE 99\n");
    EXPECT_FALSE(serializer.deserialize(invalid, restored));
    EXPECT_EQ(3U, restored.size());

    TaskState broken;
    EXPECT_FALSE(decodeObject(encodeObject(task) + " extra", broken));

    task.processed_count = 1;
    EXPECT_FALSE(decodeObject(encodeObject(task), broken));
}


TEST(AnalysisTest, FixedCountsAndRuleUpdate)
{
    ASSERT_TRUE(prepareLogs("data", "test-runtime/logs"));

    std::atomic<bool> pause{false};
    auto auth = makeTask("auth", "v1");
    auto http = makeTask("http", "v1");
    auto v1 = loadRules("v1");
    auto v2 = loadRules("v2");

    ASSERT_TRUE(analyze(auth, "test-runtime/logs/auth.log", v1, pause, {}, 0));
    EXPECT_EQ(1000, auth.processed_count);
    EXPECT_EQ(600, auth.info_count);
    EXPECT_EQ(300, auth.warn_count);
    EXPECT_EQ(100, auth.error_count);
    EXPECT_EQ(400, auth.anomaly_count);

    ASSERT_TRUE(analyze(http, "test-runtime/logs/http.log", v1, pause, {}, 0));
    EXPECT_EQ(700, http.info_count);
    EXPECT_EQ(100, http.warn_count);
    EXPECT_EQ(200, http.error_count);
    EXPECT_EQ(300, http.anomaly_count);

    http = makeTask("http", "v2");
    ASSERT_TRUE(analyze(http, "test-runtime/logs/http.log", v2, pause, {}, 0));
    EXPECT_EQ(600, http.anomaly_count);

    // 503 且 1500ms 的记录同时满足两个条件，但每条只计一次异常。
    EXPECT_EQ(1000, http.processed_count);

    std::filesystem::remove_all("test-runtime");
}


TEST(AnalysisTest, CheckpointResumeMatchesFullExecution)
{
    ASSERT_TRUE(prepareLogs("data", "test-runtime/logs"));

    auto rules = loadRules("v2");
    auto full = makeTask("http", "v2");
    auto partial = full;
    partial.begin_record = 7;
    partial.next_record = 7;
    full = partial;

    std::atomic<bool> pause{false};
    ASSERT_TRUE(analyze(full, "test-runtime/logs/http.log", rules, pause, {}, 0));

    ASSERT_TRUE(analyze(
        partial, "test-runtime/logs/http.log", rules, pause,
        [&pause](const TaskState &)
        { pause = true; },
        0));
    ASSERT_EQ("paused", partial.status);
    ASSERT_EQ(107, partial.next_record);

    TaskState restored;
    ASSERT_TRUE(decodeObject(encodeObject(partial), restored));

    pause = false;
    ASSERT_TRUE(analyze(restored, "test-runtime/logs/http.log", rules, pause, {}, 0));
    EXPECT_EQ(encodeObject(full), encodeObject(restored));

    std::filesystem::remove_all("test-runtime");
}


TEST(SocketTest, FragmentedFramesAndBinaryPayload)
{
    int sockets[2];
    ASSERT_EQ(0, socketpair(AF_UNIX, SOCK_STREAM, 0, sockets));

    std::string payload("v1 auth\n\0binary\xff", 17);
    std::uint32_t header[] = {htonl(static_cast<std::uint32_t>(MessageType::Plugin)), htonl(payload.size())};

    std::thread sender([&]()
                       {
        const char *bytes = reinterpret_cast<const char *>(header);
        for (size_t i = 0; i < sizeof(header); ++i) EXPECT_TRUE(sendAll(sockets[0], bytes + i, 1));
        for (char ch : payload) EXPECT_TRUE(sendAll(sockets[0], &ch, 1));
        EXPECT_TRUE(sendMessage(sockets[0], MessageType::Quit, ""));
        close(sockets[0]); });

    MessageType type;
    std::string restored;

    EXPECT_TRUE(recvMessage(sockets[1], type, restored));
    EXPECT_EQ(MessageType::Plugin, type);
    EXPECT_EQ(payload, restored);

    EXPECT_TRUE(recvMessage(sockets[1], type, restored));
    EXPECT_EQ(MessageType::Quit, type);
    EXPECT_TRUE(restored.empty());

    EXPECT_FALSE(recvMessage(sockets[1], type, restored));

    sender.join();
    close(sockets[1]);
}


int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
