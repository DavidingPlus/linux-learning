#ifndef _FINAL_CORE_CONNECTION_H_
#define _FINAL_CORE_CONNECTION_H_

#include "models/node_state.h"

#include <mutex>
#include <string>
#include <thread>


struct Connection
{
    int fd = -1;
    NodeState state;
    std::mutex send_mutex;
    std::thread receiver;
    std::string pending_version;
    int plugin_results = 0;
    bool update_failed = false;
};


#endif
