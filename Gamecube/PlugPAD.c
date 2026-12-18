/**
 * WiiSX - PlugPAD.c
 * Copyright (C) 2007, 2008, 2009 Mike Slegeir
 * Copyright (C) 2007, 2008, 2009, 2010 sepp256
 * Copyright (C) 2007, 2008, 2009 emu_kidid
 * 
 * Basic Analog PAD plugin for WiiSX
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

#include <gccore.h>
#include <stdint.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdarg.h>
#include <errno.h>
#include <string.h>
#include <sys/types.h>
#include <ogc/pad.h>
#include "../plugins.h"
#include "../psxcommon.h"
#include "../psemu_plugin_defs.h"
#include "gc_input/controller.h"
#include "wiiSXconfig.h"
#include "PadSSSPSX.h"

PadDataS lastport1;
PadDataS lastport2;

extern void SysPrintf(char *fmt, ...);
extern volatile int stop;

/* Controller type, later do this by a Variable in the GUI */
//extern char controllerType = 0; // 0 = standard, 1 = analog (analog fails on old games)
long  PadFlags = 0;

virtualControllers_t virtualControllers[2];

controller_t* controller_ts[num_controller_t] =
#if defined(WII) && !defined(NO_BT)
	// Bluetooth controllers (and the DS4s fakemote shows as Wii Remotes)
	// before GameCube pads, so a pad left in port 1 doesn't take player 1
	{ &controller_Classic,
	  &controller_WiimoteNunchuk,
	  &controller_Wiimote,
	  &controller_WiiUPro,
	  &controller_WiiUGamepad,
	  &controller_GC,
	 };
#else
	{ &controller_GC,
	 };
#endif

// Use to invoke func on the mapped controller with args
#define DO_CONTROL(Control,func,args...) \
	virtualControllers[Control].control->func( \
		virtualControllers[Control].number, ## args)

void control_info_init(void){
	//Call once during emulator start to auto assign controllers (after
	//init_controller_ts() and loadSettings(): the defaults, then the saved mappings)
	auto_assign_controllers();
}

void pauseInput(void){
	int i;
	for(i=0; i<2; ++i)
		if(virtualControllers[i].inUse) DO_CONTROL(i, pause);
}

void resumeInput(void){
	int i;
	for(i=0; i<2; ++i)
		if(virtualControllers[i].inUse) DO_CONTROL(i, resume);
}

void init_controller_ts(void){
	int i, j;
	for(i=0; i<num_controller_t; ++i){
		controller_ts[i]->refreshAvailable();

		for(j=0; j<4; ++j){
			memcpy(&controller_ts[i]->config[j],
			       &controller_ts[i]->config_default,
			       sizeof(controller_config_t));
			memcpy(&controller_ts[i]->config_slot[j],
			       &controller_ts[i]->config_default,
			       sizeof(controller_config_t));
		}
	}
}

void assign_controller(int wv, controller_t* type, int wp){
	virtualControllers[wv].control = type;
	virtualControllers[wv].inUse   = 1;
	virtualControllers[wv].number  = wp;
	virtualControllers[wv].config  = &type->config[wv];

	type->assign(wp,wv);
}

void unassign_controller(int wv){
	virtualControllers[wv].control = NULL;
	virtualControllers[wv].inUse   = 0;
	virtualControllers[wv].number  = -1;
}

// Automatic assignment goes by slot: player N is whatever Bluetooth
// controller holds slot N (a Wii Remote with its extension, a Wii U Pro
// Controller, or a DS4 that fakemote shows as a Wii Remote), and the
// GameCube pad in port N plays alongside it (read_player). A GameCube pad
// alone in port N is player N. GameCube pads never push a Bluetooth
// controller into another slot.
void auto_assign_controllers(void)
{
	//TODO: Map 5 or 8 controllers if multitaps are used.
	int i,t;

	for(t=0; t<num_controller_t; ++t)
		controller_ts[t]->refreshAvailable();

	for(i=0; i<2; ++i){
		controller_t* type = NULL;
		for(t=0; t<num_controller_t && !type; ++t)
			if(controller_ts[t] != &controller_GC && controller_ts[t]->available[i])
				type = controller_ts[t];
		if(!type && controller_GC.available[i])
			type = &controller_GC;

		if(type){
			// unchanged: leave it be (assign() isn't free for every type)
			if(virtualControllers[i].control != type || virtualControllers[i].number != i ||
			   !virtualControllers[i].inUse)
				assign_controller(i, type, i);
			padType[i] = type == &controller_GC ? PADTYPE_GAMECUBE : PADTYPE_WII;
			padAssign[i] = i;
		} else {
			unassign_controller(i);
			padType[i] = PADTYPE_NONE;
		}
	}
}

// The GameCube pad playing alongside player Control's Bluetooth controller
// (automatic assignment only), or -1
static int gc_companion(int Control){
	if(padAutoAssign != PADAUTOASSIGN_AUTOMATIC) return -1;
	if(virtualControllers[Control].inUse && virtualControllers[Control].control == &controller_GC)
		return -1;
	return controller_GC.available[Control] ? Control : -1;
}

int player_usable(int Control){
	return (virtualControllers[Control].inUse &&
	        virtualControllers[Control].control != NULL &&
	        virtualControllers[Control].number >= 0 &&
	        virtualControllers[Control].number < 4) ||
	       gc_companion(Control) >= 0;
}

// Either stick, whichever is pushed further from the centre
static void pick_stick(u8* x, u8* y, u8 ox, u8 oy){
	int d  = (*x-128)*(*x-128) + (*y-128)*(*y-128);
	int od = (ox-128)*(ox-128) + (oy-128)*(oy-128);
	if(od > d){ *x = ox; *y = oy; }
}

// Player Control's input: its controller's, and its companion GameCube
// pad's on top. Returns nonzero when either asks to leave the game.
int read_player(int Control, BUTTONS* keys){
	int stop_requested = 0;
	int gc = gc_companion(Control);

	keys->btns.All = 0xFFFF;
	keys->leftStickX = keys->leftStickY = keys->rightStickX = keys->rightStickY = 128;

	if(virtualControllers[Control].inUse && virtualControllers[Control].control)
		stop_requested |= virtualControllers[Control].control->GetKeys(
			virtualControllers[Control].number, keys, virtualControllers[Control].config);

	if(gc >= 0){
		BUTTONS pad;
		stop_requested |= controller_GC.GetKeys(gc, &pad, &controller_GC.config[Control]);
		keys->btns.All &= pad.btns.All; // pressed is 0
		pick_stick(&keys->leftStickX, &keys->leftStickY, pad.leftStickX, pad.leftStickY);
		pick_stick(&keys->rightStickX, &keys->rightStickY, pad.rightStickX, pad.rightStickY);
	}
	return stop_requested;
}

// The menu buttons (each controller's menu combo, Home on a Bluetooth
// controller, Start+Z held on a GameCube pad) are checked every frame as well
// as when the game reads its pads, so like the Reset button they work while
// a game isn't reading them (loading, FMV)
void check_menu_buttons(void){
	int i;
	for(i=0; i<2; ++i){
		BUTTONS keys;
		if(player_usable(i) && read_player(i, &keys))
			stop = 1;
	}
}

void rumble_player(int Control, int rumble){
	int gc = gc_companion(Control);
	if(virtualControllers[Control].inUse && virtualControllers[Control].control)
		virtualControllers[Control].control->rumble(virtualControllers[Control].number, rumble);
	if(gc >= 0)
		controller_GC.rumble(gc, rumble);
}

// Reads the four mappings save_mappings() wrote; 0 (and slots untouched) if the
// file is short, for another controller or another version
static int read_mappings(FILE* f, controller_t* controller, controller_config_t* out){
	int i;
	char magic[4] = { 
		'W', 'X', controller->identifier, CONTROLLER_CONFIG_VERSION
	};
	char actual[4];
	int ok = 1;
	controller_config_t slots[4];

	if(fread(actual, 1, 4, f) != 4)
		return 0;
	if(memcmp(magic, actual, 4))
		return 0;
	
	// Read an index from the file and turn it into an entry of list.
	// A short read or an out-of-range value marks the file as bad.
	inline button_t* getPointer(button_t* list, int size){
		unsigned int index = 0;
		if(fread(&index, 4, 1, f) != 1 || size <= 0)
			ok = 0;
		if(size <= 0)
			return list;
		return list + (index % (unsigned int)size);
	}
	inline button_t* getButton(void){
		return getPointer(controller->buttons, controller->num_buttons);
	}
	inline int getInt(void){
		int value = 0;
		if(fread(&value, 4, 1, f) != 1)
			ok = 0;
		return value ? 1 : 0;
	}
	
	for(i=0; i<4 && ok; ++i){
		slots[i].SQU = getButton();
		slots[i].CRO = getButton();
		slots[i].CIR = getButton();
		slots[i].TRI = getButton();
		
		slots[i].R1 = getButton();
		slots[i].L1 = getButton();
		slots[i].R2 = getButton();
		slots[i].L2 = getButton();
		slots[i].R3 = getButton();
		slots[i].L3 = getButton();

		slots[i].DL = getButton();
		slots[i].DR = getButton();
		slots[i].DU = getButton();
		slots[i].DD = getButton();

		slots[i].START  = getButton();
		slots[i].SELECT = getButton();
				
		slots[i].analogL = 
			getPointer(controller->analog_sources, controller->num_analog_sources);
		slots[i].analogR = 
			getPointer(controller->analog_sources, controller->num_analog_sources);
		slots[i].exit =
			getPointer(controller->menu_combos, controller->num_menu_combos);
		slots[i].invertedYL = getInt();
		slots[i].invertedYR = getInt();
	}

	// keep the current mappings if the file was truncated
	if(!ok)
		return 0;
	memcpy(out, slots, sizeof(slots));
	return 1;
}

int load_configurations(FILE* f, controller_t* controller){
	if(!read_mappings(f, controller, controller->config_slot))
		return 0;

	if ((unsigned char)loadButtonSlot < 4) {   // LOADBUTTON_DEFAULT keeps the defaults
		int j;
		for(j=0; j<4; ++j)
			memcpy(&controller->config[j],
			       &controller->config_slot[(int)loadButtonSlot],
			       sizeof(controller_config_t));
	}
	
	return 1;
}

static void save_mappings(FILE* f, controller_t* controller, controller_config_t* slots){
	int i;
	char magic[4] = { 
		'W', 'X', controller->identifier, CONTROLLER_CONFIG_VERSION
	};
	fwrite(magic, 1, 4, f);
	
	for(i=0; i<4; ++i){
		fwrite(&slots[i].SQU->index, 4, 1, f);
		fwrite(&slots[i].CRO->index, 4, 1, f);
		fwrite(&slots[i].CIR->index, 4, 1, f);
		fwrite(&slots[i].TRI->index, 4, 1, f);
		
		fwrite(&slots[i].R1->index, 4, 1, f);
		fwrite(&slots[i].L1->index, 4, 1, f);
		fwrite(&slots[i].R2->index, 4, 1, f);
		fwrite(&slots[i].L2->index, 4, 1, f);
		fwrite(&slots[i].R3->index, 4, 1, f);
		fwrite(&slots[i].L3->index, 4, 1, f);
		
		fwrite(&slots[i].DL->index, 4, 1, f);
		fwrite(&slots[i].DR->index, 4, 1, f);
		fwrite(&slots[i].DU->index, 4, 1, f);
		fwrite(&slots[i].DD->index, 4, 1, f);
		
		fwrite(&slots[i].START->index, 4, 1, f);
		fwrite(&slots[i].SELECT->index, 4, 1, f);
				
		fwrite(&slots[i].analogL->index, 4, 1, f);
		fwrite(&slots[i].analogR->index, 4, 1, f);
		fwrite(&slots[i].exit->index, 4, 1, f);
		fwrite(&slots[i].invertedYL, 4, 1, f);
		fwrite(&slots[i].invertedYR, 4, 1, f);
	}
}

void save_configurations(FILE* f, controller_t* controller){
	save_mappings(f, controller, controller->config_slot);
}

// The mappings in use, kept between starts (Load Button Slot "Last used"): every
// controller type's four, one after another, in controller_ts order
static char controls_in_use_usb; // the settings came from the USB drive

void load_controls_in_use(int usb){
	int i;
	controls_in_use_usb = usb;
	FILE* f = fopen(usb ? "usb:/wiisxrx/controls.cfg" : "sd:/wiisxrx/controls.cfg", "rb");
	if(!f) return;
	for(i=0; i<num_controller_t; ++i){
		controller_config_t in_use[4];
		if(!read_mappings(f, controller_ts[i], in_use))
			break; // the rest keep their defaults
		memcpy(controller_ts[i]->config, in_use, sizeof(in_use));
	}
	fclose(f);
}

void save_controls_in_use(void){
	int i;
	FILE* f = fopen(controls_in_use_usb ? "usb:/wiisxrx/controls.cfg" : "sd:/wiisxrx/controls.cfg", "wb");
	if(!f) return;
	for(i=0; i<num_controller_t; ++i)
		save_mappings(f, controller_ts[i], controller_ts[i]->config);
	fclose(f);
}

long PAD__init(long flags) {
	PadFlags |= flags;

	return PSE_PAD_ERR_SUCCESS;
}

long PAD__shutdown(void) {
	return PSE_PAD_ERR_SUCCESS;
}

long PAD__open(void)
{
	return PSE_PAD_ERR_SUCCESS;
}

long PAD__close(void) {
	return PSE_PAD_ERR_SUCCESS;
}
/*
long PAD__readPort1(PadDataS* pad) {
	//TODO: Multitap support; Light Gun support

	if( virtualControllers[0].inUse && DO_CONTROL(0, GetKeys, (BUTTONS*)&PAD_1) ) {
		stop = 1;
	}

	if(controllerType == CONTROLLERTYPE_STANDARD) {
		pad->controllerType = PSE_PAD_TYPE_STANDARD; 	// Standard Pad
	}
	else if(controllerType == CONTROLLERTYPE_ANALOG) {
		pad->controllerType = PSE_PAD_TYPE_ANALOGPAD; 	// Analog Pad  (Right JoyStick)
		pad->leftJoyX  = PAD_1.leftStickX;
		pad->leftJoyY  = PAD_1.leftStickY;
		pad->rightJoyX = PAD_1.rightStickX;
		pad->rightJoyY = PAD_1.rightStickY;
	}
	else { 
		//TODO: Light Gun
	}

	pad->buttonStatus = PAD_1.btns.All;  //set the buttons

	return PSE_PAD_ERR_SUCCESS;
}

long PAD__readPort2(PadDataS* pad) {
	//TODO: Multitap support; Light Gun support

	if( virtualControllers[1].inUse && DO_CONTROL(1, GetKeys, (BUTTONS*)&PAD_2) ) {
		stop = 1;
	}

	if(controllerType == CONTROLLERTYPE_STANDARD) {
		pad->controllerType = PSE_PAD_TYPE_STANDARD; 	// Standard Pad
	}
	else if(controllerType == CONTROLLERTYPE_ANALOG) {
		pad->controllerType = PSE_PAD_TYPE_ANALOGPAD; 	// Analog Pad  (Right JoyStick)
		pad->leftJoyX  = PAD_2.leftStickX;
		pad->leftJoyY  = PAD_2.leftStickY;
		pad->rightJoyX = PAD_2.rightStickX;
		pad->rightJoyY = PAD_2.rightStickY;
	}
	else { 
		//TODO: Light Gun
	}

	pad->buttonStatus = PAD_2.btns.All;  //set the buttons

	return PSE_PAD_ERR_SUCCESS;
}
*/
