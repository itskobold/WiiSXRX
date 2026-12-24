/**
 * WiiSX - fileBrowser-libfat.c
 * Copyright (C) 2007, 2008, 2009 Mike Slegeir
 * Copyright (C) 2007, 2008, 2009 emu_kidid
 *
 * fileBrowser for any devices using libfat
 *
 * Wii64 homepage: http://www.emulatemii.com
 * email address: tehpola@gmail.com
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


#include <fat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include "fileBrowser.h"
#include "../wfctl.h"
#include <sdcard/gcsd.h>

extern BOOL hasLoadedROM;
extern volatile int stop;

#ifdef HW_RVL
#define DEVICE_REMOVAL_THREAD
#endif

#ifdef HW_RVL
#include <sdcard/wiisd_io.h>
#include <ogc/usbstorage.h>
const DISC_INTERFACE* frontsd = &__io_wiisd;
const DISC_INTERFACE* usb = &__io_usbstorage;
#endif
const DISC_INTERFACE* carda = &__io_gcsda;
const DISC_INTERFACE* cardb = &__io_gcsdb;

// Threaded insertion/removal detection
#define THREAD_SLEEP 100
#define FRONTSD 1
#define CARD_A  2
#define CARD_B  3
// shared between the main thread and the removal thread
static lwp_t removalThread = LWP_THREAD_NULL;
static volatile int rThreadRun = 0;
static int rThreadCreated = 0;
static volatile char sdMounted  = 0;
static volatile char sdNeedsUnmount  = 0;
static volatile char usbMounted = 0;
static volatile char usbNeedsUnmount = 0;

fileBrowser_file topLevel_libfat_Default =
	{ "sd:/ROMS/PS1", // file name
	  0, // sector
	  0, // offset
	  0, // size
	  FILE_BROWSER_ATTR_DIR
	 };

fileBrowser_file topLevel_libfat_USB =
	{ "usb:/ROMS/PS1", // file name
	  0, // sector
	  0, // offset
	  0, // size
	  FILE_BROWSER_ATTR_DIR
	 };

fileBrowser_file saveDir_libfat_Default =
	{ "sd:/wiisxrx/saves",
	  0,
	  0,
	  0,
	  FILE_BROWSER_ATTR_DIR
	 };

/* the PS1 saves' folder on the USB drive: in the folder of the user who is playing (WiiFlow's),
   fileBrowser_libfat_setSavesRoot */
#define USB_SAVES_DIR "usb:" WFSAVES_DEFAULT "/PS1"

fileBrowser_file saveDir_libfat_USB =
	{ USB_SAVES_DIR "/saves",	// on the drive, named for the console like the other emulators'
	  0,
	  0,
	  0,
	  FILE_BROWSER_ATTR_DIR
	 };

fileBrowser_file saveStatesDir_libfat_USB =
	{ USB_SAVES_DIR "/savestates",
	  0,
	  0,
	  0,
	  FILE_BROWSER_ATTR_DIR
	 };

fileBrowser_file biosDir_libfat_Default =
	{ "sd:/wiisxrx/bios",
	  0,
	  0,
	  0,
	  FILE_BROWSER_ATTR_DIR
	 };

fileBrowser_file biosDir_libfat_USB =
	{ "usb:/wiisxrx/bios",
	  0,
	  0,
	  0,
	  FILE_BROWSER_ATTR_DIR
	 };

void continueRemovalThread()
{
#ifdef DEVICE_REMOVAL_THREAD
  if(rThreadRun || removalThread == LWP_THREAD_NULL)
	return;
  rThreadRun = 1;
  LWP_ResumeThread(removalThread);
#endif
}

void pauseRemovalThread()
{
#ifdef DEVICE_REMOVAL_THREAD
  if(!rThreadRun || removalThread == LWP_THREAD_NULL)
	return;
  rThreadRun = 0;

  // wait for thread to finish
  while(!LWP_ThreadIsSuspended(removalThread)) usleep(THREAD_SLEEP);
#endif
}

static int devsleep = 1*1000*1000;

static void *removalCallback (void *arg)
{
  while(devsleep > 0)
  {
	if(!rThreadRun)
	  LWP_SuspendThread(removalThread);
	usleep(THREAD_SLEEP);
	devsleep -= THREAD_SLEEP;
  }

  while (1)
  {
	switch(sdMounted) //some kind of SD is mounted
	{
#ifdef HW_RVL
	  case FRONTSD:   //check which one, if removed, set as unmounted
		if(!frontsd->isInserted()) {
		  sdNeedsUnmount=sdMounted;
		  sdMounted=0;
		}
		break;
#endif
/*    //Polling EXI is bad with locks, so lets not do it.
	  case CARD_A:   //check which one, if removed, set as unmounted
		if(!carda->isInserted()) {
		  sdNeedsUnmount=sdMounted;
		  sdMounted=0;
		}
		break;
	  case CARD_B:   //check which one, if removed, set as unmounted
		if(!cardb->isInserted()) {
		  sdNeedsUnmount=sdMounted;
		  sdMounted=0;
		}
		break;
*/
	}
#ifdef HW_RVL
	if(usbMounted) // check if the device was removed
	  if(!usb->isInserted()) {
		usbMounted = 0;
		usbNeedsUnmount=1;
	  }
#endif

	devsleep = 1000*1000; // 1 sec
	while(devsleep > 0)
	{
	  if(!rThreadRun)
		LWP_SuspendThread(removalThread);
	  usleep(THREAD_SLEEP);
	  devsleep -= THREAD_SLEEP;
	}
  }
  return NULL;
}

void InitRemovalThread()
{
#ifdef DEVICE_REMOVAL_THREAD
  if(LWP_CreateThread (&removalThread, removalCallback, NULL, NULL, 0, 40) < 0)
	removalThread = LWP_THREAD_NULL;   // run without removal detection
  rThreadCreated = 1;
#endif
}

int fileBrowser_libfat_readDir(fileBrowser_file* file, fileBrowser_file** dir){

  pauseRemovalThread();

  *dir = NULL;
  DIR* dp = opendir( file->name );
	if(!dp) {
		continueRemovalThread();
		return FILE_BROWSER_ERROR;
	}
	struct dirent * temp = NULL;

	// Set everything up to read
	int num_entries = 2, i = 0;
	*dir = malloc( num_entries * sizeof(fileBrowser_file) );
	if(!*dir) {
		closedir(dp);
		continueRemovalThread();
		return FILE_BROWSER_ERROR;
	}
	// Read each entry of the directory
	while( (temp = readdir(dp)) != NULL ){
		fileBrowser_file entry;
		// skip the "._name" metadata files macOS writes next to every file
		// it copies to a FAT card: they are never games, BIOSes or saves
		if(temp->d_name[0] == '.' && temp->d_name[1] == '_')
			continue;
		memset(&entry, 0, sizeof(entry));
		// skip entries whose full path doesn't fit: a cut path names another file
		int n = snprintf(entry.name, sizeof(entry.name), "%s/%s", file->name, temp->d_name);
		if(n < 0 || n >= (int)sizeof(entry.name))
			continue;
		entry.offset = 0;
		entry.size	 = 0; //TODO
		entry.attr	 = (temp->d_type & DT_DIR) ?
							FILE_BROWSER_ATTR_DIR : 0;
		// Make sure we have room for this one
		if(i == num_entries){
			fileBrowser_file* bigger = realloc( *dir, (num_entries + 1) * sizeof(fileBrowser_file) );
			if(!bigger) break;   // out of memory: list what we have
			*dir = bigger;
			++num_entries;
		}
		memcpy(&(*dir)[i], &entry, sizeof(entry));
		++i;
	}

	closedir(dp);
	continueRemovalThread();

	return i;
}

int fileBrowser_libfat_open(fileBrowser_file* file) {
  struct stat fileInfo;
  if(!stat(&file->name[0], &fileInfo)){
	file->offset = 0;
	file->discoffset = 0;
	file->size = fileInfo.st_size;
	return 0;
  }
  return FILE_BROWSER_ERROR_NO_FILE;
}

int fileBrowser_libfat_seekFile(fileBrowser_file* file, unsigned int where, unsigned int type){
	if(type == FILE_BROWSER_SEEK_SET) file->offset = where;
	else if(type == FILE_BROWSER_SEEK_CUR) file->offset += where;
	else file->offset = file->size + where;

	return 0;
}

int fileBrowser_libfat_readFile(fileBrowser_file* file, void* buffer, unsigned int length){
  pauseRemovalThread();
	FILE* f = fopen( file->name, "rb" );
	if(!f) {
		continueRemovalThread();
		return FILE_BROWSER_ERROR;
	}

	// unsigned offset, so files up to 4GB work
	if(fseeko(f, (off_t)file->offset, SEEK_SET) != 0) {
		fclose(f);
		continueRemovalThread();
		return FILE_BROWSER_ERROR;
	}
	int bytes_read = fread(buffer, 1, length, f);
	if(bytes_read > 0) file->offset += bytes_read;

	fclose(f);
	continueRemovalThread();
	return bytes_read;
}

int fileBrowser_libfat_writeFile(fileBrowser_file* file, void* buffer, unsigned int length){
  pauseRemovalThread();
	// A write at an offset updates the file in place; "wb" would
	// truncate it and lose everything before the offset.
	FILE* f = NULL;
	if(file->offset > 0)
		f = fopen( file->name, "r+b" );
	if(!f)
		f = fopen( file->name, "wb" );
	if(!f) {
		continueRemovalThread();
		return FILE_BROWSER_ERROR;
	}

	if(fseeko(f, (off_t)file->offset, SEEK_SET) != 0) {
		fclose(f);
		continueRemovalThread();
		return FILE_BROWSER_ERROR;
	}
	int bytes_written = fwrite(buffer, 1, length, f);
	if(bytes_written > 0) file->offset += bytes_written;

	// a failed flush/close means the data may not be on the card
	if(fclose(f) != 0 && bytes_written > 0)
		bytes_written = FILE_BROWSER_ERROR;
	continueRemovalThread();
	return bytes_written;
}

/* call fileBrowser_libfat_init as much as you like for all devices
	- returns 0 on device not present/error
	- returns 1 on ok
*/
/* the folders saves and save states are written to: nothing else makes them, and writes fail
   without them */
static char usbSavesRoot[sizeof("usb:") + WFSAVES_MAX] = "usb:" WFSAVES_DEFAULT;

static void makeUsbFolders(void){
	char ps1[sizeof(usbSavesRoot) + 8];
	mkdir("usb:/WIIFLOW PROFILES", 0777);
	mkdir(usbSavesRoot, 0777);
	snprintf(ps1, sizeof(ps1), "%s/PS1", usbSavesRoot);
	mkdir(ps1, 0777);
	mkdir(saveDir_libfat_USB.name, 0777);
	mkdir(saveStatesDir_libfat_USB.name, 0777);
}

/* root: wfctl_saves_root(). Before anything is saved or loaded */
void fileBrowser_libfat_setSavesRoot(const char* root){
	snprintf(usbSavesRoot, sizeof(usbSavesRoot), "usb:%s", root);
	snprintf(saveDir_libfat_USB.name, sizeof(saveDir_libfat_USB.name), "%s/PS1/saves", usbSavesRoot);
	snprintf(saveStatesDir_libfat_USB.name, sizeof(saveStatesDir_libfat_USB.name), "%s/PS1/savestates", usbSavesRoot);
}

int fileBrowser_libfat_init(fileBrowser_file* f){

	if(!rThreadCreated) InitRemovalThread();
#ifdef HW_RVL
  int res = 0;
  if(f->name[0] == 's') { //SD
	if(!sdMounted) { //if there's nothing currently mounted
	  pauseRemovalThread();
	  if(sdNeedsUnmount) {
		fatUnmount("sd");
		if(sdNeedsUnmount==FRONTSD)
		  frontsd->shutdown();
		else if(sdNeedsUnmount==CARD_A)
		  carda->shutdown();
		else if(sdNeedsUnmount==CARD_B)
		  cardb->shutdown();
		sdNeedsUnmount = 0;
      }
		if(fatMountSimple ("sd", frontsd)) {
		  sdMounted = FRONTSD;
		  res = 1;
		}
		else if(fatMountSimple ("sd", carda)) {
		  sdMounted = CARD_A;
		  res = 1;
	  }
	  else if(fatMountSimple ("sd", cardb)) {
		  sdMounted = CARD_B;
		  res = 1;
	  }
	  continueRemovalThread();
	  return res;
	  }
	  else
		return 1;
	}
	else if(f->name[0] == 'u') {
	if(!usbMounted) {
		pauseRemovalThread();
		if(usbNeedsUnmount) {
		  fatUnmount("usb");
		  usb->shutdown();
		  usbNeedsUnmount=0;
	  }
		// a drive the loader just used can take a moment to answer again. A small cache (2 pages
		// of 16 sectors, 16 KB, not libfat's default 128 KB): the heap is MEM1 only
		// (MALLOC_MEM2 = 0) and has ~260 KB to spare once a game is loaded; the default cache
		// left too little and games froze after the BIOS.
		for(int tries = 0; tries < 12 && !usbMounted; tries++) {
		  if(fatMount ("usb", usb, 0, 2, 16))
			usbMounted = 1;
		  else
			usleep(250000);
		}
	  continueRemovalThread();
	  if(usbMounted)
		makeUsbFolders();
	  return usbMounted;
	}
	else
	  return 1;
  }
  return res;
#else
  if(!sdMounted) { //GC has only SD
	int res = 0;

	if(sdNeedsUnmount) fatUnmount("sd");
	switch(sdNeedsUnmount){  //unmount previous devices
	  case CARD_A:
		carda->shutdown();
		break;
	  case CARD_B:
		cardb->shutdown();
		break;
	}
	if(carda->startup()) {
		res |= fatMountSimple ("sd", carda);
		if(res)
		sdMounted = CARD_A;
	}
	if(!res && cardb->startup()) {
		res |= fatMountSimple ("sd", cardb);
		if(res)
		sdMounted = CARD_B;
	}

	return res;
  }
  return 1; //we're always ok
#endif
}

int fileBrowser_libfat_deinit(fileBrowser_file* f){
  //we can't support multiple device re-insertion
  //because there's no device removed callbacks
	return 0;
}


/* Special for ISO,CDDA,SUB file reading only
 * - Holds the same fat file handle to avoid fopen/fclose
 * - Modified to keep 3 file handles open at once,
 *   type is determined via attr value.
 */
#define FILE_BROWSER_MAX_FILE_PTRS 3
static FILE* fd[FILE_BROWSER_MAX_FILE_PTRS];

int fileBrowser_libfatROM_deinit(fileBrowser_file* f){
	if(!f || f->attr >= FILE_BROWSER_MAX_FILE_PTRS)
		return FILE_BROWSER_ERROR;
	if(stop) {   //the removal thread only runs in the menu
		pauseRemovalThread();
	}

	if(fd[f->attr]) {
		fclose(fd[f->attr]);
	}

	fd[f->attr] = NULL;
	if(stop) {
		continueRemovalThread();
	}
	return 0;
}

int fileBrowser_libfatROM_readFile(fileBrowser_file* file, void* buffer, unsigned int length){
	if(!file || file->attr >= FILE_BROWSER_MAX_FILE_PTRS)
		return FILE_BROWSER_ERROR;
  if(stop) {   //do this only in the menu
	pauseRemovalThread();
  }
	if(!fd[file->attr]) fd[file->attr] = fopen( file->name, "rb");
	if(!fd[file->attr]) {
		if(stop) continueRemovalThread();
		return FILE_BROWSER_ERROR;
	}

	int bytes_read = FILE_BROWSER_ERROR;
	if(fseeko(fd[file->attr], (off_t)file->offset, SEEK_SET) == 0) {
		bytes_read = fread(buffer, 1, length, fd[file->attr]);
		if(bytes_read > 0) {
		file->offset += bytes_read;
		}
	}

	if(stop)
	  continueRemovalThread();
	return bytes_read;
}
