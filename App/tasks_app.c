#include "tasks_app.h"
#include "config.h"
#include "feed_fsm.h"
#include "job_store.h"
#include "io_if.h"
#include "ui_if.h"
#include "safety_if.h"

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "event_groups.h"

#define APP_EVT_ESTOP   (1U << 0)

static QueueHandle_t s_cmd_queue;
static QueueHandle_t s_io_queue;
static QueueHandle_t s_status_queue;
static StaticQueue_t s_cmd_queue_buf;
static StaticQueue_t s_io_queue_buf;
static StaticQueue_t s_status_queue_buf;
static uint8_t s_cmd_queue_storage[CMD_QUEUE_LEN * sizeof(FeedCommand)];
static uint8_t s_io_queue_storage[IO_QUEUE_LEN * sizeof(IOCommand)];
static uint8_t s_status_queue_storage[STATUS_QUEUE_LEN * sizeof(FeedStatus)];

static EventGroupHandle_t s_app_events;
static StaticEventGroup_t s_app_events_buf;

static StaticTask_t s_feed_ctrl_tcb;
static StaticTask_t s_io_tcb;
static StaticTask_t s_ui_tcb;
static StaticTask_t s_safety_tcb;
static StackType_t s_feed_ctrl_stack[FEED_CTRL_STACK_WORDS];
static StackType_t s_io_stack[IO_TASK_STACK_WORDS];
static StackType_t s_ui_stack[UI_TASK_STACK_WORDS];
static StackType_t s_safety_stack[SAFETY_TASK_STACK_WORDS];

static TaskHandle_t s_feed_ctrl_handle;
static TaskHandle_t s_io_handle;
static TaskHandle_t s_ui_handle;
static TaskHandle_t s_safety_handle;

static void TaskFeedCtrl(void *arg);
static void TaskIO(void *arg);
static void TaskUI(void *arg);
static void TaskSafety(void *arg);

void AppTasks_Init(void)
{
    IO_Init();
    JobStore_Init();

    s_cmd_queue = xQueueCreateStatic(CMD_QUEUE_LEN,
                                     sizeof(FeedCommand),
                                     s_cmd_queue_storage,
                                     &s_cmd_queue_buf);
    s_io_queue = xQueueCreateStatic(IO_QUEUE_LEN,
                                    sizeof(IOCommand),
                                    s_io_queue_storage,
                                    &s_io_queue_buf);
    s_status_queue = xQueueCreateStatic(STATUS_QUEUE_LEN,
                                        sizeof(FeedStatus),
                                        s_status_queue_storage,
                                        &s_status_queue_buf);
    s_app_events = xEventGroupCreateStatic(&s_app_events_buf);

    s_feed_ctrl_handle = xTaskCreateStatic(TaskFeedCtrl,
                                           "FeedCtrl",
                                           FEED_CTRL_STACK_WORDS,
                                           NULL,
                                           tskIDLE_PRIORITY + 3U,
                                           s_feed_ctrl_stack,
                                           &s_feed_ctrl_tcb);
    s_io_handle = xTaskCreateStatic(TaskIO,
                                    "IO",
                                    IO_TASK_STACK_WORDS,
                                    NULL,
                                    tskIDLE_PRIORITY + 2U,
                                    s_io_stack,
                                    &s_io_tcb);
    s_ui_handle = xTaskCreateStatic(TaskUI,
                                    "UI",
                                    UI_TASK_STACK_WORDS,
                                    NULL,
                                    tskIDLE_PRIORITY + 1U,
                                    s_ui_stack,
                                    &s_ui_tcb);
    s_safety_handle = xTaskCreateStatic(TaskSafety,
                                        "Safety",
                                        SAFETY_TASK_STACK_WORDS,
                                        NULL,
                                        tskIDLE_PRIORITY + 4U,
                                        s_safety_stack,
                                        &s_safety_tcb);
    (void)s_feed_ctrl_handle;
    (void)s_io_handle;
    (void)s_ui_handle;
    (void)s_safety_handle;
}

AppTaskHighWater AppTasks_GetHighWaterMark(void)
{
    AppTaskHighWater hwm = { 0U, 0U, 0U, 0U };

    if (s_feed_ctrl_handle != NULL)
    {
        hwm.feed_ctrl_hwm = (uint32_t)uxTaskGetStackHighWaterMark(s_feed_ctrl_handle);
    }
    if (s_io_handle != NULL)
    {
        hwm.io_hwm = (uint32_t)uxTaskGetStackHighWaterMark(s_io_handle);
    }
    if (s_ui_handle != NULL)
    {
        hwm.ui_hwm = (uint32_t)uxTaskGetStackHighWaterMark(s_ui_handle);
    }
    if (s_safety_handle != NULL)
    {
        hwm.safety_hwm = (uint32_t)uxTaskGetStackHighWaterMark(s_safety_handle);
    }

    return hwm;
}

static void TaskFeedCtrl(void *arg)
{
    FeedFsmContext fsm;
    FeedCommand cmd;
    bool last_map[VALVE_COUNT] = { false };
    uint32_t now_ms = 0U;

    (void)arg;
    FeedFsm_Init(&fsm);

    for (;;)
    {
        while (xQueueReceive(s_cmd_queue, &cmd, 0U) == pdPASS)
        {
            JobConfig job;
            switch (cmd.type)
            {
                case CMD_START:
                    job = JobStore_Get(cmd.valve_id);
                    if (cmd.value_g > 0U)
                    {
                        (void)FeedFsm_StartBatch(&fsm, cmd.valve_id, cmd.value_g);
                    }
                    else
                    {
                        (void)FeedFsm_StartBatch(&fsm, cmd.valve_id, job.target_g);
                    }
                    break;
                case CMD_STOP:
                    FeedFsm_Stop(&fsm);
                    break;
                case CMD_SET_TARGET:
                    JobStore_SetTarget(cmd.valve_id, cmd.value_g);
                    JobStore_SetEnabled(cmd.valve_id, true);
                    break;
                case CMD_SET_START_TIME:
                    JobStore_SetStartTime(cmd.valve_id, cmd.start_time_ms);
                    JobStore_SetEnabled(cmd.valve_id, true);
                    break;
                case CMD_EMERGENCY_STOP:
                    FeedFsm_EmergencyStop(&fsm);
                    break;
                case CMD_NONE:
                default:
                    break;
            }
        }

        if ((fsm.state == FEED_STATE_IDLE) || (fsm.state == FEED_STATE_DONE))
        {
            uint8_t next_valve;
            if (JobStore_FindReady(now_ms, &next_valve))
            {
                JobConfig job = JobStore_Get(next_valve);
                if (job.target_g > 0U)
                {
                    (void)FeedFsm_StartBatch(&fsm, next_valve, job.target_g);
                    JobStore_SetEnabled(next_valve, false);
                }
            }
        }

        FeedFsm_Tick(&fsm, FEED_CTRL_PERIOD_MS);

        /* Publish status. */
        FeedStatus status = FeedFsm_GetStatus(&fsm);
        (void)xQueueSend(s_status_queue, &status, 0U);

        /* Build desired IO map: only active valve ON. */
        bool desired_map[VALVE_COUNT] = { false };
        if (fsm.valve_on && (fsm.active_valve < VALVE_COUNT))
        {
            desired_map[fsm.active_valve] = true;
        }

        for (uint8_t i = 0U; i < VALVE_COUNT; ++i)
        {
            if (desired_map[i] != last_map[i])
            {
                IOCommand io_cmd = { i, desired_map[i] };
                (void)xQueueSend(s_io_queue, &io_cmd, 0U);
                last_map[i] = desired_map[i];
            }
        }

        now_ms += FEED_CTRL_PERIOD_MS;
        vTaskDelay(pdMS_TO_TICKS(FEED_CTRL_PERIOD_MS));
    }
}

static void TaskIO(void *arg)
{
    IOCommand cmd;

    (void)arg;

    for (;;)
    {
        while (xQueueReceive(s_io_queue, &cmd, 0U) == pdPASS)
        {
            IO_SetValve(cmd.valve_id, cmd.on);
        }
        vTaskDelay(pdMS_TO_TICKS(IO_TASK_PERIOD_MS));
    }
}

static void TaskUI(void *arg)
{
    FeedCommand cmd;
    FeedStatus status;

    (void)arg;

    for (;;)
    {
        if (UI_ReadCommand(&cmd))
        {
            (void)xQueueSend(s_cmd_queue, &cmd, 0U);
        }

        while (xQueueReceive(s_status_queue, &status, 0U) == pdPASS)
        {
            UI_SendStatus(&status);
        }

        vTaskDelay(pdMS_TO_TICKS(UI_TASK_PERIOD_MS));
    }
}

static void TaskSafety(void *arg)
{
    bool latched = false;

    (void)arg;

    for (;;)
    {
        bool estop = Safety_GetEStop();
        bool interlock = Safety_GetInterlock();

        if ((estop || !interlock) && !latched)
        {
            FeedCommand cmd = { CMD_EMERGENCY_STOP, 0U, 0U, 0U };
            (void)xQueueSend(s_cmd_queue, &cmd, 0U);
            (void)xEventGroupSetBits(s_app_events, APP_EVT_ESTOP);
            latched = true;
        }

        if (!estop && interlock)
        {
            latched = false;
        }

        vTaskDelay(pdMS_TO_TICKS(SAFETY_TASK_PERIOD_MS));
    }
}
