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
