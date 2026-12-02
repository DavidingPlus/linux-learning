#include "report.h"
#include "serialization/object_type.h"


Report::Report() = default;


Report::Report(const TaskState &task) : TaskState(task) {}


int Report::type() const
{
    return ReportObjectType;
}
