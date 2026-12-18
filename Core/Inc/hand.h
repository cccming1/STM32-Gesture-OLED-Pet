#ifndef HAND_H
#define HAND_H
#include "stm32f1xx_hal.h"
typedef struct {
    uint16_t x, y, size;
    uint8_t brightness, no_object, present;
} HandSample;
HAL_StatusTypeDef Hand_Init(uint8_t id[2]);
HAL_StatusTypeDef Hand_ReadGesture(uint8_t flags[2]);
HAL_StatusTypeDef Hand_Read(HandSample *sample);
#endif
