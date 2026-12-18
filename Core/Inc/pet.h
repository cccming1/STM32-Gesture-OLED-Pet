#ifndef PET_H
#define PET_H
#include "stm32f1xx_hal.h"

/* Initial coordinate mapping; tune from the HAND x/y serial readings. */
#define PET_HAND_X_MIN 512
#define PET_HAND_X_MAX 3584
#define PET_MIRROR_X 0

/* Follow input is damped separately from one-shot action cooldown. */
#define PET_X_LIMIT 32
#define PET_TARGET_UPDATE_MS 200U
#define PET_ACTION_COOLDOWN_MS 1000U
#define PET_POSITION_FILTER 5
#define PET_TARGET_DEADBAND_PX 4
#define PET_STRIDE_MS 100U

/* Only WAVE starts an action window; other flags remain diagnostic. */
#define PET_GESTURE_WINDOW_MS 800U
#define PET_GESTURE_QUIET_MS 1050U
#define PET_GESTURE_MAX_WINDOW_MS 1000U

#define PET_ACTION_NONE 0U
#define PET_ACTION_WAVE 1U

uint8_t Pet_TakeAction(void);
void Pet_Init(void);
/* y is ignored: follow left/right only. */
void Pet_OnHand(uint16_t x, uint16_t y, uint8_t present);
void Pet_OnGesture(uint8_t flags, uint8_t wave);
HAL_StatusTypeDef Pet_Update(void);
#endif
