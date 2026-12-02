#ifndef _FINAL_MODELS_REPORT_H_
#define _FINAL_MODELS_REPORT_H_

#include "task_state.h"


struct Report : public TaskState
{
    Report();

    explicit Report(const TaskState &task);

    int type() const override;
};


#endif
