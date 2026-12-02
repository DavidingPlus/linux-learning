#ifndef _FINAL_PLUGINS_PLUGIN_API_H_
#define _FINAL_PLUGINS_PLUGIN_API_H_

#include "models/log_record.h"


// shortcut: 插件共享主程序的工具链和结构体布局，跨工具链部署时改用纯 C 接口。
extern "C" int api_version();
extern "C" int inspect(const LogRecord *record);


#endif
