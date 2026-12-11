/*
 * ppc definitions v0.5.1
 *  Authors: linuzappz <linuzappz@pcsx.net>
 *           alexey silinov
 */

#ifndef __PPC_H__
#define __PPC_H__

// include basic types
#include "../psxcommon.h"
#include "ppc_mnemonics.h"

#define NUM_HW_REGISTERS 28

/* general defines */
#define write8(val)  *(u8 *)ppcPtr = val; ppcPtr++;
#define write16(val) *(u16*)ppcPtr = val; ppcPtr+=2;
#define write32(val) *(u32*)ppcPtr = val; ppcPtr+=4;
#define write64(val) *(u64*)ppcPtr = val; ppcPtr+=8;

/* Relative branch displacement from the current emit position, and whether
 * it fits the 26 bit signed field of b/bl (+-32 MB). The recompiled code and
 * the emulator are both in MEM1, so in practice it always does. */
#define REL_OFFSET(DST) ((s32)((u32)(DST) - (u32)ppcPtr))
#define REL_FITS(OFF)   ((OFF) >= -0x2000000 && (OFF) < 0x2000000)

/* Call a C function. A direct bl is cheaper than an indirect bctrl. The
 * offset is taken after ReleaseArgs(), which can emit code itself. */
#define CALLFunc(FUNC) \
{ \
    u32 _func = (FUNC); \
    s32 _off; \
    ReleaseArgs(); \
    _off = REL_OFFSET(_func); \
    if (REL_FITS(_off)) { \
        INSTR = (0x48000001 | (_off & 0x3fffffc)); /* bl */ \
    } else if ((_func & 0x1fffffc) == _func) { \
        BLA(_func); \
    } else { \
        LIW(0, _func); \
        MTCTR(0); \
        BCTRL(); \
    } \
}

/* Jump (no link) to a C/asm address. */
#define JUMPFunc(FUNC) \
{ \
    u32 _func = (FUNC); \
    s32 _off = REL_OFFSET(_func); \
    if (REL_FITS(_off)) { \
        INSTR = (0x48000000 | (_off & 0x3fffffc)); /* b */ \
    } else { \
        LIW(0, _func); \
        MTCTR(0); \
        BCTR(); \
    } \
}

extern int cpuHWRegisters[NUM_HW_REGISTERS];

extern u32 *ppcPtr;
extern u8  *j8Ptr[32];
extern u32 *j32Ptr[32];

void ppcInit();
void ppcSetPtr(u32 *ptr);
void ppcShutdown();

extern inline void ppcAlign();
void returnPC();
void recRun(void (*func)(), u32 hw1, u32 hw2);
u8 dynMemRead8(u32 mem);
u16 dynMemRead16(u32 mem);
u32 dynMemRead32(u32 mem);
void dynMemWrite32(u32 mem, u32 val);

#endif /* __PPC_H__ */





















