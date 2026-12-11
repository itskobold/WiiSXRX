/************************************************************************

Copyright mooby 2002

CDRMooby2 SubchannelData.cpp
http://mooby.psxfanatics.com

  This file is protected by the GNU GPL which should be included with
  the source code distribution.

************************************************************************/

#include "SubchannelData.hpp"
#include <memory>
#include <string.h>

extern "C" {
#include "../fileBrowser/fileBrowser.h"
#include "../fileBrowser/fileBrowser-libfat.h"
#include "../fileBrowser/fileBrowser-DVD.h"
#include "../fileBrowser/fileBrowser-CARD.h"
extern fileBrowser_file subFile;
};

using namespace std;

#include <fstream>

// copies a path into a fileBrowser_file, refusing names that don't fit
static bool setFileName(fileBrowser_file& f, const std::string& name)
{
   memset(&f, 0, sizeof(fileBrowser_file));
   if (name.size() >= sizeof(f.name))
      return false;
   strncpy(&f.name[0], name.c_str(), sizeof(f.name) - 1);
   return true;
}

static bool subFileExists(const std::string& name)
{
   fileBrowser_file tempFile;
   if (!setFileName(tempFile, name))
      return false;
   return isoFile_open(&tempFile) != FILE_BROWSER_ERROR_NO_FILE;
}

// opens a subchannel file into the shared subFile slot
static fileBrowser_file* openSubFile(const std::string& file, int type)
{
   fileBrowser_file tempFile;
   if (!setFileName(tempFile, file) ||
       isoFile_open(&tempFile) == FILE_BROWSER_ERROR_NO_FILE)
   {
      Exception e(std::string("Cannot open subchannel file: ") + file);
      THROW(e);
   }
   isoFile_deinit(&subFile);
   memcpy(&subFile, &tempFile, sizeof(fileBrowser_file));
   subFile.attr = type;
   return &subFile;
}

// tries to open the subchannel files to determine which
// one to use
SubchannelData* SubchannelDataFactory(const std::string& fileroot, int type)
{
   static const char* const exts[3] = { ".sub", ".sbi", ".m3s" };

   for (int k = 0; k < 3; k++)
   {
      std::string name = fileroot + std::string(exts[k]);
      if (!subFileExists(name))
         continue;

      std::unique_ptr<SubchannelData> scd;
      if (k == 0) scd.reset(new SUBSubchannelData());
      else if (k == 1) scd.reset(new SBISubchannelData());
      else scd.reset(new M3SSubchannelData());
      try
      {
         scd->openFile(name, type);
         return scd.release();
      }
      catch(...)
      {
            // a broken subchannel file must not stop the disc from
            // loading: fall back to generated subchannel data
      }
   }

   return new NoSubchannelData();
}

SUBSubchannelData::SUBSubchannelData() : filePtr(NULL), enableCache(0)
{
      // set the cache to be the size given in the prefs
   //cache.setMaxSize(atoi(prefs.prefsMap[cacheSizeString].c_str()));
}

SUBSubchannelData::~SUBSubchannelData()
{
   if (filePtr)
      isoFile_deinit(filePtr);
}

// SUB files read from the file whenever data is needed
void SUBSubchannelData::openFile(const string& file, int type)
   throw(Exception)
{
   filePtr = openSubFile(file, type);
}

void SUBSubchannelData::seek(const CDTime& cdt)
   throw(Exception)
{
	// seek in the file for the data requested and set the subframe
	// data
      // try the cache first
   if (enableCache && cache.find(cdt, sf))
   {
      return;
   }

      // the file starts at 00:02:00; make up anything it doesn't hold
   if (filePtr == NULL || cdt.getAbsoluteFrame() < 150)
   {
      sf.setTime(CDTime(cdt));
      return;
   }

   isoFile_seekFile(filePtr,(cdt.getAbsoluteFrame() - 150) * SubchannelFrameSize,FILE_BROWSER_SEEK_SET);
   int got = isoFile_readFile(filePtr,(char*)sf.subData, SubchannelFrameSize);
   if (got < (int)SubchannelFrameSize)
   {
      sf.setTime(CDTime(cdt));
      return;
   }

   if (enableCache)
      cache.insert(cdt, sf);
}

// opens the SBI file and caches all the subframes in a map
void SBISubchannelData::openFile(const std::string& file, int type) 
      throw(Exception)
{
   filePtr = openSubFile(file, type);

   unsigned char buffer[4];
   isoFile_seekFile(filePtr,0,FILE_BROWSER_SEEK_SET);
   if (isoFile_readFile(filePtr,(char*)buffer, 4) != 4 ||
       memcmp(buffer, "SBI\0", 4) != 0)
   {
      isoFile_deinit(filePtr);
      Exception e(file + string(" isn't an SBI file"));
      THROW(e);
   }

      // records: 3 bytes MSF (BCD), 1 byte type, then the payload
   unsigned int i = 4;
   while (i + 4 <= filePtr->size)
   {
      isoFile_seekFile(filePtr,i,FILE_BROWSER_SEEK_SET);
      if (isoFile_readFile(filePtr,(char*)buffer, 4) != 4)
         break;
      i += 4;

      CDTime now((unsigned char*)buffer, msfbcd);
      SubchannelFrame subf(now);
      unsigned int len;
      unsigned char* dst;
         // numbers are BCD in file, so only convert the
         // generated subchannel data
      switch(buffer[3])
      {
      case 1:
         len = 10; dst = &subf.subData[12];
         break;
      case 2:
         len = 3; dst = &subf.subData[15];
         break;
      case 3:
         len = 3; dst = &subf.subData[19];
         break;
      default:
         {
            isoFile_deinit(filePtr);
            Exception e("Unknown buffer type in SBI file");
            THROW(e);
         }
      }
      if (i + len > filePtr->size ||
          isoFile_readFile(filePtr,(char*)dst, len) != (int)len)
         break;
      i += len;
      subMap[now] = subf;
   }
      // everything is cached: the file is not needed any more
   isoFile_deinit(filePtr);
   filePtr = NULL;
}

// if the data is in the map, return it.  otherwise, make up data
void SBISubchannelData::seek(const CDTime& cdt)
   throw(Exception)
{
   map<CDTime, SubchannelFrame>::iterator itr = subMap.find(cdt);
   if (itr == subMap.end())
   {
      sf.setTime(cdt);
   }
   else
   {
      sf = (*itr).second;
   }
}

// opens and caches the M3S data
void M3SSubchannelData::openFile(const std::string& file, int type) 
   throw(Exception)
{
   fileBrowser_file* filePtr = openSubFile(file, type);

      // 16 byte records holding the Q subchannel of minute 3
   CDTime t(3,0,0);
   unsigned char buffer[16];
   for(unsigned int i = 0; i + 16 <= filePtr->size; i+=16)
   {
      isoFile_seekFile(filePtr,i,FILE_BROWSER_SEEK_SET);
      if (isoFile_readFile(filePtr,(char*)buffer, 16) != 16)
         break;
 
      SubchannelFrame subf(t);
      memcpy(&subf.subData[12], buffer, 12); // Q data + CRC
      subMap[t] = subf;
      t += CDTime(0,0,1);         
      if (t == CDTime(4,0,0))
         break;
   }
      // everything is cached: the file is not needed any more
   isoFile_deinit(filePtr);
}

// if no data is found, create data. otherwise, return the data found.
void M3SSubchannelData::seek(const CDTime& cdt)
   throw(Exception)
{
   map<CDTime, SubchannelFrame>::iterator itr = subMap.find(cdt);
   if (itr == subMap.end())
   {
      sf.setTime(cdt);
   }
   else
   {
      sf = (*itr).second;
   }
}
