#ifndef TASKS_APP_H
#define TASKS_APP_H

/*
 * Application task creation and system-level objects.
 */

#include <stdint.h>
#include "app_types.h"

void AppTasks_Init(void);

typedef struct
{
    uint32_t feed_ctrl_hwm;
    uint32_t io_hwm;
    uint32_t ui_hwm;
    uint32_t safety_hwm;
} AppTaskHighWater;

AppTaskHighWater AppTasks_GetHighWaterMark(void);

#endif /* TASKS_APP_H */
