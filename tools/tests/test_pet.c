#include "pet.h"
#include "oled.h"
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
static uint32_t now, frames;
static int16_t drawn_x, drawn_y;
static uint8_t drawn_sprite;
uint32_t HAL_GetTick(void) { return now; }
HAL_StatusTypeDef OLED_DrawPet(int16_t x, int16_t y, uint8_t sprite, uint8_t pose)
{
    assert(x >= -PET_X_LIMIT && x <= PET_X_LIMIT);
    assert(y >= -7 && y <= 0 && sprite < 12 && pose <= 1);
    drawn_x=x; drawn_y=y; drawn_sprite=sprite; frames++;
    return HAL_OK;
}
static void reset(uint32_t time) { now=time;frames=0;Pet_Init(); }
int main(void)
{
    reset(0);Pet_Update();assert(frames==1);
    now=39;Pet_Update();assert(frames==1);now=40;Pet_Update();assert(frames==2);
    Pet_OnGesture(0xFF,0);now=2000;Pet_Update();assert(Pet_TakeAction()==PET_ACTION_NONE);
    assert(drawn_x==0 && drawn_y==0 && drawn_sprite<2);
    /* Horizontal following reaches both limits; vertical input has no independent action. */
    reset(0);
    for(unsigned i=0;i<100;i++){now+=40;Pet_OnHand(3584,8191,1);Pet_Update();}
    assert(drawn_x>=30);
    for(unsigned i=0;i<150;i++){now+=40;Pet_OnHand(512,0,1);Pet_Update();}
    assert(drawn_x<=-30 && Pet_TakeAction()==PET_ACTION_NONE);
    /* Withdraw the hand. Motion stops after the 250 ms loss timeout. */
    for(unsigned i=0;i<20;i++){now+=40;Pet_OnHand(3584,0,1);Pet_Update();}
    now+=300;Pet_OnHand(0,0,0);Pet_Update();int16_t stopped=drawn_x;
    for(unsigned i=0;i<30;i++){now+=40;Pet_Update();assert(drawn_x==stopped);}
    /* A WAVE creates one event and a timed wag; arrival alone did not. */
    reset(0);Pet_OnGesture(0,1);now=799;Pet_Update();assert(Pet_TakeAction()==PET_ACTION_NONE);
    now=PET_GESTURE_MAX_WINDOW_MS;Pet_Update();assert(Pet_TakeAction()==PET_ACTION_WAVE);
    assert(Pet_TakeAction()==PET_ACTION_NONE && drawn_sprite>=2 && drawn_sprite<=3);
    now++;Pet_OnGesture(0,1);Pet_Update();assert(Pet_TakeAction()==PET_ACTION_NONE);
    now=2201;Pet_Update();Pet_OnGesture(0,1);
    now+=PET_GESTURE_MAX_WINDOW_MS;Pet_Update();assert(Pet_TakeAction()==PET_ACTION_WAVE);
    /* Unsigned tick subtraction remains valid across HAL tick wrap. */
    reset(UINT32_MAX-500U);Pet_OnGesture(0,1);now+=PET_GESTURE_MAX_WINDOW_MS;
    Pet_Update();assert(Pet_TakeAction()==PET_ACTION_WAVE);
    puts("PASS: frame gate, horizontal limits, hand-loss stop, ignored directions, WAVE event/cooldown, tick wrap");
}
