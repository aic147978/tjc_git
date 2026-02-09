#ifndef APP_TYPES_H
#define APP_TYPES_H

#include <stdint.h>
#include <stdbool.h>

/* Feed command types coming from UI or safety tasks. */
typedef enum
{
    CMD_NONE = 0,
    CMD_START,
    CMD_STOP,
    CMD_SET_TARGET,
    CMD_SET_START_TIME,
    CMD_EMERGENCY_STOP
} FeedCommandType;

typedef struct
{
    FeedCommandType type;
    uint8_t valve_id;
    uint32_t value_g;
    uint32_t start_time_ms;
} FeedCommand;

/* Feed state machine states. */
typedef enum
{
    FEED_STATE_IDLE = 0,
    FEED_STATE_CALIBRATE,
    FEED_STATE_TARE,
    FEED_STATE_FEEDING,
    FEED_STATE_CALC_REMAIN,
    FEED_STATE_CHECK_TARGET,
    FEED_STATE_STOPPING,
    FEED_STATE_RECORD,
    FEED_STATE_DONE,
    FEED_STATE_SAFE_STOP
} FeedFsmState;

/* Status published to UI. */
typedef struct
{
    FeedFsmState state;
    uint8_t active_valve;
    uint32_t target_g;
    uint32_t remaining_g;
    uint32_t current_dose_g;
} FeedStatus;

/* IO intent. */
typedef struct
{
    uint8_t valve_id;
    bool on;
} IOCommand;

#endif /* APP_TYPES_H */
