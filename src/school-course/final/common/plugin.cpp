#include "plugin.h"

#include <dlfcn.h>

#include <iostream>


Plugin::Plugin(const std::string &path) : m_handler(dlopen(path.c_str(), RTLD_NOW))
{
    if (!m_handler) std::cerr << "failed to load " << path << ": " << dlerror() << '\n';
}


Plugin::~Plugin()
{
    if (m_handler) dlclose(m_handler);
}


Plugin::operator bool() const
{
    return m_handler != nullptr;
}


void *Plugin::symbol(const char *name) const
{
    dlerror();
    void *address = dlsym(m_handler, name);
    const char *error = dlerror();
    if (error) std::cerr << "failed to find " << name << ": " << error << '\n';
    return error ? nullptr : address;
}


bool Rule::load(const std::string &path)
{
    auto library = std::make_unique<Plugin>(path);
    if (!*library) return false;
    auto version = reinterpret_cast<int (*)()>(library->symbol("api_version"));
    auto inspectFn = reinterpret_cast<int (*)(const LogRecord *)>(library->symbol("inspect"));
    if (!version || !inspectFn || 1 != version()) return false;
    m_inspect = inspectFn;
    m_library = std::move(library);
    return true;
}


bool Rule::matches(const LogRecord &record) const
{
    return m_inspect && 0 != m_inspect(&record);
}


bool RuleSet::matches(const LogRecord &record) const
{
    return auth->matches(record) || http->matches(record);
}
