/************************************************************************

Copyright mooby 2002

CDRMooby2 TrackParser.cpp
http://mooby.psxfanatics.com

  This file is protected by the GNU GPL which should be included with
  the source code distribution.

************************************************************************/

#include "TrackParser.hpp"
#include "Utils.hpp"

using namespace std;


TrackParser* TrackParserFactory(const std::string& filename,
                                const FileInterface* fi)
{
      // try to open a track listing sheet
   std::string thisFile;
   if ( (thisFile = CCDParser::fileExists(filename)) != std::string())
      return new CCDParser(thisFile);
   else if ( (thisFile = CueParser::fileExists(filename)) != std::string())
      return new CueParser(thisFile);
   else
      return new NullParser(fi->getFileName());
}

   // just opens the file for parsing
TrackParser::TrackParser(const std::string& filename)
   : cuename(filename), pregapLength(CDTime(0,0,0))
{
   if (!filename.empty()) theCueSheet.open(filename.c_str());
}


   // post processing on the list
void TrackParser::postProcess(const CDTime& CDLength)
{
   vector<TrackInfo>::size_type index;

   CDTime thisCDLength(CDLength);

      // and if there's a pregap flag, add that time
   thisCDLength += pregapLength;

   // calculate the track lengths, except for the last track
   // which needs CDLength
   // The track length is the start time of the next track - the start time of this track -
   //   1 frame
   if (tiv.size() > 0)
   {
      for(index = 0; index < tiv.size() - 1; index++)
      {
         tiv[index].trackLength = tiv[index + 1].trackStart - 
            tiv[index].trackStart;
      }
         // finally, at the end of the disc, there's a 2 second gap as well...
      tiv[index].trackLength = thisCDLength - CDTime(0,2,0) - tiv[index].trackStart;
   }
   // if there is no cue sheet, just make a single track with length CDLength.
   else
   {
      tiv.insert(tiv.begin(), TrackInfo(thisCDLength - CDTime(0,2,0)));
   }

	  // set the ending time
   for(index = 0; index < tiv.size(); index++)
   {
      // there's an extra 2 seconds not accounted for somewhere....
      tiv[index].trackStart += CDTime(0,2,0);
      // and the track end is 1 frame less...
      tiv[index].trackEnd    = tiv[index].trackStart + tiv[index].trackLength - CDTime(0,0,1);
   }

   // insert the total length at tiv[0]
   TrackInfo track0;
   track0.trackEnd = tiv[tiv.size()-1].trackEnd + CDTime(0,0,1);
   track0.trackStart = track0.trackEnd;
   track0.trackLength = track0.trackEnd;
   track0.trackNumber = 0;
   tiv.insert(tiv.begin(), track0);
}

std::ostream& operator<<(std::ostream& o, const TrackParser& cp)
{
   vector<TrackInfo>::size_type index;
   for (index = 0; index < cp.tiv.size(); index++)
   {
      o << cp.tiv[index] << endl;
   }
   return o;
}


NullParser::NullParser(const std::string& filename)
      : TrackParser(filename)
{}

// where the image file name of a cue sheet points: a bare name is next to
// the cue sheet, anything with a folder in it is used as it is
std::string CueParser::imagePath(const std::string& cue, const std::string& name)
{
   if (name.find_first_of("/\\") != std::string::npos)
      return name;
   std::string::size_type pos = cue.find_last_of("/\\");
   if (pos == std::string::npos)
      return name;
   return cue.substr(0, pos + 1) + name;
}

// the number of whole frames in the image file at path
unsigned long CueParser::fileFrames(const std::string& path)
{
   fileBrowser_file f;
   memset(&f, 0, sizeof(f));
   if (path.size() < sizeof(f.name))
      strcpy(f.name, path.c_str());
   if (path.size() >= sizeof(f.name) || isoFile_open(&f) != 0)
   {
      Exception e(std::string("Cannot open file: ") + path + "\r\n");
      THROW(e);
   }
   return f.size / bytesPerFrame;
}

// parses a CUE file
void CueParser::parse() throw(Exception)
{
   if (!theCueSheet)
   {
      // if there's a file error here, then there's either a file error
      // or there's no cue sheet.  in either case, we'll ignore it.
      // a cue sheet is nice, but not necessary
      return;
   }

   bool doneReading = true;
   string thisLine;
      // where the current FILE starts on the disc: track times in a cue
      // sheet count from the start of their own file
   unsigned long fileStart = 0;

   try
   {
      TrackInfo thisTrack;

         // read line by line; a last line without a newline still counts
      bool firstLine = true;
      while(getline(theCueSheet, thisLine))
      {
            // a UTF-8 byte order mark would hide the first keyword
         if (firstLine && thisLine.compare(0, 3, "\xEF\xBB\xBF") == 0)
            thisLine.erase(0, 3);
         firstLine = false;
         string firstWord = word(thisLine, 1);
         if (firstWord == "FILE")
         {
               // the file name is whatever is in the " marks, or
               // the second word if it isn't quoted
            std::string name;
            std::string::size_type firstpos = thisLine.find('"');
            std::string::size_type lastpos = thisLine.rfind('"');
            if (firstpos != std::string::npos && lastpos > firstpos)
               name = thisLine.substr(firstpos + 1, lastpos - firstpos - 1);
            else
               name = word(thisLine, 2);
            if (cuefilename.empty())
               cuefilename = name;
               // the files follow each other on the disc
            if (!files.empty())
               fileStart += fileFrames(files.back());
            files.push_back(imagePath(cuename, name));
         }
         else if (firstWord == "TRACK")
         {
            thisTrack.trackNumber = atoi(word(thisLine,2).c_str());
            doneReading = false;
         }
         else if (firstWord == "PREGAP")
         {
            pregapLength = CDTime(word(thisLine,2));
         }
         else if (firstWord == "INDEX")
         {
            // we need INDEX 01
            if (atoi(word(thisLine,2).c_str()) == 1)
            {
               thisTrack.trackStart = CDTime(word(thisLine,3));
               thisTrack.trackStart += pregapLength;
               if (fileStart != 0)
                  thisTrack.trackStart += CDTime(fileStart, CDTime::abFrame);
               tiv.push_back(thisTrack);
               thisTrack = TrackInfo();
               doneReading = true;
            }
         }
         else
         {
            // REM, CATALOG, ... we'll just skip this...
         }
      }
   }
   catch(std::exception& e)
   {
      Exception exc(string("Error reading cue sheet ") + cuename);
      exc.addText(string(e.what()));
      THROW(exc);
   }
   if (!doneReading)
   {
      Exception exc(string("Error reading cue sheet ") + cuename);
      THROW(exc);
   }
}

std::string CueParser::fileExists(const std::string& file)
{
   {
      std::ifstream is; 
      std::string cueName = file + std::string(".cue");
      is.open(cueName.c_str());
      if (is)
      {
         return cueName;
      }
   }
   return string();
}

// parses a CCD file
void CCDParser::parse() throw(Exception)
{
   if (!theCueSheet)
   {
      // if there's a file error here, then there's either a file error
      // or there's no cue sheet.  in either case, we'll ignore it.
      // a cue sheet is nice, but not necessary
      return;
   }

   string thisLine;

   try
   {
      TrackInfo thisTrack;

			// the file name is whatever the .ccd is changed to .img
      cuefilename = cuename.substr(0,cuename.rfind('.')) + std::string(".img");

         // read line by line; a last line without a newline still counts
      while(getline(theCueSheet, thisLine))
      {
         string firstWord = word(thisLine, 1);
         if (firstWord == "[TRACK")
         {
            thisTrack.trackNumber = atoi(word(thisLine,2).c_str());
         }
         else if (firstWord == "INDEX")
         {
            // we need INDEX 01
            std::string::size_type eq = thisLine.find('=');
            if (atoi(word(thisLine,2).c_str()) == 1 && eq != std::string::npos)
            {
                  // the number after the = sign is the 
                  // absolute frame
               std::string frame(thisLine.substr(eq+1));
               thisTrack.trackStart = CDTime(atoi(frame.c_str()), CDTime::abFrame);
               tiv.push_back(thisTrack);
               thisTrack = TrackInfo();
            }
         }
         else
         {
            // whatever, we'll just skip this...
         }
      }
   }
   catch(std::exception& e)
   {
      Exception exc(string("Error reading cue sheet ") + cuename);
      exc.addText(string(e.what()));
      THROW(exc);
   }
   if (tiv.empty())
   {
      Exception exc(string("Error reading cue sheet ") + cuename);
      THROW(exc);
   }
}

std::string CCDParser::fileExists(const std::string& file)
{
   {
      std::ifstream is; 
      std::string ccdName = file + std::string(".ccd");
      is.open(ccdName.c_str());
      if (is)
      {
         return ccdName;
      }
   }
   {
      std::ifstream is; 
      std::string ccdName = file + std::string(".CCD");
      is.open(ccdName.c_str());
      if (is)
      {
         return ccdName;
      }
   }
   return std::string();
}
