#ifndef FEED_FSM_H
#define FEED_FSM_H

/*
 * Feed FSM: batch execution and state transitions.
 */

#include <stdint.h>
#include <stdbool.h>
#include "app_types.h"
#include "feed_plan.h"

typedef struct
{
    FeedFsmState state;
    uint8_t active_valve;
    FeedPlan plan;
    uint8_t current_dose_index;
    uint32_t remaining_g;
    uint32_t current_dose_progress_g;
    bool valve_on;
} FeedFsmContext;

void FeedFsm_Init(FeedFsmContext *ctx);
bool FeedFsm_StartBatch(FeedFsmContext *ctx, uint8_t valve_id, uint32_t target_g);
void FeedFsm_Stop(FeedFsmContext *ctx);
void FeedFsm_EmergencyStop(FeedFsmContext *ctx);
void FeedFsm_Tick(FeedFsmContext *ctx, uint32_t elapsed_ms);
FeedStatus FeedFsm_GetStatus(const FeedFsmContext *ctx);
void FeedFsm_SelfTest(void);

#endif /* FEED_FSM_H */
