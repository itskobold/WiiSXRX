/**
 * Mupen64 - profile.c
 * Copyright (C) 2002 Hacktarux
 *
 * Mupen64 homepage: http://mupen64.emulation64.com
 * email address: hacktarux@yahoo.fr
 * 
 * If you want to contribute to the project please contact
 * me first (maybe someone is already making what you are
 * planning to do).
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
 * You should have received a copy of the GNU General Public
 * Licence along with this program; if not, write to the Free
 * Software Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139,
 * USA.
 *
**/

#include <stdio.h>
#include "sys/time.h"
#include "DEBUG.h"

#ifdef PROFILE

extern long long gettime();
extern unsigned int diff_sec(long long, long long);
extern unsigned int diff_usec(long long, long long);

unsigned int prof_counters[NUM_COUNTERS];

static long long time_in_section[NUM_SECTIONS+1];
static long long last_start[NUM_SECTIONS+1];
static long long last_refresh;

/* Sections in progress, innermost last. Only the innermost one is charged
 * for the time that passes, so nested sections give exclusive times. */
#define MAX_NESTING 16
static int section_stack[MAX_NESTING];
static int section_depth;

void start_section(int section_type)
{
   long long now;
   if (section_depth >= MAX_NESTING) return;
   now = gettime();
   if (section_depth > 0) {
      int outer = section_stack[section_depth-1];
      time_in_section[outer] += now - last_start[outer];
   }
   section_stack[section_depth++] = section_type;
   last_start[section_type] = now;
}

void end_section(int section_type)
{
   long long now = gettime();
   int i;

   /* find the section (normally the innermost one) and close it, along
    * with anything left open inside it */
   for (i = section_depth - 1; i >= 0; i--)
      if (section_stack[i] == section_type) break;
   if (i < 0) return;

   /* only the innermost one has been running: the others were paused and
    * already charged when something started inside them */
   {
      int s = section_stack[section_depth-1];
      time_in_section[s] += now - last_start[s];
   }
   section_depth = i;
   if (section_depth > 0)
      last_start[section_stack[section_depth-1]] = now; // resume the outer one
}

static float percent(int section)
{
   if (time_in_section[0] <= 0) return 0.0f;
   return 100.0f * (float)time_in_section[section] / (float)time_in_section[0];
}

/* events per second, as "123", "45.6k" or "7.89M" */
static void format_rate(char *buf, size_t size, unsigned int count, unsigned int usec)
{
   float rate = usec ? (float)count * 1000000.0f / (float)usec : 0.0f;
   if (rate >= 1000000.0f) snprintf(buf, size, "%.2fM", rate / 1000000.0f);
   else if (rate >= 1000.0f) snprintf(buf, size, "%.1fk", rate / 1000.0f);
   else snprintf(buf, size, "%.0f", rate);
}

void refresh_stat()
{
   long long this_tick = gettime();
   if (last_refresh == 0) { // first call: start counting from here
      last_refresh = last_start[0] = this_tick;
      return;
   }
   if(diff_sec(last_refresh, this_tick) >= 1)
     {
	unsigned int usec = diff_usec(last_refresh, this_tick);
	char r[NUM_COUNTERS][16];
	float core;
	int i;

	/* charge the open sections up to now, so a long one isn't lost */
	for (i = 0; i < section_depth; i++) {
	   int s = section_stack[i];
	   if (i == section_depth - 1)
	      time_in_section[s] += this_tick - last_start[s];
	   last_start[s] = this_tick;
	}

	time_in_section[0] = this_tick - last_start[0];

	core = 100.0f;
	for (i = 1; i <= NUM_SECTIONS; i++) core -= percent(i);
	if (core < 0.0f) core = 0.0f;

	sprintf(txtbuffer, "core %.1f%%  gfx %.1f%%  flip %.1f%%  audio %.1f%%",
	        core, percent(GFX_SECTION), percent(FLIP_SECTION), percent(AUDIO_SECTION));
	DEBUG_print(txtbuffer, DBG_PROFILE_TIME1);

	sprintf(txtbuffer, "comp %.1f%%  cdr %.1f%%  idle %.1f%%",
	        percent(COMPILER_SECTION), percent(CDR_SECTION), percent(IDLE_SECTION));
	DEBUG_print(txtbuffer, DBG_PROFILE_TIME2);

	for (i = 0; i < NUM_COUNTERS; i++)
	   format_rate(r[i], sizeof(r[i]), prof_counters[i], usec);

	sprintf(txtbuffer, "dispatch %s/s  compiled %s/s  branchtest %s/s",
	        r[PROF_DISPATCH], r[PROF_COMPILE], r[PROF_BRANCHTEST]);
	DEBUG_print(txtbuffer, DBG_PROFILE_RATE1);

	sprintf(txtbuffer, "C mem read %s/s  C mem write %s/s",
	        r[PROF_MEMREAD], r[PROF_MEMWRITE]);
	DEBUG_print(txtbuffer, DBG_PROFILE_RATE2);

	sprintf(txtbuffer, "gte moves %s/s  gte ops %s/s",
	        r[PROF_GTE_MOVE], r[PROF_GTE_OP]);
	DEBUG_print(txtbuffer, DBG_PROFILE_RATE3);

	sprintf(txtbuffer, "gpu prims %s/s  pixels %s/s  semi %s/s  vram up %s/s",
	        r[PROF_GPU_PRIM], r[PROF_GPU_PIXELS], r[PROF_GPU_SEMI], r[PROF_GPU_VRAM]);
	DEBUG_print(txtbuffer, DBG_PROFILE_RATE4);

	for(i=1; i<=NUM_SECTIONS; ++i) time_in_section[i] = 0;
	for(i=0; i<NUM_COUNTERS; ++i) prof_counters[i] = 0;
	last_start[0] = this_tick;
	last_refresh = this_tick;
     }
}

#endif
