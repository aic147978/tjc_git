#ifndef JOB_STORE_H
#define JOB_STORE_H

/*
 * Job store module: holds per-valve configuration.
 */

#include <stdint.h>
#include <stdbool.h>
#include "config.h"

typedef struct
{
    bool enabled;
    uint32_t target_g;
    uint32_t start_time_ms;
} JobConfig;

void JobStore_Init(void);
void JobStore_SetTarget(uint8_t valve_id, uint32_t target_g);
void JobStore_SetStartTime(uint8_t valve_id, uint32_t start_time_ms);
void JobStore_SetEnabled(uint8_t valve_id, bool enabled);
JobConfig JobStore_Get(uint8_t valve_id);

/* Find a ready valve: enabled and start_time <= now. */
bool JobStore_FindReady(uint32_t now_ms, uint8_t *valve_id_out);

#endif /* JOB_STORE_H */
