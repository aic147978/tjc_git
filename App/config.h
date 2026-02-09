#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/*
 * Application-level configuration constants.
 * Keep all shared constants here for easy tuning.
 */

#include <stdint.h>
#include <stdbool.h>

#define VALVE_COUNT                 (12U)
#define HOPPER_CAPACITY_G           (20000U)
#define FEED_PLAN_MAX_DOSES         (32U)

/* Simulation and timing */
#define FEED_SIM                    (1)
#define FEED_SIM_RATE_G_PER_TICK    (2000U)
#define FEED_CTRL_PERIOD_MS         (50U)
#define IO_TASK_PERIOD_MS           (20U)
#define UI_TASK_PERIOD_MS           (100U)
#define SAFETY_TASK_PERIOD_MS       (50U)

/* Task stack sizes (in words). */
#define FEED_CTRL_STACK_WORDS       (512U)  /* FSM, queues, planning. */
#define IO_TASK_STACK_WORDS         (256U)  /* Lightweight IO refresh. */
#define UI_TASK_STACK_WORDS         (256U)  /* Placeholder UI handling. */
#define SAFETY_TASK_STACK_WORDS     (256U)  /* Simple polling & command send. */

/* Queue lengths */
#define CMD_QUEUE_LEN               (8U)
#define IO_QUEUE_LEN                (16U)
#define STATUS_QUEUE_LEN            (8U)

/* Logging (replace with real logger if needed) */
#ifndef LOG_INFO
#define LOG_INFO(...)               do { } while (0)
#endif

#endif /* APP_CONFIG_H */
