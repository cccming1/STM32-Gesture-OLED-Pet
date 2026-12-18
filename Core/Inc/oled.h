#ifndef OLED_H
#define OLED_H
#include "stm32f1xx_hal.h"
#define OLED_ADDRESS_7BIT 0x3CU
/* SSD1306-compatible 128x64 OLED on hardware I2C2. */
HAL_StatusTypeDef OLED_Init(void);
HAL_StatusTypeDef OLED_ShowEyes(uint8_t closed);
/* Sprite: idle=0, blink=1, wag=2..3, right run=4..7, left run=8..11. */
HAL_StatusTypeDef OLED_DrawPet(int16_t x, int16_t y, uint8_t sprite, uint8_t pose);
#endif
