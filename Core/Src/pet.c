#include "pet.h"
#include "oled.h"

static int32_t position_q8, velocity_q8, filtered_x;
static int16_t target_x;
static int8_t facing;
static uint32_t last_frame, last_hand, last_motion, last_action, last_target;
static uint32_t gesture_start, last_raw, wag_start;
static uint8_t tracked, action_seen, wagging;
static uint8_t collecting, armed, raw_seen, action_event;

static int32_t limit(int32_t value, int32_t low, int32_t high)
{
    return value < low ? low : (value > high ? high : value);
}

static uint8_t action_busy(uint32_t now)
{
    return action_seen && (uint32_t)(now - last_action) < 1200U;
}

static uint8_t action_cooldown(uint32_t now)
{
    return action_seen && (uint32_t)(now - last_action) < PET_ACTION_COOLDOWN_MS;
}

static void stop_at_current_position(void)
{
    target_x = (int16_t)(position_q8 / 256);
    position_q8 = (int32_t)target_x * 256;
    velocity_q8 = 0;
}

static void gesture_update(uint32_t now)
{
    if (!collecting)
    {
        if (!armed && !action_busy(now) && !action_cooldown(now)
            && (!raw_seen || (uint32_t)(now - last_raw) >= PET_GESTURE_QUIET_MS))
            armed = 1;
        return;
    }
    uint32_t elapsed = (uint32_t)(now - gesture_start);
    uint32_t maximum = PET_GESTURE_MAX_WINDOW_MS > PET_GESTURE_WINDOW_MS
                       ? PET_GESTURE_MAX_WINDOW_MS : PET_GESTURE_WINDOW_MS;
    if (!((elapsed >= PET_GESTURE_WINDOW_MS
           && (uint32_t)(now - last_raw) >= PET_GESTURE_QUIET_MS)
          || elapsed >= maximum)) return;

    /* A collection can only be started by an actual WAVE flag. */
    collecting = 0;
    armed = 0;
    stop_at_current_position();
    wagging = 1;
    wag_start = last_action = now;
    action_seen = 1;
    action_event = PET_ACTION_WAVE;
}

uint8_t Pet_TakeAction(void)
{
    uint8_t result = action_event;
    action_event = PET_ACTION_NONE;
    return result;
}

void Pet_Init(void)
{
    position_q8 = velocity_q8 = 0;
    filtered_x = 2048;
    target_x = 0;
    last_frame = HAL_GetTick() - 40U;
    last_hand = last_motion = last_action = last_target = 0;
    gesture_start = last_raw = wag_start = 0;
    tracked = action_seen = wagging = collecting = raw_seen = action_event = 0;
    armed = 1;
    facing = 1;
}

void Pet_OnHand(uint16_t x, uint16_t y, uint8_t present)
{
    (void)y; /* Keep the existing caller API; vertical position is intentionally ignored. */
    if (!present) return;
    uint32_t now = HAL_GetTick();
    uint8_t first = !tracked || (uint32_t)(now - last_hand) > 250U;
    if (first) filtered_x = x;
    else filtered_x += ((int32_t)x - filtered_x) / PET_POSITION_FILTER;
    tracked = 1;
    last_hand = now;
    if (action_busy(now) || collecting)
    {
        stop_at_current_position();
        return;
    }
    if (!first && (uint32_t)(now - last_target) < PET_TARGET_UPDATE_MS) return;
    last_target = now;
    int32_t nx = limit(filtered_x, PET_HAND_X_MIN, PET_HAND_X_MAX) - PET_HAND_X_MIN;
    int32_t tx = nx * (2 * PET_X_LIMIT) / (PET_HAND_X_MAX - PET_HAND_X_MIN) - PET_X_LIMIT;
    if (PET_MIRROR_X) tx = -tx;
    if (tx - target_x >= PET_TARGET_DEADBAND_PX || target_x - tx >= PET_TARGET_DEADBAND_PX)
        target_x = (int16_t)tx;
}

void Pet_OnGesture(uint8_t flags, uint8_t wave)
{
    if (!flags && !(wave & 1U)) return;
    uint32_t now = HAL_GetTick();
    last_raw = now;
    raw_seen = 1;
    if (action_busy(now) || action_cooldown(now))
    {
        armed = 0;
        return;
    }
    /* UP/DOWN/rotations never start a window or interrupt horizontal tracking. */
    if (!collecting && armed && (wave & 1U))
    {
        collecting = 1;
        gesture_start = now;
    }
}

HAL_StatusTypeDef Pet_Update(void)
{
    uint32_t now = HAL_GetTick();
    gesture_update(now);
    uint32_t dt = (uint32_t)(now - last_frame);
    if (dt < 40U) return HAL_OK;
    last_frame = now;
    if (dt > 120U) dt = 120U;
    if (tracked && (uint32_t)(now - last_hand) > 250U)
    {
        tracked = 0;
        stop_at_current_position();
    }
    int32_t error = (int32_t)target_x * 256 - position_q8;
    int32_t desired = limit(error * 7, -110 * 256, 110 * 256);
    int32_t acceleration = (int32_t)(550U * 256U * dt / 1000U);
    velocity_q8 += limit(desired - velocity_q8, -acceleration, acceleration);
    int32_t step = velocity_q8 * (int32_t)dt / 1000;
    if ((error >= 0 && step >= error) || (error <= 0 && step <= error))
    {
        position_q8 = (int32_t)target_x * 256;
        velocity_q8 = 0;
    }
    else position_q8 += step;
    position_q8 = limit(position_q8, -PET_X_LIMIT * 256, PET_X_LIMIT * 256);
    int32_t remaining = (int32_t)target_x * 256 - position_q8;
    if (remaining > -128 && remaining < 128
        && velocity_q8 > -8 * 256 && velocity_q8 < 8 * 256)
    {
        position_q8 = (int32_t)target_x * 256;
        velocity_q8 = 0;
    }

    uint8_t moving = velocity_q8 > 8 * 256 || velocity_q8 < -8 * 256;
    if (moving)
    {
        last_motion = now;
        facing = velocity_q8 > 0 ? 1 : -1;
    }
    uint8_t sprite = 0, pose = 0;
    int16_t y = 0;
    if (moving)
    {
        uint8_t phase = (uint8_t)((now / PET_STRIDE_MS) & 3U);
        static const int8_t hops[4] = {0, -4, -7, -3};
        sprite = (uint8_t)((facing > 0 ? 4U : 8U) + phase);
        y = hops[phase];
    }
    else if (last_motion && (uint32_t)(now - last_motion) < 240U)
        sprite = facing > 0 ? 4U : 8U;
    else
    {
        sprite = (now % 2800U < 100U) ? 1U : 0U;
        pose = ((now / 900U) & 1U) ? 1U : 0U;
    }
    /* The only way to enter wagging is a confirmed WAVE above. */
    if (wagging)
    {
        uint32_t elapsed = (uint32_t)(now - wag_start);
        if (elapsed >= 1200U) wagging = 0;
        else if (!moving) sprite = (uint8_t)(2U + ((elapsed / 85U) & 1U));
    }
    return OLED_DrawPet((int16_t)(position_q8 / 256), y, sprite, pose);
}
