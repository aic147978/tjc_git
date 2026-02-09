#ifndef FEED_PLAN_H
#define FEED_PLAN_H

/*
 * Feed plan module: splits target weight into multiple doses
 * based on hopper capacity.
 */

#include <stdint.h>
#include <stdbool.h>
#include "config.h"

typedef struct
{
    uint32_t target_g;
    uint8_t dose_count;
    uint32_t doses_g[FEED_PLAN_MAX_DOSES];
} FeedPlan;

bool FeedPlan_Build(uint32_t target_g, FeedPlan *plan);

/* Simple self-test for acceptance criteria. */
void FeedPlan_SelfTest(void);

#endif /* FEED_PLAN_H */
