#include "rule_set.h"


bool RuleSet::ready() const
{
    return auth && http;
}


bool RuleSet::matches(const LogRecord &record) const
{
    return auth->matches(record) || http->matches(record);
}
