/************************************************************************

Copyright mooby 2002

CDRMooby2 FileInterface.cpp
http://mooby.psxfanatics.com

  This file is protected by the GNU GPL which should be included with
  the source code distribution.

************************************************************************/

#include "FileInterface.hpp"
#include "TrackParser.hpp"
#include "Utils.hpp"

#include <sstream>
#include <memory>

#include <stdio.h>

extern "C" {
#include "../fileBrowser/fileBrowser.h"
#include "../fileBrowser/fileBrowser-libfat.h"
#include "../fileBrowser/fileBrowser-DVD.h"
#include "../fileBrowser/fileBrowser-CARD.h"
extern fileBrowser_file isoFile; 
extern fileBrowser_file cddaFile;
extern fileBrowser_file subFile;
};

// leave this here or the unrarlib will complain about errors
using namespace std;

FileInterface::FileInterface(const unsigned long requestedFrames, 
      const unsigned long requiredFrames) :
  filePtr(NULL),
  bufferPointer(NULL),
  pregapTime (CDTime(99,59,74)),
  pregapLength (CDTime(0,0,0)),
  cacheMode(oldMode)
{
  fileBuffer = NULL;

   cache.setMaxSize(1);
   if (requiredFrames != 0)
   {
      bufferFrames = (requestedFrames < requiredFrames) ? requiredFrames : requestedFrames;
      fileBuffer = new unsigned char[bufferFrames * bytesPerFrame];
   }
   else
   {
      bufferFrames = 0;
   }
}


// given a file name, return the extension of the file and
// return the correct FileInterface for that file type
FileInterface* FileInterfaceFactory(const std::string& filename,
                                    string& extension, int type)
{
		// for every file type that's supported, try to match the extension
   std::unique_ptr<FileInterface> image;
   std::string::size_type dot = filename.find_last_of('.');
   std::string base = (dot == std::string::npos) ? filename : filename.substr(0, dot);
   extension = (dot == std::string::npos) ? std::string() : filename.substr(dot);

   if (extensionMatches(filename, ".ccd"))
   {
      moobyMessage("Please open the image and not the ccd file.");
      image.reset(new UncompressedFileInterface(1));
      image->openFile(base + string(".img"), type);
   }

		// the CUE interface will take the name of the file
		// in the cue sheet and open it as an uncompressed file
   else if (extensionMatches(filename, ".cue"))
   {
      CueParser cp(filename);
      cp.parse();
      if (cp.getFiles().size() > 1)
      {     // one file per track
         image.reset(new MultiFileInterface(cp.getFiles()));
         image->openFile(filename, type);
         return image.release();
      }
      image.reset(new UncompressedFileInterface(1));

         // try to figure out the directory of the image.
         // if none is in the cue sheet,
         // just use the directory of filename.
      std::string::size_type pos = cp.getCDName().rfind('/');
      if (pos == std::string::npos)
      {
         pos = cp.getCDName().rfind('\\');
      }
      if (pos == std::string::npos)
      {
         pos = filename.rfind('/');
         if (pos == std::string::npos)
            pos = filename.rfind('\\');
         if (pos == std::string::npos)
            image->openFile(cp.getCDName(), type);
         else
            image->openFile(std::string(filename).erase(pos + 1) + cp.getCDName(), type);
      }
      else
      {
         image->openFile(cp.getCDName(), type);
      }
   }
		// all other file types that aren't directly supported, 
		// try to open them with UncompressedFileInterface
   else
   {
      if (extensionMatches(filename, ".iso"))
      {
         moobyMessage("This plugin does not support ISO-9660 images. "
            "If this is a binary image, rename it with a \".bin\" extension.");
      }

      image.reset(new UncompressedFileInterface(1));
      image->openFile(filename, type);
   }

   if (image)
      return image.release();
   else
   {
      Exception e(string("Error opening file: ") + filename);
      THROW(e);
   }
}

FileInterface& FileInterface::setPregap(const CDTime& gapLength,
                                        const CDTime& gapTime)
{ 
   if (pregapLength == CDTime(0,0,0))
   {
      pregapLength = gapLength; 
      pregapTime = gapTime; 
      CDLength += gapLength; 
   }
   return *this; 
}

// opens the file and calculates the length of the cd
void FileInterface::openFile(const std::string& str, int type)
      throw(Exception)
{
  fileBrowser_file tempFile;
  memset(&tempFile, 0, sizeof(fileBrowser_file));
  if (str.size() >= sizeof(tempFile.name)) {
    Exception e(std::string("File name too long: ") + str + "\r\n");
    THROW(e);
  }
  strncpy(&tempFile.name[0], str.c_str(), sizeof(tempFile.name) - 1);

	if(isoFile_open(&tempFile) == FILE_BROWSER_ERROR_NO_FILE) {
    Exception e(std::string("Cannot open file: ") + str + "\r\n");
    THROW(e);
  }
  
  if(type==FILE_BROWSER_ISO_FILE_PTR) {
    isoFile_deinit(&isoFile); // drop the handle of the previous image
    memcpy(&isoFile, &tempFile, sizeof(fileBrowser_file));
    isoFile.attr = type;
    filePtr = &isoFile;
  }
  else if(type==FILE_BROWSER_CDDA_FILE_PTR) {
    isoFile_deinit(&cddaFile);
    memcpy(&cddaFile, &tempFile, sizeof(fileBrowser_file));
    cddaFile.attr = type;
    filePtr = &cddaFile;
  }
  else {
    Exception e(std::string("Unknown file type for: ") + str + "\r\n");
    THROW(e);
  }
  
  isoFile_seekFile(filePtr,0,FILE_BROWSER_SEEK_SET);
  fileName = str;
  CDLength= CDTime(filePtr->size, CDTime::abByte) + CDTime(0,2,0);

  bufferPos.setMSF(MSFTime(255,255,255));
}

// reads data into the cache for UncompressedFileInterface
void UncompressedFileInterface::seekUnbuffered(const CDTime& cdt)
   throw(std::exception, Exception)
{
   const unsigned long want = bufferFrames * bytesPerFrame;
   bufferPointer = fileBuffer;
   bufferPos = cdt;
      // the image starts at 00:02:00; there is no data before that
   if (cdt < CDTime(0,2,0))
   {
      memset(fileBuffer, 0, bytesPerFrame);
      bufferEnd = cdt + CDTime(1, CDTime::abFrame);
      return;
   }
   CDTime seekTime(cdt - CDTime(0,2,0));
   isoFile_seekFile(filePtr,seekTime.getAbsoluteByte(),FILE_BROWSER_SEEK_SET);
   int got = isoFile_readFile(filePtr,(char*)fileBuffer,want);
   if (got < 0) got = 0;
      // zero what couldn't be read instead of keeping stale data
   if ((unsigned long)got < want)
      memset(fileBuffer + got, 0, want - got);
   bufferEnd = cdt + CDTime(bufferFrames, CDTime::abFrame);
}


// opens every file of the disc and works out where each one starts
void MultiFileInterface::openFile(const std::string& str, int type)
   throw(Exception)
{
   if (type != FILE_BROWSER_ISO_FILE_PTR && type != FILE_BROWSER_CDDA_FILE_PTR)
   {
      Exception e(std::string("Unknown file type for: ") + str + "\r\n");
      THROW(e);
   }
   parts.clear();
   unsigned long start = 0;
   for (std::vector<std::string>::size_type i = 0; i < names.size(); i++)
   {
      Part part;
      memset(&part.file, 0, sizeof(part.file));
      if (names[i].size() >= sizeof(part.file.name))
      {
         Exception e(std::string("File name too long: ") + names[i] + "\r\n");
         THROW(e);
      }
      strcpy(part.file.name, names[i].c_str());
      if (isoFile_open(&part.file) == FILE_BROWSER_ERROR_NO_FILE)
      {
         Exception e(std::string("Cannot open file: ") + names[i] + "\r\n");
         THROW(e);
      }
      part.file.attr = type;
      part.start = start;
         // a track file holds whole frames; the cue sheet counts that way
      start += (part.file.size / bytesPerFrame) * bytesPerFrame;
      parts.push_back(part);
   }

   slot = type;
   filePtr = (type == FILE_BROWSER_ISO_FILE_PTR) ? &isoFile : &cddaFile;
   current = -1;
   usePart(0);

   fileName = str;
   CDLength = CDTime(start, CDTime::abByte) + CDTime(0,2,0);
   bufferPos.setMSF(MSFTime(255,255,255));
}

// makes part i the file of this slot
void MultiFileInterface::usePart(int i)
{
   if (i == current)
      return;
      // the slot keeps one open handle: close the old file's first
   isoFile_deinit(filePtr);
   memcpy(filePtr, &parts[i].file, sizeof(fileBrowser_file));
   filePtr->attr = slot;
   filePtr->offset = 0;
   current = i;
}

// fills the buffer from whichever files hold the frames at cdt
void MultiFileInterface::seekUnbuffered(const CDTime& cdt)
   throw(std::exception, Exception)
{
   const unsigned long want = bufferFrames * bytesPerFrame;
   bufferPointer = fileBuffer;
   bufferPos = cdt;
   bufferEnd = cdt + CDTime(bufferFrames, CDTime::abFrame);
      // the image starts at 00:02:00; there is no data before that
   if (cdt < CDTime(0,2,0))
   {
      memset(fileBuffer, 0, bytesPerFrame);
      bufferEnd = cdt + CDTime(1, CDTime::abFrame);
      return;
   }

   unsigned long pos = (cdt - CDTime(0,2,0)).getAbsoluteByte();
   unsigned long filled = 0;
   while (filled < want)
   {
      int p = (int)parts.size() - 1;
      while (p > 0 && parts[p].start > pos)
         p--;
      const unsigned long inPart = pos - parts[p].start;
      if (inPart >= parts[p].file.size)
         break;   // past the end of the disc
      unsigned long n = parts[p].file.size - inPart;
      if (n > want - filled)
         n = want - filled;
      usePart(p);
      isoFile_seekFile(filePtr, inPart, FILE_BROWSER_SEEK_SET);
      int got = isoFile_readFile(filePtr, (char*)fileBuffer + filled, n);
      if (got <= 0)
         break;
      filled += got;
      pos += got;
   }
      // zero what couldn't be read instead of keeping stale data
   if (filled < want)
      memset(fileBuffer + filled, 0, want - filled);
}
