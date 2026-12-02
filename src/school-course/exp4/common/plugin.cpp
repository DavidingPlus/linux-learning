#include "plugin.h"

#include <iostream>
#include <algorithm>

#include <dirent.h>
#include <dlfcn.h>


std::vector<std::string> pluginNames()
{
    std::vector<std::string> names;
    DIR *dir = opendir("./plugin");
    if (!dir)
    {
        std::cerr << "failed to open ./plugin\n";
        return names;
    }

    while (dirent *entry = readdir(dir))
    {
        std::string name = entry->d_name;
        if (name.size() >= 3 && name.compare(name.size() - 3, 3, ".so") == 0)
            names.push_back("./plugin/" + name);
    }
    closedir(dir);
    std::sort(names.begin(), names.end());
    if (names.empty()) std::cerr << "no plugins found in ./plugin\n";
    return names;
}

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
    return address;
}
