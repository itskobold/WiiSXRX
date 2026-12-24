/*  Pcsx - Pc Psx Emulator
 *  Copyright (C) 1999-2002  Pcsx Team
 *  Copyright (C) 2009-2010  WiiSX Team
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA
 */

#include <gccore.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <unistd.h>
#include <sys/stat.h>
#include <stdarg.h>
#include <errno.h>

#include <time.h>
#include <fat.h>
#include <aesndlib.h>
#include <sys/iosupport.h>

#ifdef DEBUGON
# include <debug.h>
#endif

#include "../psxcommon.h"
#include "wiiSXconfig.h"
#ifdef HW_RVL
#include <wiiuse/wpad.h>
#include <wupc/wupc.h>
#include <wiidrc/wiidrc.h>
#endif
#include "menu/MenuContext.h"

extern u32 __di_check_ahbprot(void);

extern "C" {
#include "DEBUG.h"
#include "fileBrowser/fileBrowser.h"
#include "fileBrowser/fileBrowser-libfat.h"
#include "fileBrowser/fileBrowser-DVD.h"
#include "fileBrowser/fileBrowser-CARD.h"
#include "fileBrowser/fileBrowser-SMB.h"
#include "gc_input/controller.h"
}
#include "wfctl.h"


#ifdef WII
unsigned int MALLOC_MEM2 = 0;
extern "C" {
#include <di/di.h>
}
#endif //WII

#ifdef HW_RVL
#include "MEM2.h"
/* The memory cards, the font and the XA ring live at fixed MEM2 addresses (MEM2.h).
 * Take that range out of libogc's MEM2 arena before anything can allocate
 * from it, so no allocation can overlap the memory card images. Runs before
 * the C++ static constructors (the font is set up in one). */
__attribute__((constructor(101))) static void reserveMEM2Layout(void)
{
	u32 lo = (u32)SYS_GetArena2Lo();
	if (lo < (u32)XARING_HI)
		SYS_SetArena2Lo((void*)XARING_HI);
}
#endif

/* function prototypes */
extern "C" {
int SysInit();
void SysReset();
void SysClose();
void SysPrintf(const char *fmt, ...);
void *SysLoadLibrary(char *lib);
void *SysLoadSym(void *lib, char *sym);
char *SysLibError();
void SysCloseLibrary(void *lib);
void SysUpdate();
void SysRunGui();
void SysMessage(char *fmt, ...);
void LidInterrupt();
void check_menu_buttons(void);
}

unsigned int* xfb[2] = { NULL, NULL };	/*** Framebuffers ***/
int whichfb = 0;        /*** Frame buffer toggle ***/
GXRModeObj *vmode;				/*** Graphics Mode Object ***/
#define DEFAULT_FIFO_SIZE ( 256 * 1024 )
BOOL hasLoadedISO = FALSE;
fileBrowser_file isoFile;  //the ISO file
// what loadISO/loadISOSwap were given (the cue sheet); isoFile becomes the
// image file the CD plugin is reading, one of several for a multi-file disc
fileBrowser_file loadedDisc;
// While a disc loads, what gets printed is kept, so a failed load can say why
char loadLog[320];
static int loadCapture;
fileBrowser_file cddaFile; //the CDDA file
fileBrowser_file subFile;  //the SUB file
fileBrowser_file *biosFile = NULL;  //BIOS file

#if defined (CPU_LOG) || defined(DMA_LOG) || defined(CDR_LOG) || defined(HW_LOG) || \
	defined(BIOS_LOG) || defined(GTE_LOG) || defined(PAD_LOG)
FILE *emuLog;
#endif

PcsxConfig Config;
char dynacore;
char biosDevice;
char LoadCdBios=BOOTTHRUBIOS_YES;
char frameLimit;
char frameSkip;
extern char audioEnabled;
char volume;
char showFPSonScreen;
char printToScreen;
char menuActive;
char saveEnabled;
char creditsScrolling;
// written from the retrace/power callbacks, read by the emulation loop
volatile char padNeedScan=1;
volatile char wpadNeedScan=1;
volatile char wupcNeedScan=1;
volatile char wiidrcNeedScan=1;
volatile char shutdown = 0;
char nativeSaveDevice;
char saveStateDevice;
char autoSave;
signed char autoSaveLoaded = NATIVESAVEDEVICE_NONE;
char screenMode = 0;
char videoMode = 0;
char fileSortMode = 1;
char padAutoAssign;
char padType[2];
char padAssign[2];
char rumbleEnabled;
char loadButtonSlot;
char controllerType;
char numMultitaps;

#define CONFIG_STRING_TYPE 0
#define CONFIG_STRING_SIZE 256
char smbUserName[CONFIG_STRING_SIZE];
char smbPassWord[CONFIG_STRING_SIZE];
char smbShareName[CONFIG_STRING_SIZE];
char smbIpAddr[CONFIG_STRING_SIZE];

volatile int stop = 0;

// Dithering menu choice as saved in settingsRX.cfg (the option table holds
// chars); it is copied to the soft GPU's iUseDither
char ditherMode = USEDITHER_DEFAULT;

static struct {
	const char* key;
	// For integral options this is a pointer to a char
	// for string values, this is a pointer to a 256-byte string
	// thus, assigning a string value to an integral type will cause overflow
	char* value;
	char  min, max;
} OPTIONS[] =
{ { "Audio", &audioEnabled, AUDIO_DISABLE, AUDIO_ENABLE },
  { "Volume", &volume, VOLUME_LOUDEST, VOLUME_LOW },
  { "FPS", &showFPSonScreen, FPS_HIDE, FPS_SHOW },
//  { "Debug", &printToScreen, DEBUG_HIDE, DEBUG_SHOW },
  { "ScreenMode", &screenMode, SCREENMODE_4x3, SCREENMODE_16x9_PILLARBOX },
  { "VideoMode", &videoMode, VIDEOMODE_AUTO, VIDEOMODE_PROGRESSIVE },
  { "FileSortMode", &fileSortMode, FILESORT_DIRS_MIXED, FILESORT_DIRS_FIRST },
  { "Core", &dynacore, DYNACORE_DYNAREC, DYNACORE_INTERPRETER },
  { "NativeDevice", &nativeSaveDevice, NATIVESAVEDEVICE_SD, NATIVESAVEDEVICE_CARDB },
  { "StatesDevice", &saveStateDevice, SAVESTATEDEVICE_SD, SAVESTATEDEVICE_USB },
  { "AutoSave", &autoSave, AUTOSAVE_DISABLE, AUTOSAVE_ENABLE },
  { "BiosDevice", &biosDevice, BIOSDEVICE_HLE, BIOSDEVICE_USB },
  { "BootThruBios", &LoadCdBios, BOOTTHRUBIOS_NO, BOOTTHRUBIOS_YES },
  { "LimitFrames", &frameLimit, FRAMELIMIT_NONE, FRAMELIMIT_AUTO },
  { "SkipFrames", &frameSkip, FRAMESKIP_DISABLE, FRAMESKIP_ENABLE },
  { "Dithering", &ditherMode, USEDITHER_NONE, USEDITHER_ALWAYS },
  { "PadAutoAssign", &padAutoAssign, PADAUTOASSIGN_MANUAL, PADAUTOASSIGN_AUTOMATIC },
  { "PadType1", &padType[0], PADTYPE_NONE, PADTYPE_WII },
  { "PadType2", &padType[1], PADTYPE_NONE, PADTYPE_WII },
  { "PadAssign1", &padAssign[0], PADASSIGN_INPUT0, PADASSIGN_INPUT3 },
  { "PadAssign2", &padAssign[1], PADASSIGN_INPUT0, PADASSIGN_INPUT3 },
  { "RumbleEnabled", &rumbleEnabled, RUMBLE_DISABLE, RUMBLE_ENABLE },
  { "LoadButtonSlot", &loadButtonSlot, LOADBUTTON_SLOT0, LOADBUTTON_DEFAULT },
  { "ControllerType", &controllerType, CONTROLLERTYPE_STANDARD, CONTROLLERTYPE_ANALOG },
//  { "NumberMultitaps", &numMultitaps, MULTITAPS_NONE, MULTITAPS_TWO },
  { "smbusername", smbUserName, CONFIG_STRING_TYPE, CONFIG_STRING_TYPE },
  { "smbpassword", smbPassWord, CONFIG_STRING_TYPE, CONFIG_STRING_TYPE },
  { "smbsharename", smbShareName, CONFIG_STRING_TYPE, CONFIG_STRING_TYPE },
  { "smbipaddr", smbIpAddr, CONFIG_STRING_TYPE, CONFIG_STRING_TYPE }
};
void handleConfigPair(char* kv);
void readConfig(FILE* f);
extern bool Autoboot;	// started with a game (below)
void writeConfig(FILE* f);
int checkBiosExists(int testDevice);

void loadSettings(int argc, char *argv[])
{
	// Default Settings
	audioEnabled     = 1; // Audio
	volume           = VOLUME_MEDIUM;
	showFPSonScreen  = 0; // Don't show FPS on Screen
	printToScreen    = 1; // Show DEBUG text on screen
	printToSD        = 0; // Disable SD logging
	frameLimit		 = 1; // Auto limit FPS
	frameSkip		 = 0; // Disable frame skipping
	ditherMode		 = USEDITHER_DEFAULT; // Default dithering
	saveEnabled      = 0; // Don't save game
	nativeSaveDevice = 0; // SD
	saveStateDevice	 = 0; // SD
	autoSave         = 1; // Auto Save Game
	creditsScrolling = 0; // Normal menu for now
	dynacore         = 0; // Dynarec
	screenMode		 = 0; // Stretch FB horizontally
	videoMode		 = VIDEOMODE_AUTO;
	fileSortMode	 = FILESORT_DIRS_FIRST;
	padAutoAssign	 = PADAUTOASSIGN_AUTOMATIC;
	padType[0]		 = PADTYPE_NONE;
	padType[1]		 = PADTYPE_NONE;
	padAssign[0]	 = PADASSIGN_INPUT0;
	padAssign[1]	 = PADASSIGN_INPUT1;
	rumbleEnabled	 = RUMBLE_ENABLE;
	loadButtonSlot	 = LOADBUTTON_DEFAULT;
	controllerType	 = CONTROLLERTYPE_STANDARD;
	numMultitaps	 = MULTITAPS_NONE;
	menuActive = 1;

	//PCSX-specific defaults
	memset(&Config, 0, sizeof(PcsxConfig));
	Config.Cpu=dynacore;		//Dynarec core
	strcpy(Config.Net,"Disabled");
	Config.PsxOut = 1;
	Config.HLE = 1;
	Config.Xa = 0;  //XA enabled
	Config.Cdda = CDDA_ENABLE; //CD audio tracks play
	iVolume = volume; //Volume="medium" in PEOPSspu
	Config.PsxAuto = 1; //Autodetect
	LoadCdBios = BOOTTHRUBIOS_YES; // show the BIOS boot screen (needs a real BIOS)

	//config stuff
	int (*configFile_init)(fileBrowser_file*) = fileBrowser_libfat_init;
#ifdef HW_RVL
	if(argc && argv[0][0] == 'u') {  //assume USB
		fileBrowser_file* configFile_file = &saveDir_libfat_USB;
		if(configFile_init(configFile_file)) {                //only if device initialized ok
			FILE* f = fopen( "usb:/wiisxrx/settingsRX.cfg", "r" );  //attempt to open file
			if(f) {        //open ok, read it
				readConfig(f);
				fclose(f);
			}
			f = fopen( "usb:/wiisxrx/controlG.cfg", "rb" );  //attempt to open file
			if(f) {
				load_configurations(f, &controller_GC);					//read in GC controller mappings
				fclose(f);
			}
#ifdef HW_RVL
			f = fopen( "usb:/wiisxrx/controlC.cfg", "rb" );  //attempt to open file
			if(f) {
				load_configurations(f, &controller_Classic);			//read in Classic controller mappings
				fclose(f);
			}
			f = fopen( "usb:/wiisxrx/controlN.cfg", "rb" );  //attempt to open file
			if(f) {
				load_configurations(f, &controller_WiimoteNunchuk);		//read in WM+NC controller mappings
				fclose(f);
			}
			f = fopen( "usb:/wiisxrx/controlW.cfg", "rb" );  //attempt to open file
			if(f) {
				load_configurations(f, &controller_Wiimote);			//read in Wiimote controller mappings
				fclose(f);
			}
			f = fopen("usb:/wiisxrx/controlP.cfg", "rb");  //attempt to open file
			if (f) {
				load_configurations(f, &controller_WiiUPro);			//read in Wii U Pro controller mappings
				fclose(f);
			}
			f = fopen("usb:/wiisxrx/controlD.cfg", "rb");  //attempt to open file
			if (f) {
				load_configurations(f, &controller_WiiUGamepad);		//read in Wii U Gamepad controller mappings
				fclose(f);
			}
#endif //HW_RVL
		}
	}
	else /*if((argv[0][0]=='s') || (argv[0][0]=='/'))*/
#endif //HW_RVL
	{ //assume SD
		fileBrowser_file* configFile_file = &saveDir_libfat_Default;
		if(configFile_init(configFile_file)) {                //only if device initialized ok
			FILE* f = fopen( "sd:/wiisxrx/settingsRX.cfg", "r" );  //attempt to open file
			if(f) {        //open ok, read it
				readConfig(f);
				fclose(f);
			}
			f = fopen( "sd:/wiisxrx/controlG.cfg", "rb" );  //attempt to open file
			if(f) {
				load_configurations(f, &controller_GC);					//read in GC controller mappings
				fclose(f);
			}
#ifdef HW_RVL
			f = fopen( "sd:/wiisxrx/controlC.cfg", "rb" );  //attempt to open file
			if(f) {
				load_configurations(f, &controller_Classic);			//read in Classic controller mappings
				fclose(f);
			}
			f = fopen( "sd:/wiisxrx/controlN.cfg", "rb" );  //attempt to open file
			if(f) {
				load_configurations(f, &controller_WiimoteNunchuk);		//read in WM+NC controller mappings
				fclose(f);
			}
			f = fopen( "sd:/wiisxrx/controlW.cfg", "rb" );  //attempt to open file
			if(f) {
				load_configurations(f, &controller_Wiimote);			//read in Wiimote controller mappings
				fclose(f);
			}
			f = fopen("sd:/wiisxrx/controlP.cfg", "rb");  //attempt to open file
			if (f) {
				load_configurations(f, &controller_WiiUPro);			//read in Wii U Pro controller mappings
				fclose(f);
			}
			f = fopen("sd:/wiisxrx/controlD.cfg", "rb");  //attempt to open file
			if (f) {
				load_configurations(f, &controller_WiiUGamepad);		//read in Wii U Gamepad controller mappings
				fclose(f);
			}
#endif //HW_RVL
		}
	}
	// Load Button Slot "Last used" (the default): the mappings in use when it last ran
	if(loadButtonSlot == LOADBUTTON_DEFAULT)
		load_controls_in_use(argc && argv[0][0] == 'u');
#ifdef HW_RVL
	// Handle options passed in through arguments
	int i;
	for(i=1; i<argc; ++i){
		if(!wfctl_is_arg(argv[i])) // (handleConfigPair cuts it at the ':')
			handleConfigPair(argv[i]);
	}
	// WiiFlow's mappings for this game, if it passed them
	load_game_controls(argc, argv);
	// Started by a loader (WiiFlow) with a game: saves and save states go to the USB drive, kept
	// with the console's other saves. It is mounted when the game loads (fileBrowser_libfat_init),
	// not here: mounted this early, building the menu crashed.
	if(Autoboot) {
		nativeSaveDevice = NATIVESAVEDEVICE_USB;
		saveStateDevice = SAVESTATEDEVICE_USB;
	}
#endif
	iUseDither = ditherMode;

	//Test for Bios file
	if(biosDevice != BIOSDEVICE_HLE)
		if(checkBiosExists((int)biosDevice) == FILE_BROWSER_ERROR_NO_FILE)
			biosDevice = BIOSDEVICE_HLE;

	//Synch settings with Config
	Config.Cpu=dynacore;
	iVolume = volume;
}

// Count of video retraces, for the frame limiter (PeopsSoftGPU/fps.c)
extern "C" { volatile unsigned int viRetraceCount = 0; }

void ScanPADSandReset(u32 dummy) 
{
	viRetraceCount++;
//	PAD_ScanPads();
	padNeedScan = wpadNeedScan = wupcNeedScan = wiidrcNeedScan = 1;
	if(!((*(volatile u32*)0xCC003000)>>16))
		stop = 1;
}

#ifdef HW_RVL
void ShutdownWii() 
{
	shutdown = 1;
	stop = 1;
}
#endif

void video_mode_init(GXRModeObj *videomode,unsigned int *fb1, unsigned int *fb2)
{
	vmode = videomode;
	xfb[0] = fb1;
	xfb[1] = fb2;
}

// Plugin structure
extern "C" {
#include "GamecubePlugins.h"
PluginTable plugins[] =
	{ PLUGIN_SLOT_0,
	  PLUGIN_SLOT_1,
	  PLUGIN_SLOT_2,
	  PLUGIN_SLOT_3,
	  PLUGIN_SLOT_4,
	  PLUGIN_SLOT_5,
	  PLUGIN_SLOT_6,
	  PLUGIN_SLOT_7 };
}

/****************************************************************************
 * IOS Check
 ***************************************************************************/
#ifdef HW_RVL
bool SupportedIOS(u32 ios)
{
        if(ios == 58 || ios == 61)
                return true;

        return false;
}

bool SaneIOS(u32 ios)
{
        bool res = false;
        u32 num_titles=0;
        u32 tmd_size;

        if(ios > 200)
                return false;

        if (ES_GetNumTitles(&num_titles) < 0)
                return false;

        if(num_titles < 1) 
                return false;

        u64 *titles = (u64 *)memalign(32, num_titles * sizeof(u64) + 32);
        
        if(!titles)
                return false;

        if (ES_GetTitles(titles, num_titles) < 0)
        {
                free(titles);
                return false;
        }
        
        u32 *tmdbuffer = (u32 *)memalign(32, MAX_SIGNED_TMD_SIZE);

        if(!tmdbuffer)
        {
                free(titles);
                return false;
        }

        for(u32 n=0; n < num_titles; n++)
        {
                if((titles[n] & 0xFFFFFFFF) != ios) 
                        continue;

                if (ES_GetStoredTMDSize(titles[n], &tmd_size) < 0)
                        break;

                if (tmd_size > 4096)
                        break;

                if (ES_GetStoredTMD(titles[n], (signed_blob *)tmdbuffer, tmd_size) < 0)
                        break;

                if (tmdbuffer[1] || tmdbuffer[2])
                {
                        res = true;
                        break;
                }
        }
        free(tmdbuffer);
    free(titles);
        return res;
}
#endif

bool Autoboot;
char AutobootROM[1024];
char AutobootPath[1024];

int main(int argc, char *argv[]) 
{
	/* INITIALIZE */
#ifdef HW_RVL
	fileBrowser_libfat_setSavesRoot(wfctl_saves_root(argc, argv));
	if(argc > 2 && argv[1] != NULL && argv[2] != NULL)
	{
		Autoboot = true;
		strncpy(AutobootPath, argv[1], sizeof(AutobootPath) - 1);
		strncpy(AutobootROM, argv[2], sizeof(AutobootROM) - 1);
		AutobootPath[sizeof(AutobootPath) - 1] = '\0';
		AutobootROM[sizeof(AutobootROM) - 1] = '\0';
	}
	else
	{
		Autoboot = false;
		memset(AutobootPath, 0, sizeof(AutobootPath));
		memset(AutobootROM, 0, sizeof(AutobootROM));
	}
        L2Enhance();
        
        u32 ios = IOS_GetVersion();

        if(!SupportedIOS(ios))
        {
                s32 preferred = IOS_GetPreferredVersion();

                if(SupportedIOS(preferred))
                        IOS_ReloadIOS(preferred);
        }

	#endif

	// bring up the controller libraries before anything asks them about
	// connected pads, then auto assign with the settings loaded
	PAD_Init();
#ifdef HW_RVL
	CONF_Init();       // read-only access to the system settings, needed by WUPC
	WUPC_Init();
	WiiDRC_Init();
	WPAD_Init();
#endif

	init_controller_ts(); // the default mappings: loadSettings reads the saved ones over them
	loadSettings(argc, argv);

	control_info_init(); //Perform controller auto assignment at least once at startup.
	MenuContext *menu = new MenuContext(vmode);
	VIDEO_SetPostRetraceCallback (ScanPADSandReset);

#ifndef WII
	DVD_Init();
#endif

#ifdef DEBUGON
	//DEBUG_Init(GDBSTUB_DEVICE_TCP,GDBSTUB_DEF_TCPPORT); //Default port is 2828
	DEBUG_Init(GDBSTUB_DEVICE_USB, 1);
	_break();
#endif

	// Start up AESND (inited here because its used in SPU and CD)
	AESND_Init();

#ifdef HW_RVL
	// Initialize the network if the user has specified something in their SMB settings
	if(strlen(&smbShareName[0]) && strlen(&smbIpAddr[0])) {
	  init_network_thread();
  }
#endif

	if(Autoboot)
	{
		menu->Autoboot();
		Autoboot = false;
	}

	while (menu->isRunning()) {}

	// Shut down AESND
	AESND_Reset();

	delete menu;

	return 0;
}

// loadISO loads an ISO file as current media to read from.
int loadISOSwap(fileBrowser_file* file) {
	fileBrowser_file oldIso;

	// close the current image first, keeping what it was opened from in
	// case the new one can't be opened
	memcpy(&oldIso, loadedDisc.name[0] ? &loadedDisc : &isoFile, sizeof(fileBrowser_file));
	CDR_close();

	// Refresh file pointers
	memset(&isoFile, 0, sizeof(fileBrowser_file));
	memset(&cddaFile, 0, sizeof(fileBrowser_file));
	memset(&subFile, 0, sizeof(fileBrowser_file));
	
	memcpy(&isoFile, file, sizeof(fileBrowser_file) );
	
	if(CDR_open() < 0) {
		memcpy(&isoFile, &oldIso, sizeof(fileBrowser_file));
		CDR_open();
		return -1;
	}
	memcpy(&loadedDisc, file, sizeof(fileBrowser_file));
	CheckCdrom();
	// The running game must see a disc change, not a reboot: open and close
	// the lid instead of loading the new disc's executable (LoadCdrom would
	// overwrite guest RAM and the CPU state)
	cdOpenCase = 0;    // new disc in, lid closed again
	LidInterrupt();    // report "shell was opened" to the game
	return 0;
}


// loadISO loads an ISO, resets the system and loads the save.
int loadISO(fileBrowser_file* file) 
{
	// close the running game before its file descriptors are replaced
	if(hasLoadedISO) {
		SysClose();	
		hasLoadedISO = FALSE;
	}
	autoSaveLoaded = NATIVESAVEDEVICE_NONE;

	// Refresh file pointers
	memset(&isoFile, 0, sizeof(fileBrowser_file));
	memset(&cddaFile, 0, sizeof(fileBrowser_file));
	memset(&subFile, 0, sizeof(fileBrowser_file));
	
	memcpy(&isoFile, file, sizeof(fileBrowser_file) );
	
	memset(&loadedDisc, 0, sizeof(fileBrowser_file));
	loadLog[0] = '\0';
	loadCapture = 1;
	if(SysInit() < 0) {
		loadCapture = 0;
		return -1;
	}
	memcpy(&loadedDisc, file, sizeof(fileBrowser_file));
	hasLoadedISO = TRUE;
	SysReset();
	
	char *tempStr = &file->name[0];
	if((strstr(tempStr,".EXE")!=NULL) || (strstr(tempStr,".exe")!=NULL)) {
		Load(file);
	}
	else {
		if(IsCdromImage() < 0) {
			// not a disc image: report it instead of booting into a hang
			SysPrintf("No PlayStation data at sector 16\n");
			loadCapture = 0;
			SysClose();
			hasLoadedISO = FALSE;
			return -1;
		}
		CheckCdrom();
		LoadCdrom();
	}
	loadCapture = 0;
	
	if(autoSave==AUTOSAVE_ENABLE) {
		switch (nativeSaveDevice)
		{
		case NATIVESAVEDEVICE_SD:
		case NATIVESAVEDEVICE_USB:
			// Adjust saveFile pointers
			saveFile_dir = (nativeSaveDevice==NATIVESAVEDEVICE_SD) ? &saveDir_libfat_Default:&saveDir_libfat_USB;
			saveFile_readFile  = fileBrowser_libfat_readFile;
			saveFile_writeFile = fileBrowser_libfat_writeFile;
			saveFile_init      = fileBrowser_libfat_init;
			saveFile_deinit    = fileBrowser_libfat_deinit;
			break;
		case NATIVESAVEDEVICE_CARDA:
		case NATIVESAVEDEVICE_CARDB:
			// Adjust saveFile pointers
			saveFile_dir       = (nativeSaveDevice==NATIVESAVEDEVICE_CARDA) ? &saveDir_CARD_SlotA:&saveDir_CARD_SlotB;
			saveFile_readFile  = fileBrowser_CARD_readFile;
			saveFile_writeFile = fileBrowser_CARD_writeFile;
			saveFile_init      = fileBrowser_CARD_init;
			saveFile_deinit    = fileBrowser_CARD_deinit;
			break;
		}
		// Try loading everything
		int result = 0;
		saveFile_init(saveFile_dir);
		result += LoadMcd(1,saveFile_dir);
		result += LoadMcd(2,saveFile_dir);
		saveFile_deinit(saveFile_dir);
		
		switch (nativeSaveDevice)
		{
		case NATIVESAVEDEVICE_SD:
			if (result) autoSaveLoaded = NATIVESAVEDEVICE_SD;
			break;
		case NATIVESAVEDEVICE_USB:
			if (result) autoSaveLoaded = NATIVESAVEDEVICE_USB;
			break;
		case NATIVESAVEDEVICE_CARDA:
			if (result) autoSaveLoaded = NATIVESAVEDEVICE_CARDA;
			break;
		case NATIVESAVEDEVICE_CARDB:
			if (result) autoSaveLoaded = NATIVESAVEDEVICE_CARDB;
			break;
		}
	}	
	
	return 0;
}

void setOption(char* key, char* valuePointer){
	bool isString = valuePointer[0] == '"';
	char value = 0;
	
	if(isString) {
		char* p = valuePointer++;
		while(*++p != '"')
			if(*p == '\0') return;   // unterminated string: ignore the option
		*p = 0;
	} else
		value = atoi(valuePointer);
	
	for(unsigned int i=0; i<sizeof(OPTIONS)/sizeof(OPTIONS[0]); i++){
		if(!strcmp(OPTIONS[i].key, key)){
			if(isString) {
				if(OPTIONS[i].max == CONFIG_STRING_TYPE)
					strncpy(OPTIONS[i].value, valuePointer,
					        CONFIG_STRING_SIZE-1);
			} else if(value >= OPTIONS[i].min && value <= OPTIONS[i].max)
				*OPTIONS[i].value = value;
			break;
		}
	}
}

void handleConfigPair(char* kv){
	char* vs = kv;
	while(*vs != ' ' && *vs != '\t' && *vs != ':' && *vs != '=')
	{
		if(*vs == '\0') return;   // no "key = value": not a setting
		++vs;
	}
	*(vs++) = 0;
	while(*vs == ' ' || *vs == '\t' || *vs == ':' || *vs == '=')
			++vs;

	setOption(kv, vs);
}

void readConfig(FILE* f){
	char line[256];
	while(fgets(line, 256, f)){
		if(line[0] == '#') continue;
		handleConfigPair(line);
	}
}

void writeConfig(FILE* f){
	for(unsigned int i=0; i<sizeof(OPTIONS)/sizeof(OPTIONS[0]); ++i){
		if(OPTIONS[i].max == CONFIG_STRING_TYPE)
			fprintf(f, "%s = \"%s\"\n", OPTIONS[i].key, OPTIONS[i].value);
		else
			fprintf(f, "%s = %d\n", OPTIONS[i].key, *OPTIONS[i].value);
	}
}

extern "C" {
void GX_FinishFlip(void);

//System Functions
void go(void) {
	Config.PsxOut = 0;
	stop = 0;
	psxCpu->Execute();
	GX_FinishFlip();	// let the last frame reach the screen before the menu draws
}

int SysInit() {
#if defined (CPU_LOG) || defined(DMA_LOG) || defined(CDR_LOG) || defined(HW_LOG) || \
	defined(BIOS_LOG) || defined(GTE_LOG) || defined(PAD_LOG)
	emuLog = fopen("/PSXISOS/emu.log", "w");
#endif
	Config.Cpu = dynacore;  //cpu may have changed  
	if(psxInit() < 0 || LoadPlugins() < 0) {
		psxShutdown();
		ReleasePlugins();
		return -1;
	}
	if(OpenPlugins() < 0) {
		// undo the partial start so the next attempt starts clean
		ClosePlugins();
		ReleasePlugins();
		psxShutdown();
		return -1;
	}
  
	//Init biosFile pointers and stuff
	if(biosDevice != BIOSDEVICE_HLE) {
		biosFile_dir = (biosDevice == BIOSDEVICE_SD) ? &biosDir_libfat_Default : &biosDir_libfat_USB;
		biosFile_readFile  = fileBrowser_libfat_readFile;
		biosFile_open      = fileBrowser_libfat_open;
		biosFile_init      = fileBrowser_libfat_init;
		biosFile_deinit    = fileBrowser_libfat_deinit;
		if(biosFile) {
    		free(biosFile);
	 	}
		biosFile = (fileBrowser_file*)memalign(32,sizeof(fileBrowser_file));
		if(biosFile == NULL) {
			SysClose();
			return -1;
		}
		memcpy(biosFile,biosFile_dir,sizeof(fileBrowser_file));
		strncat(biosFile->name, "/SCPH1001.BIN",
		        sizeof(biosFile->name) - strlen(biosFile->name) - 1);
		biosFile_init(biosFile);  //initialize the bios device (it might not be the same as ISO device)
		Config.HLE = BIOS_USER_DEFINED;
	} else {
		Config.HLE = BIOS_HLE;
	}

	return 0;
}

void SysReset() {
	psxReset();
}

void SysStartCPU() {
	Config.PsxOut = 0;
	stop = 0;
	psxCpu->Execute();
	GX_FinishFlip();
}

void SysClose() 
{
	psxShutdown();
	ClosePlugins();
	ReleasePlugins();
#if defined (CPU_LOG) || defined(DMA_LOG) || defined(CDR_LOG) || defined(HW_LOG) || \
	defined(BIOS_LOG) || defined(GTE_LOG) || defined(PAD_LOG)
	if (emuLog != NULL) fclose(emuLog);
	emuLog = NULL;
#endif
	if(biosFile) {
		free(biosFile);
		biosFile = NULL;
	}
}

void SysPrintf(const char *fmt, ...) 
{
	if (loadCapture) {
		va_list cap;
		size_t used = strlen(loadLog);
		va_start(cap, fmt);
		if (used < sizeof(loadLog) - 1)
			vsnprintf(loadLog + used, sizeof(loadLog) - used, fmt, cap);
		va_end(cap);
	}
#ifdef PRINTGECKO
	va_list list;
	char msg[512];

	va_start(list, fmt);
	vsnprintf(msg, sizeof(msg), fmt, list);
	va_end(list);

	//if (Config.PsxOut) printf ("%s", msg);
	DEBUG_print(msg, DBG_USBGECKO);
#if defined (CPU_LOG) || defined(DMA_LOG) || defined(CDR_LOG) || defined(HW_LOG) || \
	defined(BIOS_LOG) || defined(GTE_LOG) || defined(PAD_LOG)
	if (emuLog != NULL) fprintf(emuLog, "%s", msg);
#endif
#endif
}

void *SysLoadLibrary(char *lib) 
{
	int i;
	// handles are index + 1, so the first plugin isn't NULL ("not found")
	for(i=0; i<NUM_PLUGINS; i++)
		if((plugins[i].lib != NULL) && (!strcmp(lib, plugins[i].lib)))
			return (void*)(i + 1);
	return NULL;
}

void *SysLoadSym(void *lib, char *sym) 
{
	int idx = (int)lib - 1;
	PluginTable* plugin;
	int i;
	if(idx < 0 || idx >= NUM_PLUGINS) return NULL;
	plugin = plugins + idx;
	for(i=0; i<plugin->numSyms; i++)
		if(plugin->syms[i].sym && !strcmp(sym, plugin->syms[i].sym))
			return plugin->syms[i].pntr;
	return NULL;
}

int framesdone = 0;
void SysUpdate() 
{
	framesdone++;
	check_menu_buttons();
#ifdef PROFILE
	refresh_stat();
#endif
}

void SysRunGui() {}
void SysMessage(char *fmt, ...) {}
void SysCloseLibrary(void *lib) {}
char *SysLibError() {	return NULL; }

} //extern "C"
