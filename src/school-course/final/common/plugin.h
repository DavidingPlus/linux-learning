#ifndef _FINAL_PLUGIN_H_
#define _FINAL_PLUGIN_H_

#include "log.h"

#include <memory>
#include <string>


// shortcut: 插件共享主程序的工具链和结构体布局，跨工具链部署时改用纯 C 接口。
extern "C" int api_version();
extern "C" int inspect(const LogRecord *record);


class Plugin
{

public:

    explicit Plugin(const std::string &path);

    ~Plugin();

    Plugin(const Plugin &) = delete;

    Plugin &operator=(const Plugin &) = delete;

    explicit operator bool() const;

    void *symbol(const char *name) const;


private:

    void *m_handler = nullptr;
};


class Rule
{

public:

    bool load(const std::string &path);

    bool matches(const LogRecord &record) const;


private:

    std::unique_ptr<Plugin> m_library;

    int (*m_inspect)(const LogRecord *) = nullptr;
};


struct RuleSet
{
    std::string version;
    std::unique_ptr<Rule> auth;
    std::unique_ptr<Rule> http;

    bool ready() const { return auth && http; }

    bool matches(const LogRecord &record) const;
};


#endif
