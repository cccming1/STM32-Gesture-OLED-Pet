#include "app.h"
#include "hand.h"
#include "oled.h"
#include "pet.h"
#include <stdio.h>
#include <string.h>
extern UART_HandleTypeDef huart1;
static uint32_t last_poll, last_hand_log, last_error;
static uint8_t hand_ready;
static void log_line(const char *s)
{ (void)HAL_UART_Transmit(&huart1, (uint8_t *)s, (uint16_t)strlen(s), 100); }
void App_Init(void)
{
    char message[96];
    HAL_StatusTypeDef display = OLED_Init();
    snprintf(message, sizeof(message), "OLED I2C2 0x3C: status=%d\r\n", (int)display);
    log_line(message);
    uint8_t id[2];
    HAL_StatusTypeDef hand = Hand_Init(id);
    hand_ready = hand == HAL_OK;
    snprintf(message, sizeof(message), "GESTURE I2C1 0x73: status=%d ID=%02X %02X\r\n",
             (int)hand, id[0], id[1]);
    log_line(message);
    if (!hand_ready) log_line("Gesture unavailable; check wiring and reset to retry\r\n");
    Pet_Init();
    last_poll = last_hand_log = last_error = HAL_GetTick();
    log_line("Pet ready: horizontal follow and WAVE tail animation\r\n");
}
void App_Update(void)
{
    HAL_StatusTypeDef display = Pet_Update();
    if (Pet_TakeAction() == PET_ACTION_WAVE) log_line("ACTION: WAVE\r\n");
    uint32_t now = HAL_GetTick();
    if (display != HAL_OK && (uint32_t)(now - last_error) >= 1000U) {
        log_line("OLED update failed\r\n");
        last_error = now;
    }
    if (!hand_ready || (uint32_t)(now - last_poll) < 30U) return;
    last_poll = now;
    HandSample sample;
    HAL_StatusTypeDef status = Hand_Read(&sample);
    Pet_OnHand(sample.x, sample.y, status == HAL_OK && sample.present);
    if ((uint32_t)(now - last_hand_log) >= 250U) {
        char message[112];
        snprintf(message, sizeof(message), "HAND ok=%d present=%u x=%u y=%u size=%u light=%u absent=%u\r\n",
                 (int)(status == HAL_OK), sample.present, sample.x, sample.y,
                 sample.size, sample.brightness, sample.no_object);
        log_line(message);
        last_hand_log = now;
    }
    uint8_t flags[2];
    status = Hand_ReadGesture(flags);
    if (status == HAL_OK && (flags[0] || flags[1])) {
        Pet_OnGesture(flags[0], flags[1]);
        char message[64];
        snprintf(message, sizeof(message), "RAW gesture: flags=%02X wave=%02X\r\n", flags[0], flags[1]);
        log_line(message);
    } else if (status != HAL_OK && (uint32_t)(now - last_error) >= 1000U) {
        log_line("Gesture register read failed\r\n");
        last_error = now;
    }
}
