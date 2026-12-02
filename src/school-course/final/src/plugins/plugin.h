#ifndef _FINAL_PLUGINS_PLUGIN_H_
#define _FINAL_PLUGINS_PLUGIN_H_

#include <string>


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
