/****************************************************************************
 * WiiMC
 * usb2storage.h -- USB mass storage support, inside starlet
 * Copyright (C) 2008 Kwiirk
 * Improved for homebrew by rodries and Tantric
 * 
 * IOS 202 and the ehcimodule must be loaded before using this!
 ***************************************************************************/

#ifndef __USB2STORAGE_H__
#define __USB2STORAGE_H__

#include <stdbool.h>
#include <ogc/disc_io.h>

#ifdef __cplusplus
	extern "C" {
#endif

void USB2Enable(bool e);
/* the USB interface picked by USB2Enable(), to pass to fatMountSimple */
const DISC_INTERFACE* USB2GetInterface(void);

#ifdef __cplusplus
	}
#endif

#endif
