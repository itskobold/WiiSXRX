/************************************************************************

Copyright mooby 2002

CDRMooby2 Open.cpp
http://mooby.psxfanatics.com

  This file is protected by the GNU GPL which should be included with
  the source code distribution.

************************************************************************/

#include <iostream>
#include <string>

#include "CDInterface.hpp"
#include "defines.h"

#include "externs.h"
#include <stdlib.h>

extern "C" {
#include "../DEBUG.h"
#include "../fileBrowser/fileBrowser.h"
#include "../fileBrowser/fileBrowser-libfat.h"
#include "../fileBrowser/fileBrowser-DVD.h"
#include "../fileBrowser/fileBrowser-CARD.h"
extern fileBrowser_file isoFile; 
}

using namespace std;

extern CDInterface* theCD;
extern int rc;
extern TDTNFormat tdtnformat;
extern EMUMode mode;

int CD_Wait(void)
{
   return FPSE_OK;
}

void closeIt(void)
{
   if (theCD)
   {
      delete theCD;
      theCD = NULL;
   }
}

long CALLBACK Mooby2CDRclose(void)
{
   closeIt();
   return 0;
}

void CD_Close(void)
{
   closeIt();
}

void openIt(void)
{
   if (theCD)
      Mooby2CDRclose();
/*
   std::string theFile;
   if (prefs.prefsMap[autorunString] == std::string())
   {
      char * returned;
      theFile = isoFile->name;
   }
   else
   {
      theFile = prefs.prefsMap[autorunString];
   }
   prefs.prefsMap[lastrunString] = theFile;
   prefs.write();*/
   theCD = new CDInterface();
   try {
	   theCD->open(&isoFile.name[0]);
   } catch(Exception& e) {
	   closeIt();
	   moobyMessage(e.text());
	   throw;
   } catch(std::exception& e) {
	   closeIt();
	   moobyMessage(e.what());
	   Exception ex(e.what());
	   THROW(ex);
   } catch(...) {
	   closeIt();
	   Exception ex("Unknown error opening the disc image");
	   THROW(ex);
   }
}

// psemu open call - call open
long CALLBACK Mooby2CDRopen(void)
{
   mode = psemu;
   try {
	   openIt();
   } catch(...) {
	   return PSE_CDR_ERR;
   }
   return PSE_CDR_ERR_SUCCESS;
}

int CD_Open(unsigned int* par)
{
   mode = fpse;
   try {
	   openIt();
   } catch(...) {
	   return FPSE_ERR;
   }
   return FPSE_OK;
}

long CALLBACK Mooby2CDRshutdown(void)
{
   return Mooby2CDRclose();
}

/* None of the entry points below may let an exception escape into the C
   code that calls them, and all of them have to cope with no disc open. */

long CALLBACK Mooby2CDRplay(unsigned char * sector)
{  
   if (!theCD) return -1;
   try {
      return theCD->playTrack(CDTime(sector, msfint));
   } catch(...) {
      return -1;
   }
}

int CD_Play(unsigned char * sector)
{
   return Mooby2CDRplay(sector);
}

// reads the raw audio sector at m:s:f (absolute time, not BCD) into buffer,
// which holds 2352 bytes of 16-bit little endian stereo samples
long CALLBACK Mooby2CDRreadCDDA(unsigned char m, unsigned char s,
                                unsigned char f, unsigned char *buffer)
{
   if (!theCD || !buffer) return -1;
   try {
      return theCD->readCDDA(CDTime(m, s, f), buffer) ? 0 : -1;
   } catch(...) {
      return -1;
   }
}

long CALLBACK Mooby2CDRstop(void)
{
   if (!theCD) return -1;
   try {
      return theCD->stopTrack();
   } catch(...) {
      return -1;
   }
}

int CD_Stop(void)
{
   return Mooby2CDRstop();
}

long CALLBACK Mooby2CDRgetStatus(struct CdrStat *stat) 
{
   if (!theCD) return -1;
   try {
   if (theCD->isPlaying())
   {
      stat->Type = 0x02;
      stat->Status = 0x80;
   }
   else
   {
      stat->Type = 0x01;
      stat->Status = 0x20;
   }
   MSFTime now = theCD->readTime().getMSF();
   stat->Time[0] = intToBCD(now.m());
   stat->Time[1] = intToBCD(now.s());
   stat->Time[2] = intToBCD(now.f());
   } catch(...) {
      return -1;
   }
   return 0;
}

char CALLBACK Mooby2CDRgetDriveLetter(void)
{
   return 0;
}


long CALLBACK Mooby2CDRinit(void)
{
   theCD=NULL;
   return 0;
}

long CALLBACK Mooby2CDRgetTN(unsigned char *buffer)
{
   if (!theCD) return -1;
   buffer[0] = 1;
   if (tdtnformat == fsmint)
      buffer[1] = (char)theCD->getNumTracks();
   else
      buffer[1] = intToBCD((char)theCD->getNumTracks());
   return 0;
}

int CD_GetTN(char* buffer)
{
   if (!theCD) return FPSE_ERR;
   buffer[1] = 1;
   buffer[2] = (char)theCD->getNumTracks();
   return FPSE_OK;
}

unsigned char * CALLBACK Mooby2CDRgetBufferSub(void)
{
   if (!theCD) return NULL;
   return theCD->readSubchannelPointer();
}

unsigned char* CD_GetSeek(void)
{
   if (!theCD) return NULL;
   unsigned char *p = theCD->readSubchannelPointer();
   return p ? p + 12 : NULL;
}

long CALLBACK Mooby2CDRgetTD(unsigned char track, unsigned char *buffer)
{
   if (!theCD) return -1;
   try {
      if (tdtnformat == fsmint)
         memcpy(buffer, theCD->getTrackInfo(track).trackStart.getMSFbuf(tdtnformat), 3);
      else
         memcpy(buffer, theCD->getTrackInfo(BCDToInt(track)).trackStart.getMSFbuf(tdtnformat), 3);
   } catch(...) {
      return -1;
   }
   return 0;
}

int CD_GetTD(char* result, int track)
{
   if (!theCD) return FPSE_ERR;
   try {
      MSFTime now = theCD->getTrackInfo(BCDToInt(track)).trackStart.getMSF();
      result[1] = now.m();
      result[2] = now.s();
   } catch(...) {
      return FPSE_ERR;
   }

   return FPSE_OK;
}

long CALLBACK Mooby2CDRreadTrack(unsigned char *time)
{
   if (!theCD) return -1;
   try {
      CDTime now(time, msfbcd);
      theCD->moveDataPointer(now);
   } catch(...) {
      return -1;
   }
   return 0;
}

unsigned char* CD_Read(unsigned char* time)
{
   if (!theCD) return NULL;
   try {
      CDTime now(time, msfint);
      theCD->moveDataPointer(now);
   } catch(...) {
      return NULL;
   }
   unsigned char *p = theCD->readDataPointer();
   return p ? p + 12 : NULL;
}

unsigned char * CALLBACK Mooby2CDRgetBuffer(void)
{
   if (!theCD) return NULL;
   unsigned char *p = theCD->readDataPointer();
   return p ? p + 12 : NULL;
}
