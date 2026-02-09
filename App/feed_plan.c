#include "feed_plan.h"
#include "config.h"

bool FeedPlan_Build(uint32_t target_g, FeedPlan *plan)
{
    uint32_t remaining = target_g;
    uint8_t count = 0;

    if (plan == NULL)
    {
        return false;
    }

    plan->target_g = target_g;
    plan->dose_count = 0U;

    if (target_g == 0U)
    {
        return true;
    }

    while (remaining > 0U)
    {
        uint32_t dose = (remaining > HOPPER_CAPACITY_G) ? HOPPER_CAPACITY_G : remaining;
        if (count >= FEED_PLAN_MAX_DOSES)
        {
            return false;
        }
        plan->doses_g[count] = dose;
        count++;
        remaining -= dose;
    }

    plan->dose_count = count;
    return true;
}

void FeedPlan_SelfTest(void)
{
    /* Acceptance: Valve=3, target=130000g => [20000]*6 + [10000]. */
    FeedPlan plan;
    (void)FeedPlan_Build(130000U, &plan);
    /* Inspect plan.doses_g and plan.dose_count in debugger. */
}
