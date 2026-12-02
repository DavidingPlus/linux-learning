#ifndef _FINAL_PLUGINS_RULE_H_
#define _FINAL_PLUGINS_RULE_H_

#include "plugin.h"
#include "models/log_record.h"

#include <memory>
#include <string>


class Rule
{

public:

    bool load(const std::string &path);

    bool matches(const LogRecord &record) const;


private:

    std::unique_ptr<Plugin> m_library;

    int (*m_inspect)(const LogRecord *) = nullptr;
};


#endif
