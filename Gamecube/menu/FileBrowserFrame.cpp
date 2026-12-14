/**
 * WiiSX - FileBrowserFrame.cpp
 * Copyright (C) 2009, 2010 sepp256
 *
 * WiiSX homepage: http://www.emulatemii.com
 * email address: sepp256@gmail.com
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

#include <cstdlib>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <algorithm>
#include <string>
#include <vector>
#include "MenuContext.h"
#include "FileBrowserFrame.h"
#include "../libgui/Button.h"
#include "../libgui/resources.h"
#include "../libgui/MessageBox.h"
#include "../libgui/FocusManager.h"
#include "../libgui/CursorManager.h"

#include "../../psxcommon.h"

extern "C" {
#include "../fileBrowser/fileBrowser.h"
#include "../fileBrowser/fileBrowser-libfat.h"
#include "../fileBrowser/fileBrowser-DVD.h"
#include "../fileBrowser/fileBrowser-CARD.h"
#include "../fileBrowser/fileBrowser-SMB.h"
extern long Mooby2CDRgetTN(unsigned char *buffer);
extern long Mooby2CDRgetTD(unsigned char track, unsigned char *buffer);
}

void Func_PrevPage();
void Func_NextPage();
void Func_ReturnFromFileBrowserFrame();
void Func_Select1();
void Func_Select2();
void Func_Select3();
void Func_Select4();
void Func_Select5();
void Func_Select6();
void Func_Select7();
void Func_Select8();
void Func_Select9();
void Func_Select10();

#define NUM_FRAME_BUTTONS 12
#define NUM_FILE_SLOTS 10
#define FRAME_BUTTONS fileBrowserFrameButtons
#define FRAME_STRINGS fileBrowserFrameStrings

static char FRAME_STRINGS[3][5] =
	{ "Prev",
	  "Next",
	  ""};


struct ButtonInfo
{
	menu::Button	*button;
	int				buttonStyle;
	char*			buttonString;
	float			x;
	float			y;
	float			width;
	float			height;
	int				focusUp;
	int				focusDown;
	int				focusLeft;
	int				focusRight;
	ButtonFunc		clickedFunc;
	ButtonFunc		returnFunc;
} FRAME_BUTTONS[NUM_FRAME_BUTTONS] =
{ //	button	buttonStyle		buttonString		x		y		width	height	Up	Dwn	Lft	Rt	clickFunc		returnFunc
	{	NULL,	BTN_A_NRM,	FRAME_STRINGS[0],	 35.0,	220.0,	 70.0,	40.0,	-1,	-1,	-1,	 2,	Func_PrevPage,	Func_ReturnFromFileBrowserFrame }, // Prev
	{	NULL,	BTN_A_NRM,	FRAME_STRINGS[1],	535.0,	220.0,	 70.0,	40.0,	-1,	-1,	 2,	-1,	Func_NextPage,	Func_ReturnFromFileBrowserFrame }, // Next
	{	NULL,	BTN_A_NRM,	FRAME_STRINGS[2],	120.0,	 40.0,	400.0,	35.0,	11,	 3,	 0,	 1,	Func_Select1,	Func_ReturnFromFileBrowserFrame }, // File Button 1
	{	NULL,	BTN_A_NRM,	FRAME_STRINGS[2],	120.0,	 80.0,	400.0,	35.0,	 2,	 4,	 0,	 1,	Func_Select2,	Func_ReturnFromFileBrowserFrame }, // File Button 2
	{	NULL,	BTN_A_NRM,	FRAME_STRINGS[2],	120.0,	120.0,	400.0,	35.0,	 3,	 5,	 0,	 1,	Func_Select3,	Func_ReturnFromFileBrowserFrame }, // File Button 3
	{	NULL,	BTN_A_NRM,	FRAME_STRINGS[2],	120.0,	160.0,	400.0,	35.0,	 4,	 6,	 0,	 1,	Func_Select4,	Func_ReturnFromFileBrowserFrame }, // File Button 4
	{	NULL,	BTN_A_NRM,	FRAME_STRINGS[2],	120.0,	200.0,	400.0,	35.0,	 5,	 7,	 0,	 1,	Func_Select5,	Func_ReturnFromFileBrowserFrame }, // File Button 5
	{	NULL,	BTN_A_NRM,	FRAME_STRINGS[2],	120.0,	240.0,	400.0,	35.0,	 6,	 8,	 0,	 1,	Func_Select6,	Func_ReturnFromFileBrowserFrame }, // File Button 6
	{	NULL,	BTN_A_NRM,	FRAME_STRINGS[2],	120.0,	280.0,	400.0,	35.0,	 7,	 9,	 0,	 1,	Func_Select7,	Func_ReturnFromFileBrowserFrame }, // File Button 7
	{	NULL,	BTN_A_NRM,	FRAME_STRINGS[2],	120.0,	320.0,	400.0,	35.0,	 8,	10,	 0,	 1,	Func_Select8,	Func_ReturnFromFileBrowserFrame }, // File Button 8
	{	NULL,	BTN_A_NRM,	FRAME_STRINGS[2],	120.0,	360.0,	400.0,	35.0,	 9,	11,	 0,	 1,	Func_Select9,	Func_ReturnFromFileBrowserFrame }, // File Button 9
	{	NULL,	BTN_A_NRM,	FRAME_STRINGS[2],	120.0,	400.0,	400.0,	35.0,	10,	 2,	 0,	 1,	Func_Select10,	Func_ReturnFromFileBrowserFrame }, // File Button 10
};

FileBrowserFrame::FileBrowserFrame()
{
	for (int i = 0; i < 4; i++)
	{
		previousButtonsGC[i] = 0;
		previousButtonsWii[i] = 0;
	}
	for (int i = 0; i < NUM_FRAME_BUTTONS; i++)
		FRAME_BUTTONS[i].button = new menu::Button(FRAME_BUTTONS[i].buttonStyle, &FRAME_BUTTONS[i].buttonString,
										FRAME_BUTTONS[i].x, FRAME_BUTTONS[i].y,
										FRAME_BUTTONS[i].width, FRAME_BUTTONS[i].height);

	for (int i = 0; i < NUM_FRAME_BUTTONS; i++)
	{
		if (FRAME_BUTTONS[i].focusUp != -1) FRAME_BUTTONS[i].button->setNextFocus(menu::Focus::DIRECTION_UP, FRAME_BUTTONS[FRAME_BUTTONS[i].focusUp].button);
		if (FRAME_BUTTONS[i].focusDown != -1) FRAME_BUTTONS[i].button->setNextFocus(menu::Focus::DIRECTION_DOWN, FRAME_BUTTONS[FRAME_BUTTONS[i].focusDown].button);
		if (FRAME_BUTTONS[i].focusLeft != -1) FRAME_BUTTONS[i].button->setNextFocus(menu::Focus::DIRECTION_LEFT, FRAME_BUTTONS[FRAME_BUTTONS[i].focusLeft].button);
		if (FRAME_BUTTONS[i].focusRight != -1) FRAME_BUTTONS[i].button->setNextFocus(menu::Focus::DIRECTION_RIGHT, FRAME_BUTTONS[FRAME_BUTTONS[i].focusRight].button);
		FRAME_BUTTONS[i].button->setActive(true);
		if (FRAME_BUTTONS[i].clickedFunc) FRAME_BUTTONS[i].button->setClicked(FRAME_BUTTONS[i].clickedFunc);
		if (FRAME_BUTTONS[i].returnFunc) FRAME_BUTTONS[i].button->setReturn(FRAME_BUTTONS[i].returnFunc);
		add(FRAME_BUTTONS[i].button);
		menu::Cursor::getInstance().addComponent(this, FRAME_BUTTONS[i].button, FRAME_BUTTONS[i].x,
												FRAME_BUTTONS[i].x+FRAME_BUTTONS[i].width, FRAME_BUTTONS[i].y,
												FRAME_BUTTONS[i].y+FRAME_BUTTONS[i].height);
	}

	for (int i = 2; i < NUM_FRAME_BUTTONS; i++)
	{
		FRAME_BUTTONS[i].button->setLabelMode(menu::Button::LABEL_SCROLLONFOCUS);
		FRAME_BUTTONS[i].button->setLabelScissor(6);
	}

	setDefaultFocus(FRAME_BUTTONS[2].button);
	setBackFunc(Func_ReturnFromFileBrowserFrame);
	setEnabled(true);

}

FileBrowserFrame::~FileBrowserFrame()
{
	for (int i = 0; i < NUM_FRAME_BUTTONS; i++)
	{
		menu::Cursor::getInstance().removeComponent(this, FRAME_BUTTONS[i].button);
		delete FRAME_BUTTONS[i].button;
	}

}

int fileBrowserMode = FileBrowserFrame::FILEBROWSER_LOADISO;

void FileBrowserFrame::activateSubmenu(int submenu)
{
	fileBrowserMode = submenu;
}

/* The game list.

   The ROM folder (and, except on DVD, each folder directly inside it) is
   searched for .cue sheets. A cue sheet counts as a disc when the CD plugin
   can load it: it names at least one file, every file it names is there,
   the first is a binary image and its first track is a data track. Every
   other file is ignored, and the list never leaves the ROM folder.

   Discs whose names differ only by a disc tag ("(Disc 2)", "[CD2]",
   " - Disk 2 of 3", ...) in the same folder are one game: picking it lists
   its discs. The list shows the name without the disc tag and without the
   bracketed tags after the title ("(USA)", "[SLUS-00594]"), unless two games
   would then look alike. */

struct DiscEntry
{
	fileBrowser_file file;    // what loadISO and loadISOSwap are given
	std::string      image;   // the first image file the cue names
	std::string      name;    // the cue's file name without ".cue"
	int              number;  // from the disc tag; 0 when there is none
};

struct GameEntry
{
	std::string key;          // folder + name without the disc tag, lower case
	std::string folder;
	std::string fullName;     // the name without the disc tag
	std::string title;        // what the list shows
	std::vector<DiscEntry> discs;
};

static std::vector<GameEntry> games;
static int  viewGame = -1;    // -1: the game list, else the discs of games[viewGame]
static int  listPage, listFocus; // where the game list was when a disc list opened
static int  num_entries;
static int  current_page;
static int  max_page;
static int  focus_slot;
static char discLabels[NUM_FILE_SLOTS][FILE_BROWSER_MAX_PATH_LEN + 48];

void fileBrowserFrame_OpenDirectory(fileBrowser_file* dir);
void fileBrowserFrame_Error(fileBrowser_file* dir, int error_code);
void fileBrowserFrame_FillPage();
void fileBrowserFrame_LoadFile(int i);
static void showList(int game, int page, int focus);

static void flipPage(int step)
{
	current_page = (max_page + current_page + step) % max_page;
	focus_slot = 0;
	fileBrowserFrame_FillPage();
	menu::Focus::getInstance().clearPrimaryFocus();
}

void FileBrowserFrame::drawChildren(menu::Graphics &gfx)
{
	if(isVisible())
	{
#ifdef HW_RVL
		WPADData* wiiPad = menu::Input::getInstance().getWpad();
#endif
		// Nothing to page through (or an error message is up): ignore the
		// paging buttons
		const bool haveList = !menu::MessageBox::getInstance().getActive() &&
		                      num_entries > 0 && max_page > 1;
		for (int i=0; haveList && i<4; i++)
		{
			u16 currentButtonsGC = PAD_ButtonsHeld(i);
			if (currentButtonsGC ^ previousButtonsGC[i])
			{
				u16 currentButtonsDownGC = (currentButtonsGC ^ previousButtonsGC[i]) & currentButtonsGC;
				previousButtonsGC[i] = currentButtonsGC;
				if (currentButtonsDownGC & PAD_TRIGGER_R)
				{
					flipPage(1);
					break;
				}
				else if (currentButtonsDownGC & PAD_TRIGGER_L)
				{
					flipPage(-1);
					break;
				}
			}
#ifdef HW_RVL
			else if (wiiPad[i].btns_h ^ previousButtonsWii[i])
			{
				u32 currentButtonsDownWii = (wiiPad[i].btns_h ^ previousButtonsWii[i]) & wiiPad[i].btns_h;
				previousButtonsWii[i] = wiiPad[i].btns_h;
				if (wiiPad[i].exp.type == WPAD_EXP_CLASSIC)
				{
					if (currentButtonsDownWii & WPAD_CLASSIC_BUTTON_FULL_R)
					{
						flipPage(1);
						break;
					}
					else if (currentButtonsDownWii & WPAD_CLASSIC_BUTTON_FULL_L)
					{
						flipPage(-1);
						break;
					}
				}
				else
				{
					if (currentButtonsDownWii & WPAD_BUTTON_PLUS)
					{
						flipPage(1);
						break;
					}
					else if (currentButtonsDownWii & WPAD_BUTTON_MINUS)
					{
						flipPage(-1);
						break;
					}
				}
			}
#endif //HW_RVL
		}

		//Draw buttons
		menu::ComponentList::const_iterator iteration;
		for (iteration = componentList.begin(); iteration != componentList.end(); ++iteration)
		{
			(*iteration)->draw(gfx);
		}
	}
}

void Func_PrevPage()
{
	if(current_page > 0) current_page -= 1;
	focus_slot = 0;
	fileBrowserFrame_FillPage();
	// the Prev button may have just been turned off while focused
	menu::Focus::getInstance().clearPrimaryFocus();
}

void Func_NextPage()
{
	if(current_page+1 < max_page) current_page +=1;
	focus_slot = 0;
	fileBrowserFrame_FillPage();
	// the Next button may have just been turned off while focused
	menu::Focus::getInstance().clearPrimaryFocus();
}

extern MenuContext *pMenuContext;

void Func_ReturnFromFileBrowserFrame()
{
	// from a game's disc list, back to the game list
	if (viewGame >= 0)
	{
		showList(-1, listPage, listFocus);
		return;
	}
	pMenuContext->setActiveFrame(MenuContext::FRAME_MAIN);
}

void Func_Select1() { fileBrowserFrame_LoadFile((current_page*NUM_FILE_SLOTS) + 0); }

void Func_Select2() { fileBrowserFrame_LoadFile((current_page*NUM_FILE_SLOTS) + 1); }

void Func_Select3() { fileBrowserFrame_LoadFile((current_page*NUM_FILE_SLOTS) + 2); }

void Func_Select4() { fileBrowserFrame_LoadFile((current_page*NUM_FILE_SLOTS) + 3); }

void Func_Select5() { fileBrowserFrame_LoadFile((current_page*NUM_FILE_SLOTS) + 4); }

void Func_Select6() { fileBrowserFrame_LoadFile((current_page*NUM_FILE_SLOTS) + 5); }

void Func_Select7() { fileBrowserFrame_LoadFile((current_page*NUM_FILE_SLOTS) + 6); }

void Func_Select8() { fileBrowserFrame_LoadFile((current_page*NUM_FILE_SLOTS) + 7); }

void Func_Select9() { fileBrowserFrame_LoadFile((current_page*NUM_FILE_SLOTS) + 8); }

void Func_Select10() { fileBrowserFrame_LoadFile((current_page*NUM_FILE_SLOTS) + 9); }


static const char* filenameFromAbsPath(const char* absPath)
{
	const char* filename = absPath;
	// Here we want to extract from the absolute path
	//   just the filename
	// First we move the pointer all the way to the end
	//   of the the string so we can work our way back
	while( *filename ) ++filename;
	// Now, just move it back to the last '/' or the start
	//   of the string
	while( filename != absPath && (*(filename-1) != '\\' && *(filename-1) != '/'))
		--filename;
	return filename;
}

int loadISO(fileBrowser_file*);
int loadISOSwap(fileBrowser_file*);

// ---- scanning ----

static bool onDVD()
{
	return isoFile_readDir == fileBrowser_DVD_readDir;
}

static bool hasExtension(const char* name, const char* ext)
{
	size_t n = strlen(name), e = strlen(ext);
	return n > e && !strcasecmp(name + n - e, ext);
}

static std::string lowerCase(std::string s)
{
	for (size_t i = 0; i < s.size(); i++)
		s[i] = tolower((unsigned char)s[i]);
	return s;
}

// collapse runs of spaces and drop separators left at either end
static void tidyName(std::string& s)
{
	std::string out;
	for (size_t i = 0; i < s.size(); i++)
		if (!(s[i] == ' ' && (out.empty() || out[out.size()-1] == ' ')))
			out += s[i];
	while (!out.empty() && (out[out.size()-1] == ' ' || out[out.size()-1] == '-' ||
	                        out[out.size()-1] == '_' || out[out.size()-1] == ','))
		out.erase(out.size()-1);
	s = out;
}

// Finds a disc tag ("(Disc 2)", "(Disc 2 of 3)", "[CD2]", " - Disk 2", ...)
// in name, takes it out and returns the disc number; 0 when there is none.
static int takeDiscTag(std::string& name)
{
	static const char* const words[] = { "disc", "disk", "cd" };
	const std::string low = lowerCase(name);
	const size_t len = low.size();
	for (size_t pos = 0; pos < len; pos++)
	{
		if (pos > 0 && isalnum((unsigned char)low[pos-1]))
			continue;   // a tag starts a word
		for (int w = 0; w < 3; w++)
		{
			const size_t wl = strlen(words[w]);
			if (low.compare(pos, wl, words[w]) != 0)
				continue;
			size_t p = pos + wl;
			while (p < len && (low[p] == ' ' || low[p] == '_')) p++;
			if (p >= len || !isdigit((unsigned char)low[p]))
				continue;
			int number = 0;
			while (p < len && isdigit((unsigned char)low[p]))
			{
				if (number < 1000) number = number*10 + (low[p] - '0');
				p++;
			}
			if (number == 0 || (p < len && isalnum((unsigned char)low[p])))
				continue;
			// " of 3" or "/3"
			size_t q = p;
			while (q < len && low[q] == ' ') q++;
			if (q + 2 < len && low.compare(q, 2, "of") == 0 && low[q+2] == ' ')
			{
				size_t r = q + 2;
				while (r < len && low[r] == ' ') r++;
				if (r < len && isdigit((unsigned char)low[r]))
				{
					while (r < len && isdigit((unsigned char)low[r])) r++;
					p = r;
				}
			}
			else if (q + 1 < len && low[q] == '/' && isdigit((unsigned char)low[q+1]))
			{
				size_t r = q + 1;
				while (r < len && isdigit((unsigned char)low[r])) r++;
				p = r;
			}

			size_t start = pos, end = p;
			size_t s = start;
			while (s > 0 && low[s-1] == ' ') s--;
			size_t e = end;
			while (e < len && low[e] == ' ') e++;
			if (s > 0 && (low[s-1] == '(' || low[s-1] == '[') &&
			    e < len && low[e] == (low[s-1] == '(' ? ')' : ']'))
			{	// the tag fills its brackets: take them too
				start = s - 1;
				end = e + 1;
			}
			else if (s > 0 && (low[s-1] == '(' || low[s-1] == '['))
			{	// "(Disc 1, Japan)": take the tag and the comma after it
				while (end < len && (low[end] == ',' || low[end] == ' ')) end++;
			}
			else
			{	// " - Disc 2": take the separators before it
				while (start > 0 && (low[start-1] == ' ' || low[start-1] == '-' ||
				                     low[start-1] == '_'))
					start--;
			}
			name.erase(start, end - start);
			return number;
		}
	}
	return 0;
}

// the name without the bracketed tags that follow the title
static std::string plainTitle(std::string s)
{
	for (;;)
	{
		tidyName(s);
		if (s.empty()) break;
		const char last = s[s.size()-1];
		if (last != ')' && last != ']') break;
		const size_t open = s.rfind(last == ')' ? '(' : '[');
		if (open == std::string::npos || open == 0) break;
		s.erase(open);
	}
	return s;
}

// is there a non-empty file at path, the way the CD plugin opens it?
static bool fileThere(const std::string& path, fileBrowser_file* out = NULL)
{
	fileBrowser_file f;
	memset(&f, 0, sizeof(f));
	if (path.empty() || path.size() >= sizeof(f.name))
		return false;
	strcpy(f.name, path.c_str());
	if (isoFile_open(&f) != 0 || f.size == 0)
		return false;
	if (out) memcpy(out, &f, sizeof(f));
	return true;
}

static int readSmallFile(const char* path, char* buf, int size)
{
	if (onDVD())
	{	// DVD reads go by disc offset and keep no handle
		fileBrowser_file f;
		memset(&f, 0, sizeof(f));
		strncpy(f.name, path, sizeof(f.name) - 1);
		if (isoFile_open(&f) != 0)
			return -1;
		if (f.size > (unsigned int)size)
			return size;   // too big to be a cue sheet
		isoFile_seekFile(&f, 0, FILE_BROWSER_SEEK_SET);
		return isoFile_readFile(&f, buf, f.size);
	}
	// not through isoFile_readFile: it keeps the handle of the disc image
	pauseRemovalThread();
	int n = -1;
	FILE* fp = fopen(path, "rb");
	if (fp)
	{
		n = (int)fread(buf, 1, size, fp);
		fclose(fp);
	}
	continueRemovalThread();
	return n;
}

// the blank-separated word at position num (from 1) of line
static std::string cueWord(const std::string& line, int num)
{
	static const char* const blanks = " \t\r\n";
	size_t start = 0, end = 0;
	for (int i = 0; i < num; i++)
	{
		start = line.find_first_not_of(blanks, end);
		if (start == std::string::npos)
			return std::string();
		end = line.find_first_of(blanks, start);
		if (end == std::string::npos)
			end = line.size();
	}
	return line.substr(start, end - start);
}

// Reads a cue sheet as the CD plugin (cdrmooby28 CueParser) does and checks
// every file it names. Returns how many files it names, or 0 when the
// plugin couldn't load it; image gets the path of the first file.
static int checkCue(const char* cuePath, std::string& image)
{
	static char text[64 * 1024];
	const int got = readSmallFile(cuePath, text, sizeof(text));
	if (got <= 0 || got >= (int)sizeof(text))
		return 0;

	std::string all(text, got);
	if (all.compare(0, 3, "\xEF\xBB\xBF") == 0)
		all.erase(0, 3);   // UTF-8 byte order mark

	// a bare file name is next to the cue sheet
	std::string folder(cuePath);
	const size_t slash = folder.find_last_of("/\\");
	folder = (slash == std::string::npos) ? std::string() : folder.substr(0, slash + 1);

	int files = 0, tracks = 0, indexed = 0;
	bool trackOpen = false, firstIsData = false;
	size_t lineStart = 0;
	while (lineStart < all.size())
	{
		size_t lineEnd = all.find('\n', lineStart);
		if (lineEnd == std::string::npos) lineEnd = all.size();
		const std::string line = all.substr(lineStart, lineEnd - lineStart);
		lineStart = lineEnd + 1;

		const std::string first = cueWord(line, 1);
		if (first == "FILE")
		{
			std::string name, type;
			const size_t q1 = line.find('"'), q2 = line.rfind('"');
			if (q1 != std::string::npos && q2 > q1)
			{
				name = line.substr(q1 + 1, q2 - q1 - 1);
				type = cueWord(line.substr(q2 + 1), 1);
			}
			else
			{
				name = cueWord(line, 2);
				type = cueWord(line, 3);
			}
			if (name.empty())
				return 0;
			const std::string path = (name.find_first_of("/\\") == std::string::npos) ?
			                         folder + name : name;
			if (files == 0)
			{	// the plugin reads the disc from the first file: no audio
				type = lowerCase(type);
				if (type == "wave" || type == "mp3" || type == "aiff" ||
				    type == "flac" || type == "ogg")
					return 0;
				image = path;
			}
			if (!fileThere(path))
				return 0;
			files++;
		}
		else if (first == "TRACK")
		{
			if (files == 0)
				return 0;
			if (++tracks == 1)
				firstIsData = lowerCase(cueWord(line, 3)).compare(0, 4, "mode") == 0;
			trackOpen = true;
		}
		else if (first == "INDEX")
		{
			if (trackOpen && atoi(cueWord(line, 2).c_str()) == 1)
			{
				trackOpen = false;
				indexed++;
			}
		}
	}
	// the plugin refuses a sheet whose last track has no INDEX 01
	if (trackOpen || files == 0 || indexed == 0 || !firstIsData)
		return 0;
	return files;
}

static void addCue(const fileBrowser_file& cue, const char* folder)
{
	std::string image;
	const int files = checkCue(cue.name, image);
	if (files <= 0)
		return;

	DiscEntry disc;
	memset(&disc.file, 0, sizeof(disc.file));
	// Hand the plugin the cue sheet: it finds the image(s) whatever they are
	// called, and the tracks of a disc kept as one file per track. It can't
	// read a cue sheet from DVD: there it gets the first image alone.
	if (!onDVD())
		memcpy(&disc.file, &cue, sizeof(disc.file));
	else if (!fileThere(image, &disc.file))
		return;
	disc.image = image;

	std::string name = filenameFromAbsPath(cue.name);
	name.erase(name.size() - 4);   // ".cue"
	disc.name = name;
	std::string rest = name;
	disc.number = takeDiscTag(rest);
	tidyName(rest);
	if (rest.empty())
	{
		rest = name;
		disc.number = 0;
	}

	// discs of one game may differ by "[serial]" tags too
	std::string same = rest;
	if (disc.number > 0)
	{
		size_t open;
		while ((open = same.find('[')) != std::string::npos)
		{
			const size_t close = same.find(']', open);
			if (close == std::string::npos) break;
			same.erase(open, close - open + 1);
		}
		tidyName(same);
		if (same.empty()) same = rest;
	}
	const std::string key = lowerCase(std::string(folder) + "/" + same);
	for (size_t g = 0; g < games.size(); g++)
		if (games[g].key == key)
		{
			games[g].discs.push_back(disc);
			return;
		}
	GameEntry game;
	game.key = key;
	game.folder = folder;
	game.fullName = rest;
	game.discs.push_back(disc);
	games.push_back(game);
}

// lists the cue sheets in dir and, when descend is set, in its folders;
// returns what isoFile_readDir returned for dir
static int scanFolder(fileBrowser_file* dir, bool descend)
{
	fileBrowser_file* entries = NULL;
	const int n = isoFile_readDir(dir, &entries);
	for (int i = 0; i < n; i++)
	{
		const char* name = filenameFromAbsPath(entries[i].name);
		if (name[0] == '.' || name[0] == '\0')
			continue;   // ".", "..", hidden files and macOS metadata
		if (entries[i].attr & FILE_BROWSER_ATTR_DIR)
		{
			if (descend)
			{
				fileBrowser_file sub;
				memcpy(&sub, &entries[i], sizeof(sub));
				scanFolder(&sub, false);
			}
		}
		else if (hasExtension(name, ".cue"))
			addCue(entries[i], dir->name);
	}
	if (entries) free(entries);
	return n;
}

static bool discBefore(const DiscEntry& a, const DiscEntry& b)
{
	if (a.number != b.number)
		return a.number < b.number;
	return strcasecmp(a.name.c_str(), b.name.c_str()) < 0;
}

static bool gameBefore(const GameEntry& a, const GameEntry& b)
{
	const int c = strcasecmp(a.title.c_str(), b.title.c_str());
	if (c != 0)
		return c < 0;
	return strcasecmp(a.folder.c_str(), b.folder.c_str()) < 0;
}

static void nameGames()
{
	for (size_t g = 0; g < games.size(); g++)
	{
		games[g].title = plainTitle(games[g].fullName);
		if (games[g].title.empty())
			games[g].title = games[g].fullName;
		std::sort(games[g].discs.begin(), games[g].discs.end(), discBefore);
	}
	// games that would look alike keep their tags ("(USA)", "(Europe)"),
	// and then their folder's name
	for (int pass = 0; pass < 2; pass++)
	{
		std::vector<bool> clash(games.size(), false);
		for (size_t a = 0; a < games.size(); a++)
			for (size_t b = a + 1; b < games.size(); b++)
				if (!strcasecmp(games[a].title.c_str(), games[b].title.c_str()))
					clash[a] = clash[b] = true;
		for (size_t g = 0; g < games.size(); g++)
			if (clash[g])
			{
				if (pass == 0)
					games[g].title = games[g].fullName;
				else
					games[g].title += std::string(" (") +
						filenameFromAbsPath(games[g].folder.c_str()) + ")";
			}
	}
	std::sort(games.begin(), games.end(), gameBefore);
}

// ---- the list ----

extern BOOL hasLoadedISO;
extern fileBrowser_file loadedDisc;

// the disc in the drive
static bool isCurrentDisc(const DiscEntry& d)
{
	return hasLoadedISO && !strcasecmp(d.file.name, loadedDisc.name);
}

static void showList(int game, int page, int focus)
{
	viewGame = game;
	num_entries = (game < 0) ? (int)games.size() : (int)games[game].discs.size();
	max_page = (num_entries + NUM_FILE_SLOTS - 1) / NUM_FILE_SLOTS;
	current_page = (page < max_page) ? page : 0;
	focus_slot = focus;
	fileBrowserFrame_FillPage();
	menu::Focus::getInstance().clearPrimaryFocus();
}

// the labels point into games: blank them before it changes
static void clearButtons()
{
	for (int i = 0; i < NUM_FRAME_BUTTONS; i++)
		FRAME_BUTTONS[i].button->setActive(false);
	for (int i = 0; i < NUM_FILE_SLOTS; i++)
		FRAME_BUTTONS[i+2].buttonString = FRAME_STRINGS[2];
}

void fileBrowserFrame_OpenDirectory(fileBrowser_file* dir)
{
	clearButtons();
	games.clear();
	viewGame = -1;
	num_entries = 0;
	max_page = 0;
	current_page = 0;

	// folders inside folders aren't searched; nor are DVD folders, where
	// a file can only be opened from the folder read last
	const int ret = scanFolder(dir, !onDVD());
	if (ret < 0)
	{
		games.clear();
		fileBrowserFrame_Error(dir, ret);
		return;
	}
	if (games.empty())
	{
		char msg[256];
		snprintf(msg, sizeof(msg), "No games found in %s\n\n"
		         "Each game needs a .cue sheet and the .bin\n"
		         "file(s) it names, in this folder or in a\n"
		         "folder directly inside it.", dir->name);
		menu::MessageBox::getInstance().setMessage(msg);
		pMenuContext->setActiveFrame(MenuContext::FRAME_MAIN);
		return;
	}
	nameGames();

	// changing discs: open the running game's disc list, on the next disc
	if (fileBrowserMode == FileBrowserFrame::FILEBROWSER_SWAPCD)
	{
		for (int g = 0; g < (int)games.size(); g++)
		{
			if (games[g].discs.size() < 2)
				continue;
			for (int d = 0; d < (int)games[g].discs.size(); d++)
				if (isCurrentDisc(games[g].discs[d]))
				{
					const int next = (d + 1) % (int)games[g].discs.size();
					listPage = g / NUM_FILE_SLOTS;
					listFocus = g % NUM_FILE_SLOTS;
					showList(g, next / NUM_FILE_SLOTS, next % NUM_FILE_SLOTS);
					return;
				}
		}
	}
	showList(-1, 0, 0);
}

void fileBrowserFrame_Error(fileBrowser_file* dir, int error_code)
{
	char feedback_string[256];
	clearButtons();
	if(error_code == SMB_NETINITERR) {
  	sprintf(feedback_string,"Network not yet initialized");
	}
	else if(error_code == SMB_SMBCFGERR) {
  	sprintf(feedback_string,"SMB not configured");
	}
	else if(error_code == SMB_SMBERR) {
  	sprintf(feedback_string,"SMB failed to connect");
	}
	else if(dir && dir->name[0] != '\0')
	  snprintf(feedback_string,sizeof(feedback_string),"Error opening directory \"%s\"",&dir->name[0]);
	else
	  strcpy(feedback_string,"An error occured");
	menu::MessageBox::getInstance().setMessage(feedback_string);
	pMenuContext->setActiveFrame(MenuContext::FRAME_MAIN);
}

void fileBrowserFrame_FillPage()
{
	//Restore next focus directions for top item in list
	FRAME_BUTTONS[2].button->setNextFocus(menu::Focus::DIRECTION_UP, FRAME_BUTTONS[FRAME_BUTTONS[2].focusUp].button);
	FRAME_BUTTONS[2].button->setNextFocus(menu::Focus::DIRECTION_DOWN, FRAME_BUTTONS[FRAME_BUTTONS[2].focusDown].button);

	//disable all buttons
	for (int i = 0; i < NUM_FRAME_BUTTONS; i++)
	{
		FRAME_BUTTONS[i].button->setActive(false);
		FRAME_BUTTONS[i].button->setLabelColor((GXColor) {255,255,255,255});
	}
	//set entries according to page
	int shown = 0;
	for (int i = 0; i < NUM_FILE_SLOTS; i++)
	{
		const int k = (current_page*NUM_FILE_SLOTS) + i;
		if (k < num_entries)
		{
			if (viewGame < 0)
				FRAME_BUTTONS[i+2].buttonString = (char*)games[k].title.c_str();
			else
			{
				const GameEntry& g = games[viewGame];
				const DiscEntry& d = g.discs[k];
				const char* mark = (fileBrowserMode == FileBrowserFrame::FILEBROWSER_SWAPCD &&
				                    isCurrentDisc(d)) ? " (in drive)" : "";
				if (d.number > 0)
					snprintf(discLabels[i], sizeof(discLabels[i]), "Disc %d%s - %s",
					         d.number, mark, g.title.c_str());
				else
					snprintf(discLabels[i], sizeof(discLabels[i]), "%s%s", d.name.c_str(), mark);
				FRAME_BUTTONS[i+2].buttonString = discLabels[i];
			}
			FRAME_BUTTONS[i+2].button->setClicked(FRAME_BUTTONS[i+2].clickedFunc);
			FRAME_BUTTONS[i+2].button->setActive(true);
			shown++;
		}
		else
			FRAME_BUTTONS[i+2].buttonString = FRAME_STRINGS[2];
	}
	if (shown < 2)
	{ //NULL out up/down focus if there's only one item in list
		FRAME_BUTTONS[2].button->setNextFocus(menu::Focus::DIRECTION_UP, NULL);
		FRAME_BUTTONS[2].button->setNextFocus(menu::Focus::DIRECTION_DOWN, NULL);
	}
	//activate next/prev buttons
	if (current_page > 0) FRAME_BUTTONS[0].button->setActive(true);
	if (current_page+1 < max_page) FRAME_BUTTONS[1].button->setActive(true);
	int focus = (focus_slot >= 0 && focus_slot < shown) ? focus_slot : 0;
	pMenuContext->getFrame(MenuContext::FRAME_FILEBROWSER)->setDefaultFocus(FRAME_BUTTONS[focus+2].button);
}

extern char CdromId[10];
extern char CdromLabel[33];
extern signed char autoSaveLoaded;
void Func_SetPlayGame();
void Func_PlayGame();
extern "C" {
void newCD(fileBrowser_file *file);
}

// loads (or, when changing discs, inserts) file; shownName is for messages
static void loadDisc(fileBrowser_file* file, const char* shownName)
{
	char feedback_string[256] = "Failed to load ISO";
	if (fileBrowserMode == FileBrowserFrame::FILEBROWSER_LOADISO) {
		// We must select this file
		int ret = loadISO( file );

		if(!ret){	// If the read succeeded.
			if(Autoboot){
				// FIXME: The MessageBox is a hacky way to fix input not responding.
				// No time to improve this...
				menu::MessageBox::getInstance().setMessage("Autobooting game...");
				Func_SetPlayGame();
				Func_PlayGame();
				pMenuContext->setActiveFrame(MenuContext::FRAME_MAIN);
				Autoboot = false;
				return;
			}

			strcpy(feedback_string, "Loaded ");
			strncat(feedback_string, shownName, 36-7);

			char RomInfo[512] = "";
			char buffer [50];
			strcat(RomInfo,feedback_string);
			snprintf(buffer,sizeof(buffer),"\nCD-ROM Label: %s\n",CdromLabel);
			strcat(RomInfo,buffer);
			sprintf(buffer,"CD-ROM ID: %s\n", CdromId);
			strcat(RomInfo,buffer);
			{	// from the lead-out: a disc may be one file per track
				unsigned char td[4];
				unsigned int bytes = isoFile.size;
				if (Mooby2CDRgetTD(0, td) == 0)
					bytes = ((td[2]*60 + td[1])*75 + td[0] - 150) * 2352u;
				sprintf(buffer,"CD size: %u Mb\n",bytes/1024/1024);
			}
			strcat(RomInfo,buffer);
			sprintf(buffer,"Region: %s\n",(!Config.PsxType) ? "NTSC":"PAL");
			strcat(RomInfo,buffer);
			sprintf(buffer,"BIOS: %s\n",(Config.HLE==BIOS_USER_DEFINED) ? "PSX":"HLE");
			strcat(RomInfo,buffer);
			unsigned char tracks[2];
      Mooby2CDRgetTN(&tracks[0]);
      sprintf(buffer,"Number of tracks %u\n", tracks[1]);
			strcat(RomInfo,buffer);


			switch (autoSaveLoaded)
			{
			case NATIVESAVEDEVICE_NONE:
				break;
			case NATIVESAVEDEVICE_SD:
				strcat(RomInfo,"\nFound & loaded save from SD card\n");
				break;
			case NATIVESAVEDEVICE_USB:
				strcat(RomInfo,"\nFound & loaded save from USB device\n");
				break;
			case NATIVESAVEDEVICE_CARDA:
				strcat(RomInfo,"\nFound & loaded save from memcard in slot A\n");
				break;
			case NATIVESAVEDEVICE_CARDB:
				strcat(RomInfo,"\nFound & loaded save from memcard in slot B\n");
				break;
			}
			autoSaveLoaded = NATIVESAVEDEVICE_NONE;

			menu::MessageBox::getInstance().setMessage(RomInfo);
		}
		else		// If not.
		{	// with what the emulator printed while trying
			extern char loadLog[320];
			snprintf(feedback_string, sizeof(feedback_string), "Failed to load ISO\n%s\n\n%s",
			         filenameFromAbsPath(file->name), loadLog);
			menu::MessageBox::getInstance().setMessage(feedback_string);
		}

		pMenuContext->setActiveFrame(MenuContext::FRAME_MAIN);
		Func_SetPlayGame(); //hasLoadedISO will be set to False if SysInit() fails
	}
	else if (fileBrowserMode == FileBrowserFrame::FILEBROWSER_SWAPCD) {
		int ret = loadISOSwap( file );
		if(!ret) {
		  menu::MessageBox::getInstance().setMessage("Swapped CD");
	  } else {
  	  menu::MessageBox::getInstance().setMessage("Error swapping CD");
	  }
	  pMenuContext->setActiveFrame(MenuContext::FRAME_MAIN);
	}
}

void fileBrowserFrame_LoadFile(int i)
{
	if (i < 0 || i >= num_entries)
		return;
	if (viewGame < 0)
	{
		GameEntry& game = games[i];
		if (game.discs.size() > 1)
		{	// pick one of its discs; Back returns here
			listPage = current_page;
			listFocus = i % NUM_FILE_SLOTS;
			showList(i, 0, 0);
			return;
		}
		fileBrowser_file file;
		memcpy(&file, &game.discs[0].file, sizeof(file));
		loadDisc(&file, game.title.c_str());
		return;
	}
	const GameEntry& game = games[viewGame];
	const DiscEntry& disc = game.discs[i];
	char shown[FILE_BROWSER_MAX_PATH_LEN + 16];
	if (disc.number > 0)
		snprintf(shown, sizeof(shown), "%s (Disc %d)", game.title.c_str(), disc.number);
	else
		snprintf(shown, sizeof(shown), "%s", disc.name.c_str());
	fileBrowser_file file;
	memcpy(&file, &disc.file, sizeof(file));
	loadDisc(&file, shown);
}

// Autoboot names a folder and a file in it (a .cue, .bin or anything else
// the plugin opens), so it reads the folder itself, not the game list.
void fileBrowserFrame_AutoBootFile()
{
	fileBrowser_file dir;
	memcpy(&dir, isoFile_topLevel, sizeof(dir));
	strncpy(dir.name, AutobootPath, sizeof(dir.name) - 1);
	dir.name[sizeof(dir.name) - 1] = '\0';

	fileBrowser_file* entries = NULL;
	const int n = isoFile_readDir(&dir, &entries);
	if (n <= 0)
	{
		if (entries) free(entries);
		Autoboot = false;
		fileBrowserFrame_Error(&dir, n);
		return;
	}
	int found = -1;
	// the file named exactly, then any file whose name contains the argument
	for (int i = 0; found < 0 && i < n; i++)
		if (!(entries[i].attr & FILE_BROWSER_ATTR_DIR) &&
		    !strcasecmp(filenameFromAbsPath(entries[i].name), AutobootROM))
			found = i;
	for (int i = 0; found < 0 && i < n; i++)
		if (!(entries[i].attr & FILE_BROWSER_ATTR_DIR) &&
		    strcasestr(entries[i].name, AutobootROM) != NULL)
			found = i;
	if (found < 0)
	{
		free(entries);
		menu::MessageBox::getInstance().setMessage("Autoboot game not found");
		pMenuContext->setActiveFrame(MenuContext::FRAME_MAIN);
		Autoboot = false;
		return;
	}
	fileBrowser_file file;
	memcpy(&file, &entries[found], sizeof(file));
	free(entries);
	loadDisc(&file, filenameFromAbsPath(file.name));
}
