#include "rule.h"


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
