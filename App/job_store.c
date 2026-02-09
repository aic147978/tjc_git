#include "job_store.h"

static JobConfig s_jobs[VALVE_COUNT];

void JobStore_Init(void)
{
    for (uint8_t i = 0U; i < VALVE_COUNT; ++i)
    {
        s_jobs[i].enabled = false;
        s_jobs[i].target_g = 0U;
        s_jobs[i].start_time_ms = 0U;
    }
}

void JobStore_SetTarget(uint8_t valve_id, uint32_t target_g)
{
    if (valve_id < VALVE_COUNT)
    {
        s_jobs[valve_id].target_g = target_g;
    }
}

void JobStore_SetStartTime(uint8_t valve_id, uint32_t start_time_ms)
{
    if (valve_id < VALVE_COUNT)
    {
        s_jobs[valve_id].start_time_ms = start_time_ms;
    }
}

void JobStore_SetEnabled(uint8_t valve_id, bool enabled)
{
    if (valve_id < VALVE_COUNT)
    {
        s_jobs[valve_id].enabled = enabled;
    }
}

JobConfig JobStore_Get(uint8_t valve_id)
{
    JobConfig empty = { false, 0U, 0U };

    if (valve_id >= VALVE_COUNT)
    {
        return empty;
    }

    return s_jobs[valve_id];
}

bool JobStore_FindReady(uint32_t now_ms, uint8_t *valve_id_out)
{
    if (valve_id_out == NULL)
    {
        return false;
    }

    for (uint8_t i = 0U; i < VALVE_COUNT; ++i)
    {
        if (s_jobs[i].enabled && (s_jobs[i].start_time_ms <= now_ms))
        {
            *valve_id_out = i;
            return true;
        }
    }

    return false;
}
