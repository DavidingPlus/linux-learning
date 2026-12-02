#ifndef _PLUGIN_H_
#define _PLUGIN_H_

#include <string>
#include <vector>


std::vector<std::string> pluginNames();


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


#endif
