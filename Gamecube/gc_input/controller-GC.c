/**
 * WiiSX - controller-GC.c
 * Copyright (C) 2007, 2008, 2009 Mike Slegeir
 * Copyright (C) 2007, 2008, 2009, 2010 sepp256
 * Copyright (C) 2007, 2008, 2009 emu_kidid
 * 
 * Gamecube controller input module
 *
 * WiiSX homepage: http://www.emulatemii.com
 * email address: tehpola@gmail.com
 *                sepp256@gmail.com
 *                emukidid@gmail.com
 *
 *
 * This program is free software; you can redistribute it and/
 * or modify it under the terms of the GNU General Public Li-
 * cence as published by the Free Software Foundation; either
 * version 2 of the Licence, or any later version.
 *
 * This program is distributed in the hope that it will be use-
 * ful, but WITHOUT ANY WARRANTY; without even the implied war-
 * ranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public Licence for more details.
 *
**/


#include <string.h>
#include <ogc/pad.h>
#include <ogc/lwp_watchdog.h>
#include "controller.h"
#include "../wiiSXconfig.h"
#include "../wfctl.h"

enum {
	ANALOG_AS_ANALOG = 1, C_STICK_AS_ANALOG = 2,
};

enum {
	ANALOG_L         = 0x01 << 16,
	ANALOG_R         = 0x02 << 16,
	ANALOG_U         = 0x04 << 16,
	ANALOG_D         = 0x08 << 16,
	C_STICK_L        = 0x10 << 16,
	C_STICK_R        = 0x20 << 16,
	C_STICK_U        = 0x40 << 16,
	C_STICK_D        = 0x80 << 16,
	PAD_TRIGGER_Z_UP = 0x0100 << 16,
	START_HELD_BACK  = 0x0200 << 16, // Start, through the Start + Z filter
	Z_ALONE          = 0x0400 << 16, // Z without L or R, through the Start + Z filter
};

static button_t buttons[] = {
	{  0, ~0,                                "None" },
	{  1, PAD_BUTTON_UP,                     "D-Up" },
	{  2, PAD_BUTTON_LEFT,                   "D-Left" },
	{  3, PAD_BUTTON_RIGHT,                  "D-Right" },
	{  4, PAD_BUTTON_DOWN,                   "D-Down" },
	{  5, PAD_TRIGGER_L|PAD_TRIGGER_Z_UP,    "L-Z" },
	{  6, PAD_TRIGGER_R|PAD_TRIGGER_Z_UP,    "R-Z" },
	{  7, PAD_TRIGGER_L|PAD_TRIGGER_Z,       "L+Z" },
	{  8, PAD_TRIGGER_R|PAD_TRIGGER_Z,       "R+Z" },
	{  9, PAD_BUTTON_A,                      "A" },
	{ 10, PAD_BUTTON_B,                      "B" },
	{ 11, PAD_BUTTON_X,                      "X" },
	{ 12, PAD_BUTTON_Y,                      "Y" },
	{ 13, PAD_BUTTON_START|PAD_TRIGGER_Z_UP, "Start-Z" },
	{ 14, PAD_BUTTON_START|PAD_TRIGGER_Z,    "Start+Z" },
	{ 15, C_STICK_U,                         "C-Up" },
	{ 16, C_STICK_L,                         "C-Left" },
	{ 17, C_STICK_R,                         "C-Right" },
	{ 18, C_STICK_D,                         "C-Down" },
	{ 19, ANALOG_U,                          "A-Up" },
	{ 20, ANALOG_L,                          "A-Left" },
	{ 21, ANALOG_R,                          "A-Right" },
	{ 22, ANALOG_D,                          "A-Down" },
	{ 23, START_HELD_BACK,                   "Start" },
	{ 24, Z_ALONE,                           "Z" },
};

static button_t analog_sources[] = {
	{ 0, ANALOG_AS_ANALOG,  "Analog Stick" },
	{ 1, C_STICK_AS_ANALOG, "C-Stick" },
};

// The menu opens only by holding Start + Z: no other combo to pick
static button_t menu_combos[] = {
	{ 0, 0, "Hold Start+Z" },
};

u32 gc_connected;

// Hold Start + Z for MENU_HOLD_MS to open the menu (Wii Remotes, Classic
// Controllers and a DS4 use Home / PS). Start and Z are held back for a short
// window when pressed; pressed together within it, the game sees neither while
// they are held, so opening the menu never presses them in the game. Alone,
// each reaches the game once the window is over, or as a short tap if it was
// let go within it. Z alone is Select; L + Z and R + Z (L2, R2) read Z as it is.
#define HOLDBACK_MS 100
#define TAP_MS      50 // a tap let go inside the window still reaches the game for this long

typedef struct {
	char held[2];
	u64  pressedAt[2];
	char tap[2];
	u64  tapAt[2];
	char together;
	char bothHeld;
	u64  bothSince;
	char menuFired;
} combo_t;

static combo_t combo[4];

static inline u32 msSince(u64 then, u64 now)
{
	return ticks_to_millisecs(diff_ticks(then, now));
}

// Returns Start / Z (PAD_BUTTON_START, PAD_TRIGGER_Z) as the game may see them,
// and sets *menu on the read the MENU_HOLD_MS hold completes
static unsigned int filterStartZ(int Control, unsigned int b, int* menu)
{
	static const unsigned int bit[2] = { PAD_BUTTON_START, PAD_TRIGGER_Z };
	combo_t* c = &combo[Control];
	u64 now = gettime();
	unsigned int out = 0;
	int k;

	for(k=0; k<2; ++k){
		int down = (b & bit[k]) != 0;
		if(down && !c->held[k]){
			c->held[k] = 1;
			c->pressedAt[k] = now;
			// the other one still inside its window: pressed together
			if(c->held[1-k] && msSince(c->pressedAt[1-k], now) < HOLDBACK_MS)
				c->together = 1;
		} else if(!down && c->held[k]){
			c->held[k] = 0;
			// let go within the window, alone: a tap
			if(!c->together && msSince(c->pressedAt[k], now) < HOLDBACK_MS){
				c->tap[k] = 1;
				c->tapAt[k] = now;
			}
		}
	}

	// the menu: both held for MENU_HOLD_MS, once per hold
	if(c->held[0] && c->held[1]){
		if(!c->bothHeld){
			c->bothHeld = 1;
			c->bothSince = now;
		} else if(!c->menuFired && msSince(c->bothSince, now) >= MENU_HOLD_MS){
			c->menuFired = 1;
			c->together = 1;
			*menu = 1;
		}
	} else {
		c->bothHeld = 0;
		c->menuFired = 0;
	}
	if(!c->held[0] && !c->held[1])
		c->together = 0;

	for(k=0; k<2; ++k){
		int on = 0;
		if(c->held[k]){
			c->tap[k] = 0;
			on = !c->together && msSince(c->pressedAt[k], now) >= HOLDBACK_MS;
		} else if(c->tap[k]){
			if(msSince(c->tapAt[k], now) < TAP_MS) on = 1;
			else c->tap[k] = 0;
		}
		if(on)
			out |= bit[k];
	}
	return out;
}

static unsigned int getButtons(int Control, int* menu)
{
	unsigned int b = PAD_ButtonsHeld(Control);
	unsigned int f = filterStartZ(Control, b, menu);
	if(f & PAD_BUTTON_START) b |= START_HELD_BACK;
	if((f & PAD_TRIGGER_Z) && !(b & (PAD_TRIGGER_L|PAD_TRIGGER_R))) b |= Z_ALONE;
	s8 stickX      = PAD_StickX(Control);
	s8 stickY      = PAD_StickY(Control);
	s8 substickX   = PAD_SubStickX(Control);
	s8 substickY   = PAD_SubStickY(Control);
	
	if(stickX    < -48) b |= ANALOG_L;
	if(stickX    >  48) b |= ANALOG_R;
	if(stickY    >  48) b |= ANALOG_U;
	if(stickY    < -48) b |= ANALOG_D;
	
	if(substickX < -48) b |= C_STICK_L;
	if(substickX >  48) b |= C_STICK_R;
	if(substickY >  48) b |= C_STICK_U;
	if(substickY < -48) b |= C_STICK_D;
	
	if(!(b & PAD_TRIGGER_Z)) b |= PAD_TRIGGER_Z_UP;

	return b;
}

static inline u8 GCtoPSXAnalog(int a)
{
	a = a * 4 / 3; // GC ranges -96 ~ 96 (192 values, PSX has 256)
	if(a >= 128) a = 127; else if(a < -128) a = -128; // clamp
	return a + 128; // PSX controls range 0-255
}

static int _GetKeys(int Control, BUTTONS * Keys, controller_config_t* config)
{
	if(padNeedScan){ gc_connected = PAD_ScanPads(); padNeedScan = 0; }
	BUTTONS* c = Keys;
	memset(c, 0, sizeof(BUTTONS));
	//Reset buttons & sticks
	c->btns.All = 0xFFFF;
	c->leftStickX = c->leftStickY = c->rightStickX = c->rightStickY = 128;

	controller_GC.available[Control] = (gc_connected & (1<<Control)) ? 1 : 0;
	if (!controller_GC.available[Control]) return 0;

	int menu = 0;
	unsigned int b = getButtons(Control, &menu);
	inline int isHeld(button_tp button){
		return (b & button->mask) == button->mask ? 0 : 1;
	}
	
	c->btns.SQUARE_BUTTON    = isHeld(config->SQU);
	c->btns.CROSS_BUTTON     = isHeld(config->CRO);
	c->btns.CIRCLE_BUTTON    = isHeld(config->CIR);
	c->btns.TRIANGLE_BUTTON  = isHeld(config->TRI);

	c->btns.R1_BUTTON    = isHeld(config->R1);
	c->btns.L1_BUTTON    = isHeld(config->L1);
	c->btns.R2_BUTTON    = isHeld(config->R2);
	c->btns.L2_BUTTON    = isHeld(config->L2);

	c->btns.L_DPAD       = isHeld(config->DL);
	c->btns.R_DPAD       = isHeld(config->DR);
	c->btns.U_DPAD       = isHeld(config->DU);
	c->btns.D_DPAD       = isHeld(config->DD);

	c->btns.START_BUTTON  = isHeld(config->START);
	c->btns.R3_BUTTON    = isHeld(config->R3);
	c->btns.L3_BUTTON    = isHeld(config->L3);
	c->btns.SELECT_BUTTON = isHeld(config->SELECT);

	//adjust values by 128 cause PSX sticks range 0-255 with a 128 center pos
	int stickX = 0, stickY = 0;
	if(config->analogL->mask == ANALOG_AS_ANALOG){
		stickX = PAD_StickX(Control);
		stickY = PAD_StickY(Control);
	} else if(config->analogL->mask == C_STICK_AS_ANALOG){
		stickX = PAD_SubStickX(Control);
		stickY = PAD_SubStickY(Control);
	}
	c->leftStickX = GCtoPSXAnalog(stickX);
	c->leftStickY = GCtoPSXAnalog(config->invertedYL ? stickY : -stickY);

	if(config->analogR->mask == ANALOG_AS_ANALOG){
		stickX = PAD_StickX(Control);
		stickY = PAD_StickY(Control);
	} else if(config->analogR->mask == C_STICK_AS_ANALOG){
		stickX = PAD_SubStickX(Control);
		stickY = PAD_SubStickY(Control);
	}
	c->rightStickX = GCtoPSXAnalog(stickX);
	c->rightStickY = GCtoPSXAnalog(config->invertedYR ? stickY : -stickY);

	// Return 1 when Start + Z has been held for MENU_HOLD_MS: the only way in
	return menu;
}

static void pause(int Control){
	PAD_ControlMotor(Control, PAD_MOTOR_STOP);
}

static void resume(int Control){ }

static void rumble(int Control, int rumble){
	PAD_ControlMotor(Control, (rumble && rumbleEnabled) ? PAD_MOTOR_RUMBLE : PAD_MOTOR_STOP);
}

static void configure(int Control, controller_config_t* config){
	// Don't know how this should be integrated
}

static void assign(int p, int v){
	// Nothing to do here
}

static void refreshAvailable(void);

controller_t controller_GC =
	{ 'G',
	  _GetKeys,
	  configure,
	  assign,
	  pause,
	  resume,
	  rumble,
	  refreshAvailable,
	  {0, 0, 0, 0},
	  sizeof(buttons)/sizeof(buttons[0]),
	  buttons,
	  sizeof(analog_sources)/sizeof(analog_sources[0]),
	  analog_sources,
	  sizeof(menu_combos)/sizeof(menu_combos[0]),
	  menu_combos,
	  { .SQU        = &buttons[10], // B
	    .CRO        = &buttons[9],  // A
	    .CIR        = &buttons[11], // X
	    .TRI        = &buttons[12], // Y
	    .R1         = &buttons[6],  // Right Trigger - Z
	    .L1         = &buttons[5],  // Left Trigger - Z
	    .R2         = &buttons[8],  // Right Trigger + Z
	    .L2         = &buttons[7],  // Left Trigger + Z
	    .R3         = &buttons[0],  // None
	    .L3         = &buttons[0],  // None
	    .DL         = &buttons[2],  // D-Pad Left
	    .DR         = &buttons[3],  // D-Pad Right
	    .DU         = &buttons[1],  // D-Pad Up
	    .DD         = &buttons[4],  // D-Pad Down
	    .START      = &buttons[23], // Start (held back, see filterStartZ)
	    .SELECT     = &buttons[24], // Z (alone, held back)
	    .analogL    = &analog_sources[0], // Analog Stick
	    .analogR    = &analog_sources[1], // C stick
	    .exit       = &menu_combos[0], // Hold Start+Z
	    .invertedYL = 0,
	    .invertedYR = 0,
	  }
	 };


static void refreshAvailable(void){

	if(padNeedScan){ gc_connected = PAD_ScanPads(); padNeedScan = 0; }

	int i;
	for(i=0; i<4; ++i)
		controller_GC.available[i] = (gc_connected & (1<<i));
}

// Alone, Start and Z go through the Start + Z filter (as the defaults have them), and L and R
// don't count while Z is held (L + Z, R + Z are L2, R2); held together with another button as
// one input, each is the button itself
unsigned int wfctl_mask_GC(int b, int together){
	static const unsigned int mask[] = { // G_A .. G_C_RIGHT
		PAD_BUTTON_A, PAD_BUTTON_B, PAD_BUTTON_X, PAD_BUTTON_Y, 0, 0, 0, 0,
		PAD_BUTTON_UP, PAD_BUTTON_DOWN, PAD_BUTTON_LEFT, PAD_BUTTON_RIGHT,
		C_STICK_U, C_STICK_D, C_STICK_L, C_STICK_R,
	};
	switch(b){
	case WFB_G_Z:     return together ? PAD_TRIGGER_Z : Z_ALONE;
	case WFB_G_L:     return together ? PAD_TRIGGER_L : PAD_TRIGGER_L|PAD_TRIGGER_Z_UP;
	case WFB_G_R:     return together ? PAD_TRIGGER_R : PAD_TRIGGER_R|PAD_TRIGGER_Z_UP;
	case WFB_G_START: return together ? PAD_BUTTON_START : START_HELD_BACK;
	}
	return (b >= WFB_G_A && b <= WFB_G_C_RIGHT) ? mask[b - WFB_G_A] : 0;
}
