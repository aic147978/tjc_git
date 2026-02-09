#include "feed_fsm.h"
#include "config.h"

static uint32_t FeedFsm_GetCurrentDose(const FeedFsmContext *ctx)
{
    if ((ctx == NULL) || (ctx->current_dose_index >= ctx->plan.dose_count))
    {
        return 0U;
    }
    return ctx->plan.doses_g[ctx->current_dose_index];
}

void FeedFsm_Init(FeedFsmContext *ctx)
{
    if (ctx == NULL)
    {
        return;
    }

    ctx->state = FEED_STATE_IDLE;
    ctx->active_valve = 0U;
    ctx->plan.target_g = 0U;
    ctx->plan.dose_count = 0U;
    ctx->current_dose_index = 0U;
    ctx->remaining_g = 0U;
    ctx->current_dose_progress_g = 0U;
    ctx->valve_on = false;
}

bool FeedFsm_StartBatch(FeedFsmContext *ctx, uint8_t valve_id, uint32_t target_g)
{
    if (ctx == NULL)
    {
        return false;
    }

    if (!FeedPlan_Build(target_g, &ctx->plan))
    {
        return false;
    }

    ctx->active_valve = valve_id;
    ctx->current_dose_index = 0U;
    ctx->remaining_g = target_g;
    ctx->current_dose_progress_g = 0U;
    ctx->state = FEED_STATE_CALIBRATE;
    ctx->valve_on = false;
    LOG_INFO("Feed start: valve=%u target=%lu", valve_id, (unsigned long)target_g);
    return true;
}

void FeedFsm_Stop(FeedFsmContext *ctx)
{
    if (ctx == NULL)
    {
        return;
    }

    ctx->state = FEED_STATE_STOPPING;
    ctx->valve_on = false;
}

void FeedFsm_EmergencyStop(FeedFsmContext *ctx)
{
    if (ctx == NULL)
    {
        return;
    }

    ctx->state = FEED_STATE_SAFE_STOP;
    ctx->valve_on = false;
}

void FeedFsm_Tick(FeedFsmContext *ctx, uint32_t elapsed_ms)
{
    uint32_t current_dose_g;

    (void)elapsed_ms;

    if (ctx == NULL)
    {
        return;
    }

    switch (ctx->state)
    {
        case FEED_STATE_IDLE:
        case FEED_STATE_DONE:
            ctx->valve_on = false;
            break;
        case FEED_STATE_CALIBRATE:
            /* Placeholder for calibration. */
            LOG_INFO("Calibrate");
            ctx->state = FEED_STATE_TARE;
            break;
        case FEED_STATE_TARE:
            /* Placeholder for tare/zero. */
            LOG_INFO("Tare");
            ctx->state = FEED_STATE_FEEDING;
            ctx->current_dose_progress_g = 0U;
            break;
        case FEED_STATE_FEEDING:
            current_dose_g = FeedFsm_GetCurrentDose(ctx);
            ctx->valve_on = (current_dose_g > 0U);
#if FEED_SIM
            if (ctx->valve_on)
            {
                uint32_t step = FEED_SIM_RATE_G_PER_TICK;
                if ((ctx->current_dose_progress_g + step) > current_dose_g)
                {
                    step = current_dose_g - ctx->current_dose_progress_g;
                }
                ctx->current_dose_progress_g += step;
            }
#endif
            if (ctx->current_dose_progress_g >= current_dose_g)
            {
                ctx->valve_on = false;
                ctx->state = FEED_STATE_CALC_REMAIN;
            }
            break;
        case FEED_STATE_CALC_REMAIN:
            current_dose_g = FeedFsm_GetCurrentDose(ctx);
            if (ctx->remaining_g >= current_dose_g)
            {
                ctx->remaining_g -= current_dose_g;
            }
            ctx->current_dose_index++;
            ctx->current_dose_progress_g = 0U;
            ctx->state = FEED_STATE_CHECK_TARGET;
            break;
        case FEED_STATE_CHECK_TARGET:
            if (ctx->remaining_g == 0U)
            {
                ctx->state = FEED_STATE_STOPPING;
            }
            else
            {
                ctx->state = FEED_STATE_FEEDING;
            }
            break;
        case FEED_STATE_STOPPING:
            ctx->valve_on = false;
            ctx->state = FEED_STATE_RECORD;
            break;
        case FEED_STATE_RECORD:
            /* Placeholder for logging/record. */
            LOG_INFO("Record batch");
            ctx->state = FEED_STATE_DONE;
            break;
        case FEED_STATE_SAFE_STOP:
        default:
            ctx->valve_on = false;
            break;
    }
}

FeedStatus FeedFsm_GetStatus(const FeedFsmContext *ctx)
{
    FeedStatus status = { FEED_STATE_IDLE, 0U, 0U, 0U, 0U };

    if (ctx == NULL)
    {
        return status;
    }

    status.state = ctx->state;
    status.active_valve = ctx->active_valve;
    status.target_g = ctx->plan.target_g;
    status.remaining_g = ctx->remaining_g;
    status.current_dose_g = FeedFsm_GetCurrentDose(ctx);
    return status;
}

void FeedFsm_SelfTest(void)
{
    /* Acceptance: IDLE -> RUNNING -> DONE. STOP/EMERGENCY_STOP -> SAFE_STOP. */
    FeedFsmContext ctx;
    FeedFsm_Init(&ctx);
    (void)FeedFsm_StartBatch(&ctx, 3U, 10000U);
    while (ctx.state != FEED_STATE_DONE)
    {
        FeedFsm_Tick(&ctx, FEED_CTRL_PERIOD_MS);
    }
    FeedFsm_EmergencyStop(&ctx);
    /* Inspect ctx.state in debugger: should be FEED_STATE_SAFE_STOP. */
}
