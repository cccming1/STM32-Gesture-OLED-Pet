#include "hand.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
I2C_HandleTypeDef hi2c1;
static uint32_t ticks;
static uint8_t sample_data[13],gesture[2];
static unsigned writes,ready_calls;
static int fail,absent;
uint32_t HAL_GetTick(void){return ticks;}
void HAL_Delay(uint32_t n){ticks+=n;}
HAL_StatusTypeDef HAL_I2C_IsDeviceReady(I2C_HandleTypeDef *bus,uint16_t addr,uint32_t retries,uint32_t timeout)
{(void)retries;(void)timeout;assert(bus==&hi2c1 && addr==(0x73<<1));ready_calls++;return absent?HAL_ERROR:HAL_OK;}
HAL_StatusTypeDef HAL_I2C_Mem_Write(I2C_HandleTypeDef *bus,uint16_t addr,uint16_t reg,uint16_t mode,uint8_t *p,uint16_t n,uint32_t timeout)
{
    (void)timeout;assert(bus==&hi2c1 && addr==(0x73<<1) && mode==1 && n==1);
    const uint8_t expected[][2]={{0xEF,0},{0xEF,1},{0x72,1},{0xEF,0},{0x41,0xFF},{0x42,1}};
    assert(writes<6 && reg==expected[writes][0] && *p==expected[writes][1]);writes++;return HAL_OK;
}
HAL_StatusTypeDef HAL_I2C_Mem_Read(I2C_HandleTypeDef *bus,uint16_t addr,uint16_t reg,uint16_t mode,uint8_t *p,uint16_t n,uint32_t timeout)
{
    (void)timeout;assert(bus==&hi2c1 && addr==(0x73<<1) && mode==1);
    if(fail)return HAL_ERROR;
    if(reg==0){assert(n==2);p[0]=0x20;p[1]=0x76;}
    else if(reg==0xAC){assert(n==13);memcpy(p,sample_data,13);}
    else {assert(reg==0x43 && n==2);memcpy(p,gesture,2);}
    return HAL_OK;
}
int main(void)
{
    uint8_t id[2];assert(Hand_Init(id)==HAL_OK && id[0]==0x20 && id[1]==0x76 && writes==6);
    sample_data[0]=0x34;sample_data[1]=0xF2;sample_data[2]=0x78;sample_data[3]=0xF6;
    sample_data[4]=5;sample_data[5]=8;sample_data[6]=0;sample_data[12]=8;
    HandSample s;assert(Hand_Read(&s)==HAL_OK && s.x==0x1234 && s.y==0x1678 && s.present);
    sample_data[4]=4;assert(Hand_Read(&s)==HAL_OK && !s.present);
    sample_data[4]=5;sample_data[5]=0;assert(Hand_Read(&s)==HAL_OK && !s.present);
    fail=1;memset(&s,0xFF,sizeof(s));assert(Hand_Read(&s)==HAL_ERROR && !s.present && !s.x);
    fail=0;gesture[0]=0x81;gesture[1]=1;uint8_t flags[2];assert(Hand_ReadGesture(flags)==HAL_OK && flags[0]==0x81 && flags[1]==1);
    absent=1;ticks=0;assert(Hand_Init(id)==HAL_ERROR && ticks>=2000 && ready_calls>1 && id[0]==0);
    puts("PASS: sensor setup, masked coordinates, presence thresholds, failed-read clearing, gesture flags, startup timeout");
}
