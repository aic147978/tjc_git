#include "io_if.h"
#include "config.h"

static bool s_valve_states[VALVE_COUNT];

void IO_Init(void)
{
    for (uint8_t i = 0U; i < VALVE_COUNT; ++i)
    {
        s_valve_states[i] = false;
    }
}

void IO_SetValve(uint8_t valve_id, bool on)
{
    if (valve_id < VALVE_COUNT)
    {
        s_valve_states[valve_id] = on;
    }
}

bool IO_GetValve(uint8_t valve_id)
{
    if (valve_id < VALVE_COUNT)
    {
        return s_valve_states[valve_id];
    }
    return false;
}

void IO_GetAll(bool *states, uint8_t max_count)
{
    if (states == NULL)
    {
        return;
    }

    uint8_t count = (max_count < VALVE_COUNT) ? max_count : VALVE_COUNT;
    for (uint8_t i = 0U; i < count; ++i)
    {
        states[i] = s_valve_states[i];
    }
}
