/* DEBUG.h - DEBUG interface
   by Mike Slegeir for Mupen64-GC
 */

#ifndef DEBUG_H
#define DEBUG_H

//#define SDPRINT
//#define PEOPS_SDLOG

#define DBG_MEMFREEINFO 0
#define DBG_CORE1	1
#define DBG_CORE2	2
#define DBG_CORE3	3
#define DBG_GPU1	4
#define DBG_GPU2	5
#define DBG_GPU3	6
#define DBG_SPU1	7
#define DBG_SPU2	8
#define DBG_SPU3	9
#define DBG_CDR1  10
#define DBG_CDR2  11
#define DBG_CDR3  12
#define DBG_CDR4  13
#define DBG_PROFILE_TIME1 14   // profiler output (PROFILE builds), 6 lines
#define DBG_PROFILE_TIME2 15
#define DBG_PROFILE_RATE1 16
#define DBG_PROFILE_RATE2 17
#define DBG_PROFILE_RATE3 18
#define DBG_PROFILE_RATE4 19
#define DBG_STATSBASE 12 // ALL stats print from this line onwards
#define DBG_SDGECKOAPPEND 0xFB
#define DBG_SDGECKOOPEN 0xFC
#define DBG_SDGECKOCLOSE 0xFD
#define DBG_SDGECKOPRINT 0xFE
#define DBG_USBGECKO 0xFF

// profiling
// Build with "make Wii PROFILE=1" (or GC) and turn on "Show FPS" to see the
// numbers on screen. Times are exclusive: when a section starts inside
// another one, the outer section is paused, so the percentages add up and
// "core" (CPU, GTE, memory and I/O emulation) is what is left over.

#define GFX_SECTION 1       // GPU command processing / software rasteriser
#define AUDIO_SECTION 2     // SPU mixing
#define COMPILER_SECTION 3  // dynarec block compilation
#define IDLE_SECTION 4      // frame limiter waiting
#define FLIP_SECTION 5      // copying the finished frame to the TV
#define CDR_SECTION 6       // reading the CD image
#define NUM_SECTIONS 6

// event counters, shown per second
#define PROF_DISPATCH 0     // recompiled blocks entered from C (execute())
#define PROF_COMPILE 1      // blocks compiled
#define PROF_BRANCHTEST 2   // psxBranchTest() calls
#define PROF_MEMREAD 3      // psxMemRead8/16/32 calls (dynarec: I/O and other slow-path loads)
#define PROF_MEMWRITE 4     // psxMemWrite8/16/32 calls (dynarec: I/O and other slow-path stores)
#define PROF_GTE_MOVE 5     // MFC2/MTC2/CFC2/CTC2/LWC2/SWC2
#define PROF_GTE_OP 6       // GTE commands (RTPS, NCLIP, ...)
#define PROF_GPU_PRIM 7     // GPU primitives drawn (not counting skipped frames)
#define PROF_GPU_PIXELS 8   // estimated pixels of polygons, sprites and fills (unclipped area)
#define PROF_GPU_SEMI 9     // the part of PROF_GPU_PIXELS drawn semi-transparent
#define PROF_GPU_VRAM 10    // pixels uploaded to VRAM by the CPU
#define NUM_COUNTERS 11

#ifdef PROFILE

void start_section(int section_type);
void end_section(int section_type);
void refresh_stat();
extern unsigned int prof_counters[NUM_COUNTERS];
#define PROFILE_COUNT(c) (prof_counters[c]++)
#define PROFILE_ADD(c,n) (prof_counters[c]+=(n))

#else

#define start_section(a)
#define end_section(a)
#define refresh_stat()
#define PROFILE_COUNT(c)
#define PROFILE_ADD(c,n)

#endif

//DEBUG_stats defines
#define STAT_TYPE_ACCUM 0
#define STAT_TYPE_AVGE  1
#define STAT_TYPE_CLEAR 2

#define STATS_RECOMPCACHE 	0
#define STATS_CACHEMISSES	1
#define STATS_FCOUNTER		2	//FRAME counter
#define STATS_THREE			3

extern char txtbuffer[1024];
// Amount of time each string will be held onto
#define DEBUG_STRING_LIFE 5
// Dimensions of array returned by get_text
#define DEBUG_TEXT_WIDTH  100
#define DEBUG_TEXT_HEIGHT 40

#ifdef __cplusplus
extern "C" {
#endif

// Pre-formatted string (use sprintf before sending to print)
void DEBUG_print(char* string,int pos);
void DEBUG_stats(int stats_id, char *info, unsigned int stats_type, unsigned int adjustment_value);

// Should be called before get_text. Ages the strings, and remove old ones
void DEBUG_update(void);

// Returns pointer to an array of char*
char** DEBUG_get_text(void);

#ifdef __cplusplus
}
#endif

#endif


