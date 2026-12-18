#include "oled.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
I2C_HandleTypeDef hi2c2;
static uint8_t display[8][128];
static unsigned page,column,calls,fail_at;
uint32_t HAL_GetTick(void) { return 0; }
void HAL_Delay(uint32_t n) { (void)n; }
HAL_StatusTypeDef HAL_I2C_Master_Transmit(I2C_HandleTypeDef *bus,uint16_t addr,uint8_t *p,uint16_t n,uint32_t timeout)
{
    (void)timeout;assert(bus==&hi2c2 && addr==(0x3C<<1) && n>0);
    calls++;if(fail_at && calls==fail_at)return HAL_ERROR;
    if(p[0]==0x00 && n==4 && (p[1]&0xF8)==0xB0){page=p[1]&7;column=(p[2]&15)|((p[3]&15)<<4);}
    else if(p[0]==0x40){assert(n<=129 && column+n-1<=128);memcpy(&display[page][column],p+1,n-1);column+=n-1;}
    return HAL_OK;
}
int main(int argc,char **argv)
{
    assert(OLED_Init()==HAL_OK);
    unsigned before=calls;assert(OLED_DrawPet(0,0,0,0)==HAL_OK);assert(calls-before==16);
    uint8_t idle[8][128];memcpy(idle,display,sizeof(idle));
    before=calls;assert(OLED_DrawPet(0,0,0,0)==HAL_OK && calls==before);
    assert(OLED_DrawPet(10,-7,5,0)==HAL_OK);assert(memcmp(idle,display,sizeof(idle)));
    fail_at=calls+2;assert(OLED_DrawPet(-20,0,2,0)==HAL_ERROR);
    fail_at=0;before=calls;assert(OLED_DrawPet(-20,0,2,0)==HAL_OK && calls-before==16);
    for(unsigned i=0;i<300;i++)assert(OLED_DrawPet((int16_t)(i*311U),(int16_t)(i*119U),(uint8_t)i,(uint8_t)(i%3))==HAL_OK);
    assert(OLED_DrawPet(0,0,0,0)==HAL_OK);
    FILE *f=fopen(argc>1?argv[1]:"pet-preview.ppm","wb");assert(f);fprintf(f,"P6\n128 64\n255\n");
    for(unsigned y=0;y<64;y++)for(unsigned x=0;x<128;x++){
        uint8_t on=display[y/8][x]&(1U<<(y%8));unsigned char rgb[3]={on?225:0,on?245:0,on?255:0};
        fwrite(rgb,1,3,f);
    }
    fclose(f);
    puts("PASS: actual OLED page writes, cached-frame skip, clipping, sprite bounds, full refresh after I2C failure");
}
