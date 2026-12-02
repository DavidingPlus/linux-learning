#ifndef _FINAL_PLUGINS_RULE_SET_H_
#define _FINAL_PLUGINS_RULE_SET_H_

#include "rule.h"

#include <memory>
#include <string>


struct RuleSet
{
    std::string version;
    std::unique_ptr<Rule> auth;
    std::unique_ptr<Rule> http;

    bool ready() const;

    bool matches(const LogRecord &record) const;
};


#endif
