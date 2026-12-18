#include "hand.h"
#include <string.h>
extern I2C_HandleTypeDef hi2c1;

HAL_StatusTypeDef Hand_Read(HandSample *sample)
{
    /* Bank0 AC..AF: object center; B0: brightness; B1/B2: size;
     * B8: no-object counter. Keep the already working gesture mode. */
    uint8_t data[13];
    memset(sample, 0, sizeof(*sample));
    HAL_StatusTypeDef ret = HAL_I2C_Mem_Read(
        &hi2c1, 0x73U << 1, 0xAC, I2C_MEMADD_SIZE_8BIT,
        data, sizeof(data), 50);
    if (ret != HAL_OK) return ret;
    sample->x = (uint16_t)(data[0] | ((uint16_t)(data[1] & 0x1FU) << 8));
    sample->y = (uint16_t)(data[2] | ((uint16_t)(data[3] & 0x1FU) << 8));
    sample->brightness = data[4];
    sample->size = (uint16_t)(data[5] | ((uint16_t)(data[6] & 0x0FU) << 8));
    sample->no_object = data[12];
    sample->present = sample->size >= 8U && sample->size <= 900U
                      && sample->brightness >= 5U && sample->no_object <= 8U;
    return HAL_OK;
}

HAL_StatusTypeDef Hand_Init(uint8_t id[2])
{
    id[0] = id[1] = 0;
    uint32_t start = HAL_GetTick();
    HAL_StatusTypeDef status;
    do {
        status = HAL_I2C_IsDeviceReady(&hi2c1, 0x73U << 1, 1, 10);
        if (status == HAL_OK) break;
        HAL_Delay(10);
    } while ((uint32_t)(HAL_GetTick() - start) < 2000U);
    if (status != HAL_OK) return status;
    uint8_t bank = 0;
    status = HAL_I2C_Mem_Write(&hi2c1, 0x73U << 1, 0xEF,
                             I2C_MEMADD_SIZE_8BIT, &bank, 1, 100);
    if (status != HAL_OK) return status;
    HAL_Delay(1);
    status = HAL_I2C_Mem_Read(&hi2c1, 0x73U << 1, 0x00,
                            I2C_MEMADD_SIZE_8BIT, id, 2, 100);
    if (status != HAL_OK) return status;
    /* Preserve the register sequence used by the original working module. */
    static const uint8_t setup[][2] = {
        {0xEF, 0x01}, {0x72, 0x01}, {0xEF, 0x00}, {0x41, 0xFF}, {0x42, 0x01}
    };
    for (unsigned i = 0; i < sizeof(setup)/sizeof(setup[0]); ++i) {
        uint8_t value = setup[i][1];
        status = HAL_I2C_Mem_Write(&hi2c1, 0x73U << 1, setup[i][0],
                                 I2C_MEMADD_SIZE_8BIT, &value, 1, 100);
        if (status != HAL_OK) return status;
        HAL_Delay(2);
    }
    return HAL_OK;
}
HAL_StatusTypeDef Hand_ReadGesture(uint8_t flags[2])
{
    flags[0] = flags[1] = 0;
    return HAL_I2C_Mem_Read(&hi2c1, 0x73U << 1, 0x43,
                           I2C_MEMADD_SIZE_8BIT, flags, 2, 100);
}
