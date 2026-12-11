# WiiSXRX Full Codebase Bug Audit Log

> [!NOTE]
> Full static code audit of `/Users/kbld/WiiSXRX` targeting 32-bit PowerPC big-endian (Wii / GameCube) built with modern `devkitPPC r47.1` (GCC 15.1.0) and `libogc 2.11.0`. Every entry below was verified directly against source files and line ranges.

## Executive Summary

- **Files Audited**: 191
- **Total Bugs Logged**: **246** (`29` Critical, `96` High, `87` Medium, `34` Low)
- **Status**: `0 / 246` fixed (`246` open)

### Findings by Subsystem

| Subsystem | Files | Total | Critical | High | Medium | Low |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| [1. PSX CPU Core, Memory, Hardware I/O, DMA, Counters & HLE](#1-psx-cpu-core-memory-hardware-io-dma-counters--hle) | 16 | **28** | 3 | 9 | 14 | 2 |
| [2. PowerPC Dynamic Recompiler (Dynarec)](#2-powerpc-dynamic-recompiler-dynarec) | 8 | **21** | 2 | 10 | 6 | 3 |
| [3. PSX BIOS, GTE, MDEC, SIO/Memory Cards & Savestates](#3-psx-bios-gte-mdec-siomemory-cards--savestates) | 12 | **31** | 6 | 15 | 9 | 1 |
| [4. CD-ROM, XA Audio Decoder & cdrmooby28](#4-cd-rom-xa-audio-decoder--cdrmooby28) | 23 | **28** | 3 | 12 | 8 | 5 |
| [5. SPU Audio Core & Wii/GC Audio Thread (franspu)](#5-spu-audio-core--wiigc-audio-thread-franspu) | 9 | **18** | 4 | 7 | 7 | 0 |
| [6. Software GPU Core, Primitives & GX Blitter (PeopsSoftGPU)](#6-software-gpu-core-primitives--gx-blitter-peopssoftgpu) | 19 | **25** | 1 | 7 | 10 | 7 |
| [7. Software GPU Rasterizer (soft.c) & Hardware GX GPU (PeopsGXGPU)](#7-software-gpu-rasterizer-softc--hardware-gx-gpu-peopsgxgpu) | 13 | **19** | 3 | 7 | 6 | 3 |
| [8. Wii/GC Main Loop, MEM2, Plugins & Controller Input](#8-wiigc-main-loop-mem2-plugins--controller-input) | 26 | **25** | 2 | 10 | 10 | 3 |
| [9. File Browsers, DVD Driver & Wii Utils](#9-file-browsers-dvd-driver--wii-utils) | 16 | **26** | 3 | 12 | 7 | 4 |
| [10. Wii/GC libgui Framework & Menu System](#10-wiigc-libgui-framework--menu-system) | 49 | **25** | 2 | 7 | 10 | 6 |
| **Total** | **191** | **246** | **29** | **96** | **87** | **34** |

### Findings by Category

| Category | Count |
| --- | ---: |
| `memory-safety` | 75 |
| `logic-bug` | 68 |
| `emulation-accuracy` | 55 |
| `endianness` | 9 |
| `dynarec` | 9 |
| `toolchain-compat` | 8 |
| `resource-leak` | 7 |
| `undefined-behavior` | 6 |
| `concurrency` | 6 |
| `cache-coherency` | 3 |

## Critical Findings Quick Index

| ID | Subsystem | Location | Category | Summary |
| --- | --- | --- | --- | --- |
| **BUG-001** | `cpu_mem_hw` | [psxdma.c:62-64](file:///Users/kbld/WiiSXRX/psxdma.c#L62-L64) | `memory-safety` | psxDma4 passes halfword count to psxCpu->Clear(), overflowing recRAM by 2x transfer size |
| **BUG-002** | `cpu_mem_hw` | [psxhle.c:77-90](file:///Users/kbld/WiiSXRX/psxhle.c#L77-L90) | `endianness` | Missing SWAP32 byte-swapping and NULL check in hleExecRet() |
| **BUG-003** | `cpu_mem_hw` | [psxmem.c:216-276](file:///Users/kbld/WiiSXRX/psxmem.c#L216-L276) | `memory-safety` | psxMemWrite16 misaligns recClear (corrupting recRAM pointers) and parallel-port/unmapped writes crash recClear with NULL base |
| **BUG-029** | `ppc_dynarec` | [pR3000A.c:1050-1052](file:///Users/kbld/WiiSXRX/ppc/pR3000A.c#L1050-L1052) | `memory-safety` | recClear NULL/low-memory memset, unaligned JIT pointer corruption, and recRAM buffer overflow |
| **BUG-030** | `ppc_dynarec` | [pR3000A.c:2163-2200](file:///Users/kbld/WiiSXRX/ppc/pR3000A.c#L2163-L2200) | `dynarec` | Unmasked variable shift counts in recSLLV/recSRLV/recSRAV emit illegal PPC opcodes and wrong 6-bit PPC shifts |
| **BUG-050** | `bios_gte_mdec_sio_misc` | [misc.c:205-262](file:///Users/kbld/WiiSXRX/misc.c#L205-L262) | `endianness` | Missing SWAP32 on t_addr/t_size in LoadCdromFile crashes Wii/GC, plus u32 underflow and exename[256] overflow |
| **BUG-051** | `bios_gte_mdec_sio_misc` | [psxbios.c:2314-2382](file:///Users/kbld/WiiSXRX/psxbios.c#L2314-L2382) | `emulation-accuracy` | psxBiosException never calls LoadRegs() on interrupt return, clobbering guest registers |
| **BUG-052** | `bios_gte_mdec_sio_misc` | [psxbios.c:2437-2473](file:///Users/kbld/WiiSXRX/psxbios.c#L2437-L2473) | `logic-bug` | Inverted Config.HLE check in psxBiosFreeze breaks all HLE savestates and corrupts state on load |
| **BUG-053** | `bios_gte_mdec_sio_misc` | [psxbios.c:499-528](file:///Users/kbld/WiiSXRX/psxbios.c#L499-L528) | `memory-safety` | psxBios_malloc has 16x pointer-arithmetic OOB write, NULL dereference, double-SWAP32 corruption, and missing pc0=ra |
| **BUG-054** | `bios_gte_mdec_sio_misc` | [sio.c:574-592](file:///Users/kbld/WiiSXRX/sio.c#L574-L592) | `memory-safety` | sioFreeze passes &scalar to gzfreezel(), overwriting 2-3 bytes past 1/2-byte globals in BSS on every LoadState |
| **BUG-055** | `bios_gte_mdec_sio_misc` | [sio.c:70-105, 207-245](file:///Users/kbld/WiiSXRX/sio.c#L70-L105) | `memory-safety` | Unchecked SIO memory card sector address allows 8 MB OOB MEM2/BSS read/write and unbounded buf[parp] read |
| **BUG-081** | `cdrom_xa_mooby` | [CDInterface.hpp:122-145](file:///Users/kbld/WiiSXRX/cdrmooby28/CDInterface.hpp#L122-L145) | `memory-safety` | Use-after-free of TrackParser* tp on multi-track discs (and leak on exception) |
| **BUG-082** | `cdrom_xa_mooby` | [FileInterface.cpp:155-165](file:///Users/kbld/WiiSXRX/cdrmooby28/FileInterface.cpp#L155-L165) | `logic-bug` | Missing isoFile_deinit(&isoFile) on open/close leaves stale FILE* open on disc swap |
| **BUG-083** | `cdrom_xa_mooby` | [cdrom.c:112-117, 969-982, 1052-1075](file:///Users/kbld/WiiSXRX/cdrom.c#L112-L117) | `memory-safety` | NULL pointer dereference and unbounded buffer read/write in cdrRead2 and psxDma3 |
| **BUG-109** | `spu_audio` | [franspu.c:188-247](file:///Users/kbld/WiiSXRX/franspu/franspu.c#L188-L247) | `memory-safety` | Missing SPU RAM bounds/wrap check on ADPCM pCurr causes arbitrary OOB read and crash |
| **BUG-110** | `spu_audio` | [franspu.c:562-566](file:///Users/kbld/WiiSXRX/franspu/franspu.c#L562-L566) | `memory-safety` | Wrong register offset (+0xc8/+0xca) in LoadState corrupts SPU registers and writes H_SPUdata OOB |
| **BUG-111** | `spu_audio` | [spu_dma.c:15-20,37-42](file:///Users/kbld/WiiSXRX/franspu/spu_dma.c#L15-L20) | `memory-safety` | 2x pointer arithmetic bug on SPU wrap-around DMA causes OOB read/write |
| **BUG-112** | `spu_audio` | [spu_dma.c:4-46](file:///Users/kbld/WiiSXRX/franspu/spu_dma.c#L4-L46) | `memory-safety` | Unvalidated spuAddr (0xffffffff init) and oversized DMA wrap overflow spuMem |
| **BUG-127** | `softgpu_core` | [prim.c:618-639](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/prim.c#L618-L639) | `memory-safety` | Unmasked signed coordinates in primBlkFill allow arbitrary OOB write before VRAM |
| **BUG-152** | `softgpu_raster_gxgpu` | [gpu.c:1049-1105](file:///Users/kbld/WiiSXRX/PeopsGXGPU/gpu.c#L1049-L1105) | `memory-safety` | Guaranteed NULL function-pointer dereference crash on first GP0 command in PeopsGXGPU |
| **BUG-153** | `softgpu_raster_gxgpu` | [gpu.c:334-360, 394-430, 491-509](file:///Users/kbld/WiiSXRX/PeopsGXGPU/gpu.c#L334-L360) | `logic-bug` | PEOPS_GPUopen always fails (-1) and GX rendering/display functions are unimplemented stubs |
| **BUG-154** | `softgpu_raster_gxgpu` | [soft.c:1225-1269](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/soft.c#L1225-L1269) | `memory-safety` | Out-of-bounds VRAM write and LineOffset underflow in FillSoftwareArea |
| **BUG-171** | `platform_plugins_input` | [GamecubeMain.cpp:449-450, 614-618, 634-643](file:///Users/kbld/WiiSXRX/Gamecube/GamecubeMain.cpp#L449-L450) | `memory-safety` | Unbounded NUL-less scans and OOB zero-writes in config/argv parser |
| **BUG-172** | `platform_plugins_input` | [PadSSSPSX.c:158-168](file:///Users/kbld/WiiSXRX/Gamecube/PadSSSPSX.c#L158-L168) | `memory-safety` | NULL function pointer dereference when rumbling an unassigned/disconnected pad |
| **BUG-196** | `storage_dvd_utils` | [fileBrowser-CARD.c:81-106](file:///Users/kbld/WiiSXRX/Gamecube/fileBrowser/fileBrowser-CARD.c#L81-L106) | `memory-safety` | Wrong CARD_Open error check uses uninitialized CardFile and unchecked buffer bounds in fileBrowser_CARD_readFile() |
| **BUG-197** | `storage_dvd_utils` | [gc_dvd.c:276-306](file:///Users/kbld/WiiSXRX/Gamecube/gc_dvd.c#L276-L306) | `memory-safety` | Negative memcpy length and unaligned loop in gc_dvd read_safe() |
| **BUG-198** | `storage_dvd_utils` | [usb2storage.c:152-189](file:///Users/kbld/WiiSXRX/Gamecube/utils/usb2storage.c#L152-L189) | `concurrency` | Missing LWP_MutexUnlock in USB2Storage_Open() causes guaranteed deadlock |
| **BUG-222** | `gui_menu` | [FileBrowserFrame.cpp:161-279](file:///Users/kbld/WiiSXRX/Gamecube/menu/FileBrowserFrame.cpp#L161-L279) | `memory-safety` | NULL dereference, negative-count qsort, and divide-by-zero in FileBrowserFrame::drawChildren during error modal |
| **BUG-223** | `gui_menu` | [FileBrowserFrame.cpp:578-585](file:///Users/kbld/WiiSXRX/Gamecube/menu/FileBrowserFrame.cpp#L578-L585) | `memory-safety` | NULL dereference and wrong-file load in fileBrowserFrame_AutoBootFile |

---

## 1. PSX CPU Core, Memory, Hardware I/O, DMA, Counters & HLE

**Files reviewed (16)** · **Bugs: 28** (Critical: 3, High: 9, Medium: 14, Low: 2)

### BUG-001 — `[CRITICAL]` `[memory-safety]` psxDma4 passes halfword count to psxCpu->Clear(), overflowing recRAM by 2x transfer size

- **Status**: `[ ] Open`
- **Location**: [psxdma.c:62-64](file:///Users/kbld/WiiSXRX/psxdma.c#L62-L64) (`psxdma.c`) — `psxDma4`
- **Details**: In SPU-to-RAM DMA (`chcr == 0x01000200`), `size` is computed in 16-bit halfwords (`(bcr >> 16) * (bcr & 0xffff) * 2`) as expected by `SPU_readDMAMem(ptr, size)` (which copies `iSize << 1` bytes in `franspu/spu_dma.c:21`). Line 64 then passes `size` directly to `psxCpu->Clear(madr, size)`, but `recClear(Addr, Size)` (`ppc/pR3000A.c:1051`) multiplies `Size * 4` (expecting 32-bit word count). This clears twice the byte length of the DMA transfer.
- **Impact**: Every SPU-to-RAM DMA invalidates 2x the transferred region in `recRAM`, and any transfer near the upper end of the 2 MB PSX RAM overflows `recRAM[0x200000]` into adjacent BSS memory (`recROM` and other globals), causing memory corruption or crashes.
- **Suggested Fix**: Pass the 32-bit word count (`size / 2`, i.e., `(bcr >> 16) * (bcr & 0xffff)`) to `psxCpu->Clear(madr, size / 2)` and ensure `madr` and the cleared length stay within the 2 MB `psxM` bounds.

### BUG-002 — `[CRITICAL]` `[endianness]` Missing SWAP32 byte-swapping and NULL check in hleExecRet()

- **Status**: `[ ] Open`
- **Location**: [psxhle.c:77-90](file:///Users/kbld/WiiSXRX/psxhle.c#L77-L90) (`psxhle.c`) — `hleExecRet`
- **Details**: hleExecRet() reads header->ret, header->_sp, header->_fp, header->_gp, and header->base directly from PSX RAM (PSXM(psxRegs.GPR.n.s0)) without byte-swapping via SWAP32(), even though psxBios_Exec() (psxbios.c:657-662) stores all five fields in little-endian using SWAP32(). In addition, header is dereferenced without checking if PSXM(psxRegs.GPR.n.s0) returned NULL.
- **Impact**: On big-endian Wii/GameCube, returning from any PS1 Exec()/LoadExec() sub-executable under HLE BIOS loads byte-swapped garbage into ra, sp, s8, gp, s0, and psxRegs.pc, guaranteeing an immediate crash or hang. If s0 points to unmapped memory, dereferencing header causes a NULL pointer crash.
- **Suggested Fix**: Check `if (header == NULL) return;` and byte-swap every field read from PSX RAM: `SWAP32(header->ret)`, `SWAP32(header->_sp)`, `SWAP32(header->_fp)`, `SWAP32(header->_gp)`, and `SWAP32(header->base)`. Also call `psxBranchTest()` before returning.

### BUG-003 — `[CRITICAL]` `[memory-safety]` psxMemWrite16 misaligns recClear (corrupting recRAM pointers) and parallel-port/unmapped writes crash recClear with NULL base

- **Status**: `[ ] Open`
- **Location**: [psxmem.c:216-276](file:///Users/kbld/WiiSXRX/psxmem.c#L216-L276) (`psxmem.c`) — `psxMemWrite8 / psxMemWrite16 / psxMemWrite32`
- **Details**: psxMemWrite16() calls `psxCpu->Clear((mem&(~1)), 1)` instead of aligning to 4 bytes (`mem & (~3)`). Because `recClear(Addr, 1)` (ppc/pR3000A.c:1050-1052) executes `memset((void*)PC_REC(Addr), 0, 4)`, any 16-bit write with `(mem & 3) == 2` zeroes the low 16 bits of the preceding instruction's 32-bit PPC function pointer in `recRAM` and the high 16 bits of the next instruction's pointer, leaving two corrupted non-zero function pointers. Furthermore, `psxMemWrite8/16/32` call `psxCpu->Clear()` for any non-NULL `psxMemWLUT[t]` entry — including the parallel port `t == 0x1f00` (`psxMemInit` line 95) — and `psxMemWrite32` (lines 274-275) calls `psxCpu->Clear(mem, 1)` when `!writeok` for any `mem != 0xfffe0130` with NULL `psxMemWLUT[t]`. Because `psxRecLUT[0x1f00]` and all unmapped entries in `ppc/pR3000A.c` are `0`, `PC_REC(mem)` evaluates to `0x00000000 + (mem & 0xffff)`, executing `memset` on unmapped low address `0x0000xxxx`.
- **Impact**: In dynarec mode, any 16-bit write at offset `2 mod 4` to RAM containing compiled code corrupts two PPC jump pointers in `recRAM` and crashes with an invalid jump/DSI/ISI; any write to parallel port `0x1f00xxxx` or unmapped addresses during cache isolation (`!writeok`) causes an immediate DSI crash by `memset`ting address `0x0000xxxx`.
- **Suggested Fix**: Align `mem & (~3)` in `psxMemWrite16()` and `psxMemWrite32()` when calling `psxCpu->Clear()`, and only call `psxCpu->Clear()` when `mem` maps to RAM (or check `psxRecLUT[Addr >> 16] != 0` inside `recClear()`).

### BUG-004 — `[HIGH]` `[emulation-accuracy]` psxRcntWmode produces rate == 0 (division by zero / IRQ storm) and 12x wrong HBlank rate during VSync, plus wrong clock-source bitmasking

- **Status**: `[ ] Open`
- **Location**: [psxcounters.c:180-206](file:///Users/kbld/WiiSXRX/psxcounters.c#L180-L206) (`psxcounters.c`) — `psxRcntWmode`
- **Details**: `psxRcntWmode()` computes timer 0 (dotclock) rate as `((psxCounters[3].rate) / 386) / 262` and timer 1 (HBlank) rate as `(psxCounters[3].rate) / 262`. However, during the 22-scanline VSync interval (when VBlank ISRs execute), `psxUpdateVSyncRateEnd()` sets `psxCounters[3].rate` to `47388` (NTSC) or `56870` (PAL) (halved if `Config.VSyncWA`). Configuring timer 0 dotclock during VSync computes `(47388 / 386) / 262 == 0` (and `(56870 / 386) / 262 == 0`), causing integer division by zero (UB) in `psxRcntRcount()` (lines 226, 228, 231) and `Cycle = 0` in `psxRcntUpd()` (which triggers an IRQ storm on every branch if continuous IRQ mode `0x40` is set). Configuring timer 1 HBlank during VSync yields `rate = 180` (NTSC) / `217` (PAL) instead of `~2154`/`~2585` (12x too fast; and even outside VSync it is 8.4% too fast because 22 scanlines were subtracted from `psxCounters[3].rate`). Additionally, `switch (value & 0x300)` fails to match `0x300` for dotclock (timer 0), HBlank (timer 1), and SysClk/8 (timer 2), even though PS1 hardware decodes bit 8 for timers 0/1 and bit 9 for timer 2.
- **Impact**: Games configuring root counter 0 (dotclock) during VBlank hit division by zero in `psxRcntRcount()` and/or an infinite timer IRQ storm (`Cycle == 0`); games configuring root counter 1 (HBlank) during VBlank get a timer running 12x too fast, breaking audio/video timing and raster effects; games using clock-source encoding `0x300` get SysClk (rate 1) instead of dotclock/HBlank/SysClk/8.
- **Suggested Fix**: Compute dotclock and HBlank rates from the full-frame clock constant (`PSXCLK / (Config.PsxType ? 50 : 60)` divided by `262`/`312` scanlines, clamped to `>= 1`) rather than the mutable `psxCounters[3].rate`, and decode clock sources using `if (value & 0x100)` for timers 0/1 and `if (value & 0x200)` for timer 2.

### BUG-005 — `[HIGH]` `[emulation-accuracy]` psxRcntRcount omits sCycle subtraction in wrap-at-0xffff mode

- **Status**: `[ ] Open`
- **Location**: [psxcounters.c:230-235](file:///Users/kbld/WiiSXRX/psxcounters.c#L230-L235) (`psxcounters.c`) — `psxRcntRcount`
- **Details**: In `psxRcntRcount()`, when wrap-at-0xffff mode is active (`!(psxCounters[index].mode & 0x08)`), line 231 computes `(psxCounters[index].count + BIAS * (psxRegs.cycle / psxCounters[index].rate)) & 0xffff` using absolute `psxRegs.cycle` instead of elapsed cycles `(psxRegs.cycle - psxCounters[index].sCycle)`.
- **Impact**: Writing a count or resetting a root counter in free-running mode (`psxRcntWcount`/`psxRcntWmode`, which updates `count` and `sCycle`) never resets the value returned by `psxRcntRcount()`, breaking games that reset and poll timers 0/1/2 in wrap-at-0xffff mode for frame timing, RNG, or delays.
- **Suggested Fix**: Replace `psxRegs.cycle` with `(psxRegs.cycle - psxCounters[index].sCycle)` on line 231.

### BUG-006 — `[HIGH]` `[memory-safety]` psxDma6 mishandles bcr == 0, upper BCR bits, and psxM lower-bound underflow

- **Status**: `[ ] Open`
- **Location**: [psxdma.c:154-177](file:///Users/kbld/WiiSXRX/psxdma.c#L154-L177) (`psxdma.c`) — `psxDma6`
- **Details**: `psxDma6()` uses the raw 32-bit `bcr` as `while (bcr--)` without masking to 16 bits (`bcr & 0xffff`) or treating `0` as `0x10000` words (per PS1 OTC DMA hardware), and decrements `mem` without clamping to `psxM` boundaries or 4-byte alignment. If `bcr == 0`, the loop runs 0 times and line 176 (`mem++; *mem = SWAPu32(0xffffff);`) writes `0xffffff` out-of-bounds to `madr + 4`. If upper 16 bits of `bcr` are non-zero or `bcr * 4 > (madr & 0x1fffff)`, `*mem--` walks backward past the start of `psxM`.
- **Impact**: A 65536-entry OTC clear (`bcr == 0`) fails to clear the table and corrupts the word at `madr + 4`; non-zero upper `bcr` bits or an oversized count corrupts Wii/GameCube BSS memory below `psxM` and crashes the emulator.
- **Suggested Fix**: Mask `madr &= 0x1ffffc`, compute `u32 words = (bcr & 0xffff); if (words == 0) words = 0x10000;`, and index within `psxM` using `(madr & 0x1ffffc)` wrap-around (and stop/write `0xffffff` on the final word rather than `mem++` after a 0-iteration loop).

### BUG-007 — `[HIGH]` `[logic-bug]` psxHwWrite32 masks SIO_DATA value with 0xff before right-shifting, zeroing bytes 1-3

- **Status**: `[ ] Open`
- **Location**: [psxhw.c:492-500](file:///Users/kbld/WiiSXRX/psxhw.c#L492-L500) (`psxhw.c`) — `psxHwWrite32`
- **Details**: For 32-bit writes to SIO_DATA (`0x1f801040`), lines 494-496 mask `value` with `0xff` before right-shifting: `(value&0xff) >> 8`, `(value&0xff) >> 16`, and `(value&0xff) >> 24`, which always evaluate to `0`.
- **Impact**: Any 32-bit write to `0x1f801040` transmits `0x00` for bytes 1, 2, and 3 instead of the intended upper bytes, corrupting multi-byte controller/memory card SIO commands issued via 32-bit stores.
- **Suggested Fix**: Shift before masking: `(unsigned char)((value >> 8) & 0xff)`, `(unsigned char)((value >> 16) & 0xff)`, and `(unsigned char)((value >> 24) & 0xff)`.

### BUG-008 — `[HIGH]` `[emulation-accuracy]` doBranch() overwrites exception vector PC with branchPC when an exception occurs in a delay slot

- **Status**: `[ ] Open`
- **Location**: [psxinterpreter.c:278-332](file:///Users/kbld/WiiSXRX/psxinterpreter.c#L278-L332) (`psxinterpreter.c`) — `doBranch`
- **Details**: In `doBranch()`, line 329 unconditionally executes `psxRegs.pc = branchPC;` after executing the branch delay-slot instruction (`psxBSC[psxRegs.code >> 26]()`). If the delay-slot instruction raises an exception (such as `SYSCALL` or `MTC0`/`CTC0` triggering `psxTestSWInts()`), `psxException()` sets `psxRegs.pc` to `0x80000080`/`0xbfc00180` and shifts `CP0.Status` (disabling interrupts), after which `doBranch()` immediately overwrites `psxRegs.pc` with `branchPC`. Additionally, `branchPC` is a single global overwritten if a nested branch occurs in a delay slot.
- **Impact**: In interpreter mode, any `SYSCALL` or software interrupt triggered inside a branch delay slot completely skips the exception handler while leaving `CP0.Status` with interrupts disabled and `EPC`/`Cause` modified, hanging or crashing the emulated game.
- **Suggested Fix**: Track whether an exception occurred during the delay slot (e.g., check if `psxRegs.pc` was redirected by `psxException()`, or store a local `tar` and only assign `psxRegs.pc = tar` when no exception was raised in the delay slot).

### BUG-009 — `[HIGH]` `[emulation-accuracy]` LWC2 in branch delay slot is routed to GPR psxDelayTest and can be silently skipped

- **Status**: `[ ] Open`
- **Location**: [psxinterpreter.c:315-317](file:///Users/kbld/WiiSXRX/psxinterpreter.c#L315-L317) (`psxinterpreter.c`) — `doBranch`
- **Details**: In `doBranch()`, lines 315-317 handle `case 0x32: // LWC2` by calling `psxDelayTest(_Rt_, branchPC)`. However, `LWC2` loads into COP2 data register `CP2D.r[_Rt_]`, NOT general-purpose register `GPR.r[_Rt_]`. `psxTestLoadDelay()` tests whether the instruction at `branchPC` reads/writes GPR `_Rt_`; when it both reads and writes GPR `_Rt_` (e.g., `addiu $a0, $a0, 4` after `lwc2 $c2r4, 0($sp)`), `psxTestLoadDelay()` returns `1` (`delayReadWrite`), which skips executing the delay-slot instruction completely. (The PPC dynarec `ppc/pR3000A.c:681` also routes `LWC2` to `psxDelayTest`.)
- **Impact**: Any `LWC2` instruction placed in a branch delay slot whose COP2 register index `_Rt_` happens to match a GPR both read and written by the target instruction is silently skipped, corrupting GTE geometry/matrix data in both interpreter and dynarec modes.
- **Suggested Fix**: Do not call `psxDelayTest(_Rt_, branchPC)` for `LWC2` (`0x32`) against GPRs; execute `LWC2` normally (or implement a separate COP2 register delay test that checks COP2 instructions rather than GPRs).

### BUG-010 — `[HIGH]` `[emulation-accuracy]` Variable shifts psxSLLV/psxSRAV/psxSRLV fail to mask shift count by 0x1f on PowerPC

- **Status**: `[ ] Open`
- **Location**: [psxinterpreter.c:419-421](file:///Users/kbld/WiiSXRX/psxinterpreter.c#L419-L421) (`psxinterpreter.c`) — `psxSLLV / psxSRAV / psxSRLV`
- **Details**: `psxSLLV()`, `psxSRAV()`, and `psxSRLV()` shift `_rRt_` by unmasked `_u32(_rRs_)` instead of `_u32(_rRs_) & 0x1f`. On MIPS R3000A, variable shift instructions use only the low 5 bits of `rs` (`0..31`). On 32-bit PowerPC, `slw`/`sraw`/`srw` use the low 6 bits (`0..63`), returning `0` (or all sign bits for `sraw`) whenever `(rs & 0x20) != 0`. In C, shifting a 32-bit integer by `>= 32` is also Undefined Behavior.
- **Impact**: In interpreter mode on Wii/GameCube, any PS1 game executing `SLLV`/`SRAV`/`SRLV` with `rs >= 32` or a negative `rs` produces completely wrong results (`0` or `-1`) instead of shifting by `rs & 31`.
- **Suggested Fix**: Mask the shift count with `& 0x1f` in all three functions: `_u32(_rRs_) & 0x1f`.

### BUG-011 — `[HIGH]` `[endianness]` Big-endian signed 16-bit memory macros fail to sign-extend SWAP16 result

- **Status**: `[ ] Open`
- **Location**: [psxmem.h:30-117](file:///Users/kbld/WiiSXRX/psxmem.h#L30-L117) (`psxmem.h`) — `SWAP16 / SWAPs16 / psxRs16 / psxMs16 / PSXMs16`
- **Details**: On big-endian (`HW_RVL`/`HW_DOL`/`BIG_ENDIAN`), `SWAP16(v)` expands to `((((v)&0xff00)>>8) | (((v)&0xff)<<8))`, which evaluates to an `int` in `0..0xffff` (zero-extended, never negative). All signed 16-bit memory macros (`SWAPs16`, `psxMs16`, `psxPs16`, `psxRs16`, `psxHs16`, `PSXMs16`) wrap `SWAP16(...)` without casting the swapped result to `(s16)`. In particular, `ppc/pR3000A.c:1776` (`recLH`) uses `MapConst(_Rt_, psxRs16(addr))` to constant-fold signed halfword loads from BIOS ROM.
- **Impact**: Any negative 16-bit signed halfword constant-folded from BIOS ROM by the PPC dynarec (`recLH`), or read via `psxMs16`/`PSXMs16`/`SWAPs16`, is zero-extended (`0x00008000..0x0000ffff`) instead of sign-extended (`0xffff8000..0xffffffff`), corrupting signed arithmetic and comparisons.
- **Suggested Fix**: Cast the result to `(s16)` in `SWAPs16` and all signed 16-bit memory macros: `#define SWAPs16(v) ((s16)SWAP16((u16)(v)))` and `#define psxRs16(mem) ((s16)SWAP16(*(u16*)&psxR[(mem) & 0x7ffff]))` (and similarly for `psxMs16`, `psxPs16`, `psxHs16`, `PSXMs16`).

### BUG-012 — `[HIGH]` `[toolchain-compat]` SWAP16p and SWAP32p inline asm omit memory input operand/clobber under GCC 15 -Ofast -flto

- **Status**: `[ ] Open`
- **Location**: [psxmem.h:38-39](file:///Users/kbld/WiiSXRX/psxmem.h#L38-L39) (`psxmem.h`) — `SWAP16p / SWAP32p`
- **Details**: The PPC inline assembly macros `SWAP16p(ptr)` and `SWAP32p(ptr)` execute `lhbrx`/`lwbrx` with `"r" (__ptr)` as the sole input operand, without a memory input constraint (`"m" (*__ptr)`), without `volatile`, and without a `"memory"` clobber. Because GCC sees only the pointer address as input, modern GCC 15 with `-Ofast -flto` can treat the asm as pure, hoisting, reordering, or CSE-eliminating loads across writes or calls (such as `psxbios.c:2395` `bfreezel`: `*ptr = SWAP32p(ptr); bfreeze(ptr, 4); *ptr = SWAP32p(ptr);`).
- **Impact**: Under GCC 15 `-Ofast -flto`, the compiler can legally reorder or deduplicate `SWAP16p`/`SWAP32p` loads across memory writes or `bfreeze()` calls, causing silent data/savestate corruption in HLE BIOS freeze/font paths.
- **Suggested Fix**: Add a memory input operand (`"m" (*__ptr)`) to both `SWAP16p` and `SWAP32p` (or use `__builtin_bswap16(*(ptr))` / `__builtin_bswap32(*(ptr))`, which GCC compiles directly to `lhbrx`/`lwbrx` with full alias/memory tracking).

### BUG-013 — `[MEDIUM]` `[emulation-accuracy]` Unsigned underflow in psxRcntUpd when count > target and stale count reset in psxRcntWtarget

- **Status**: `[ ] Open`
- **Location**: [psxcounters.c:30-41,213-218](file:///Users/kbld/WiiSXRX/psxcounters.c#L30-L41) (`psxcounters.c`) — `psxRcntUpd / psxRcntWtarget`
- **Details**: In `psxRcntUpd()`, `(psxCounters[index].target - psxCounters[index].count)` underflows unsigned 32-bit arithmetic whenever `count > target` (producing a huge `Cycle` value ~`0x7fffffff` instead of wrapping through `0xffff`). Furthermore, `psxRcntWtarget()` calls `psxRcntUpd(index)` without first updating `psxCounters[index].count` to the current count, resetting elapsed counter progress back to the stale `count` value whenever `target` is written.
- **Impact**: Setting a counter value greater than its target or lowering a counter's target below its current count causes the next counter interrupt to stall for tens of seconds (unsigned wraparound) or resets elapsed counter ticks.
- **Suggested Fix**: Compute the delta with 16-bit wraparound: `u32 diff = (psxCounters[index].target > psxCounters[index].count) ? (psxCounters[index].target - psxCounters[index].count) : (0x10000 - psxCounters[index].count + psxCounters[index].target);` (or `((target - count) & 0xffff)` with `0` -> `0x10000`), and latch `psxCounters[index].count = psxRcntRcount(index);` in `psxRcntWtarget()` before calling `psxRcntUpd(index)`.

### BUG-014 — `[MEDIUM]` `[logic-bug]` psxRcntFreeze() fails to call psxRcntSet() on savestate load (leaving stale psxNextCounter)

- **Status**: `[ ] Open`
- **Location**: [psxcounters.c:92-101,244-251](file:///Users/kbld/WiiSXRX/psxcounters.c#L92-L101) (`psxcounters.c`) — `psxRcntFreeze / psxRcntInit`
- **Details**: On savestate load (`Mode == 0`), `psxRcntFreeze()` restores `psxCounters` from the savestate file but never calls `psxRcntSet()` to recompute `psxNextCounter` and `psxNextsCounter` from the newly loaded `psxRegs.cycle` and `psxCounters`. (Additionally, `psxRcntInit()` lines 92-101 forgets to call `psxRcntUpd(4)` when `SPU_async != NULL`, leaving counter 4's initial `Cycle` at `0`.)
- **Impact**: After loading a savestate, stale `psxNextCounter` and `psxNextsCounter` values from before the load can delay root counter, VSync, and `SPU_async` updates until `psxRegs.cycle` catches up to the stale deadline.
- **Suggested Fix**: Call `if (Mode == 0) psxRcntSet();` in `psxRcntFreeze()`, and call `if (cnts >= 5) psxRcntUpd(4);` in `psxRcntInit()` before `psxRcntSet()`.

### BUG-015 — `[MEDIUM]` `[logic-bug]` psxHwReset() zeroes psxH immediately after setting Config.Sio and Config.SpuIrq bits in IREG

- **Status**: `[ ] Open`
- **Location**: [psxhw.c:28-33](file:///Users/kbld/WiiSXRX/psxhw.c#L28-L33) (`psxhw.c`) — `psxHwReset`
- **Details**: `psxHwReset()` sets `0x80` (`Config.Sio`) and `0x200` (`Config.SpuIrq`) in `psxHu32ref(0x1070)` on lines 29-30, and then immediately calls `memset(psxH, 0, 0x10000)` on line 32, wiping both bits back to `0` since `psxHu32ref(0x1070)` aliases `psxH[0x1070]`.
- **Impact**: The initial SIO/SPU IRQ flags requested by `Config.Sio` and `Config.SpuIrq` on hardware reset are always erased immediately.
- **Suggested Fix**: Move `memset(psxH, 0, 0x10000);` before the `if (Config.Sio)` and `if (Config.SpuIrq)` lines.

### BUG-016 — `[MEDIUM]` `[emulation-accuracy]` psxHwRead32 and psxHwRead8 do not handle SIO_STAT (0x1f801044) and other SIO registers

- **Status**: `[ ] Open`
- **Location**: [psxhw.c:39-61,190-335](file:///Users/kbld/WiiSXRX/psxhw.c#L39-L61) (`psxhw.c`) — `psxHwRead8 / psxHwRead32`
- **Details**: SIO registers `0x1f801044` (`StatReg`), `0x1f801048` (`ModeReg`), `0x1f80104a` (`CtrlReg`), and `0x1f80104e` (`BaudReg`) are only handled in `psxHwRead16()`, not in `psxHwRead32()` or `psxHwRead8()`. Because `StatReg` lives in `sio.c` and is never written to `psxH[0x1044]`, any 32-bit or 8-bit read of `0x1f801044` falls through to `default: psxHu32(add)/psxHu8(add)` and always returns `0`.
- **Impact**: Any PS1 game or library polling `JOY_STAT` (`0x1f801044`) with a 32-bit `lw` or 8-bit `lb`/`lbu` never sees `TX_RDY`/`RX_RDY`/`TX_EMPTY` and hangs waiting for SIO readiness.
- **Suggested Fix**: Handle `0x1f801044` (returning `StatReg`), `0x1f801048` (`ModeReg`), `0x1f80104a` (`CtrlReg`), and `0x1f80104e` (`BaudReg`) in `psxHwRead32()` and `0x1f801044` in `psxHwRead8()`.

### BUG-017 — `[MEDIUM]` `[emulation-accuracy]` I_STAT (0x1f801070) write erroneously masks with I_MASK (0x1f801074), clearing masked pending IRQs

- **Status**: `[ ] Open`
- **Location**: [psxhw.c:404-515](file:///Users/kbld/WiiSXRX/psxhw.c#L404-L515) (`psxhw.c`) — `psxHwWrite16 / psxHwWrite32`
- **Details**: Writes to `I_STAT` (`0x1f801070`) in `psxHwWrite16()` (line 404) and `psxHwWrite32()` (line 515) execute `psxHu32ref(0x1070) &= SWAPu32((psxHu32(0x1074) & value))` (and the 16-bit equivalent). On PS1 hardware, acknowledging `I_STAT` only ANDs with `value` (`I_STAT &= value`); ANDing with `I_MASK` (`0x1074`) erroneously clears any pending `I_STAT` flags whose corresponding `I_MASK` bits are currently `0`.
- **Impact**: Games that poll a masked-off `I_STAT` bit (such as VBlank) or temporarily mask one IRQ while acknowledging another have the masked IRQ's pending status bit wiped out, causing missed VBlanks, lost interrupts, or hangs.
- **Suggested Fix**: Change line 404 to `psxHu16ref(0x1070) &= SWAPu16(value);` and line 515 to `psxHu32ref(0x1070) &= SWAPu32(value);`.

### BUG-018 — `[MEDIUM]` `[emulation-accuracy]` DMA_INTERRUPT ignores DICR master enable (bit 23) and never sets master IRQ flag (bit 31)

- **Status**: `[ ] Open`
- **Location**: [psxhw.h:56-61](file:///Users/kbld/WiiSXRX/psxhw.h#L56-L61) (`psxhw.h`) — `DMA_INTERRUPT`
- **Details**: `DMA_INTERRUPT(n)` checks only channel enable bit `1 << (16 + n)` in `HW_DMA_ICR` before asserting `I_STAT` bit 3 (`0x08`), ignoring the Master DMA IRQ Enable bit (bit 23, `0x00800000`). It also never updates the Master DMA IRQ Flag (bit 31, `0x80000000`) in `HW_DMA_ICR`.
- **Impact**: DMA interrupts fire even when master DMA IRQ enable (bit 23) is disabled, and games that inspect DICR bit 31 to test for an active DMA interrupt always read `0`.
- **Suggested Fix**: Check `(SWAPu32(HW_DMA_ICR) & (1 << (16 + n)))` to set channel flag `1 << (24 + n)`, and only set bit 31 and raise `I_STAT |= 8` when bit 23 (`0x00800000`) is also enabled (and wrap the macro in `do { ... } while (0)`). Also update bit 31 on `0x1f8010f4` writes in `psxhw.c:634-635`.

### BUG-019 — `[MEDIUM]` `[emulation-accuracy]` psxTestLoadDelay uses wrong REGIMM opcodes (missing BGEZ/BGEZAL) and switches COP0 on _tFunct_ instead of _tRs_

- **Status**: `[ ] Open`
- **Location**: [psxinterpreter.c:156-205](file:///Users/kbld/WiiSXRX/psxinterpreter.c#L156-L205) (`psxinterpreter.c`) — `psxTestLoadDelay`
- **Details**: `psxTestLoadDelay()` (called by both interpreter `doBranch` and PPC dynarec `ppc/pR3000A.c`) has two decoding bugs: (1) under `case 0x01: // REGIMM` (lines 158-159), it matches `case 0x00: case 0x02: case 0x10: case 0x12:` instead of `0x00` (`BLTZ`), `0x01` (`BGEZ`), `0x10` (`BLTZAL`), and `0x11` (`BGEZAL`), completely missing `BGEZ` and `BGEZAL` (and ignoring `$ra`/`r31` writes on `BLTZAL`/`BGEZAL`); (2) under `case 0x10: // COP0` (line 190), it switches on `_tFunct_` instead of `_tRs_`, causing `MTC0` (`rs=4`) and `CTC0` (`rs=6`) — which have `_tFunct_ == 0` — to falsely match `case 0x00:` (`MFC0`) and return `3` (write) instead of `2` (read).
- **Impact**: Load delay slots across branches targeting `BGEZ`, `BGEZAL`, `MTC0`, or `CTC0` are misclassified in both interpreter and dynarec modes, delivering the newly loaded value instead of the delayed old value.
- **Suggested Fix**: Change REGIMM cases to `0x00`, `0x01`, `0x10`, `0x11` (handling `reg == 31` for `0x10`/`0x11`), and switch on `_tRs_` instead of `_tFunct_` inside `case 0x10: // COP0`.

### BUG-020 — `[MEDIUM]` `[emulation-accuracy]` psxDIV/psxDIVU lack INT32_MIN/-1 guard (UB) and R3000A divide-by-zero LO/HI semantics

- **Status**: `[ ] Open`
- **Location**: [psxinterpreter.c:365-377](file:///Users/kbld/WiiSXRX/psxinterpreter.c#L365-L377) (`psxinterpreter.c`) — `psxDIV / psxDIVU`
- **Details**: `psxDIV()` performs `_i32(_rRs_) / _i32(_rRt_)` and `%` without guarding against `INT32_MIN / -1` (`0x80000000 / 0xffffffff`), which is signed overflow Undefined Behavior in C and does not produce the R3000A result (`LO = 0x80000000, HI = 0`) on PowerPC `divw`. In addition, both `psxDIV()` and `psxDIVU()` leave `LO` and `HI` unchanged when dividing by `0`, whereas R3000A sets `HI = rs, LO = (rs >= 0) ? -1 : 1` for `DIV` and `HI = rs, LO = 0xffffffff` for `DIVU`.
- **Impact**: In interpreter mode, PS1 games that divide by zero or divide `0x80000000` by `-1` receive stale or undefined `LO`/`HI` values instead of hardware-accurate R3000A results.
- **Suggested Fix**: Handle `rt == 0` in both `psxDIV` and `psxDIVU` per the R3000A spec, and handle `rs == (s32)0x80000000 && rt == -1` explicitly in `psxDIV` (`LO = 0x80000000; HI = 0;`).

### BUG-021 — `[MEDIUM]` `[emulation-accuracy]` psxBGEZAL and psxBLTZAL fail to unconditionally link \$ra when branch is not taken

- **Status**: `[ ] Open`
- **Location**: [psxinterpreter.c:398-405](file:///Users/kbld/WiiSXRX/psxinterpreter.c#L398-L405) (`psxinterpreter.c`) — `psxBGEZAL / psxBLTZAL`
- **Details**: `RepZBranchLinki32(op)` only executes `_SetLink(31)` inside `if (_i32(_rRs_) op 0) { ... }`. Per the MIPS I / R3000A specification, `BGEZAL` and `BLTZAL` unconditionally store `PC + 8` in `$ra` (`r31`) regardless of whether the branch condition is true.
- **Impact**: In interpreter mode, any code relying on untaken `BGEZAL`/`BLTZAL` to set `$ra` (such as the standard MIPS `bltzal $zero, label` PC-capture idiom) leaves `$ra` unchanged, causing wrong return addresses or crashes.
- **Suggested Fix**: Evaluate the branch condition first (in case `_Rs_ == 31`), unconditionally execute `_SetLink(31)`, and then call `doBranch(_BranchTarget_)` if the condition was true.

### BUG-022 — `[MEDIUM]` `[emulation-accuracy]` psxRFE() does not set psxRegs.interrupt |= 0x80000000 to re-check pending hardware IRQs

- **Status**: `[ ] Open`
- **Location**: [psxinterpreter.c:456-460](file:///Users/kbld/WiiSXRX/psxinterpreter.c#L456-L460) (`psxinterpreter.c`) — `psxRFE`
- **Details**: `psxRFE()` (called by both interpreter and PPC dynarec via `REC_FUNC(RFE)`) restores `CP0.Status` bits 3:0 from bits 5:2 (re-enabling `IEc`) without setting `psxRegs.interrupt |= 0x80000000`. Because `psxBranchTest()` (`r3000a.c:147-150`) clears bit 31 of `psxRegs.interrupt` even when `psxTestHWInts()` could not deliver an IRQ due to `IEc == 0`, any hardware IRQ that arrived during an ISR or remained pending in `I_STAT & I_MASK` is not checked when returning via `jr $k0; rfe`.
- **Impact**: Pending hardware interrupts in `I_STAT & I_MASK` can be delayed or missed upon returning from an ISR until an unrelated future interrupt event sets bit 31 of `psxRegs.interrupt`.
- **Suggested Fix**: Set `psxRegs.interrupt |= 0x80000000;` inside `psxRFE()` (consistent with `MTC0` Status at line 651).

### BUG-023 — `[MEDIUM]` `[emulation-accuracy]` delayRead() calls psxBranchTest() before executing delayed instruction and clobbers registers on interrupts or nested branches

- **Status**: `[ ] Open`
- **Location**: [psxinterpreter.c:53-71](file:///Users/kbld/WiiSXRX/psxinterpreter.c#L53-L71) (`psxinterpreter.c`) — `delayRead`
- **Details**: `delayRead()` calls `psxBranchTest()` on line 64 before executing the first instruction at `bpc` with `rold` (lines 66-68). If `psxBranchTest()` triggers a hardware interrupt (`psxException`), `psxRegs.pc` is redirected to `0x80000080`/`0xbfc00180`; lines 66-68 then execute the first instruction of the ISR with `GPR.r[reg] = rold` and overwrite `GPR.r[reg] = rnew` afterwards. Furthermore, if the target instruction at `bpc` is itself a branch/jump, `execI()` runs the entire nested branch and its delay slot with `GPR.r[reg] = rold`, and line 68 then clobbers `GPR.r[reg]` back to `rnew` even if the nested delay slot wrote `reg`.
- **Impact**: When an interrupt coincides with a branch-delay load whose target reads the loaded register, or when the branch target is itself a branch, register state is corrupted inside the ISR or across the nested branch in both interpreter and dynarec modes.
- **Suggested Fix**: Execute the target instruction at `bpc` (with `rold` visible and `rnew` committed immediately after that single instruction, before any nested delay slot) before calling `psxBranchTest()`, or skip the `rold`/`execI`/`rnew` sequence if `psxBranchTest()` altered `psxRegs.pc`.

### BUG-024 — `[MEDIUM]` `[logic-bug]` psxMemReset() fails to reset writeok and restore psxMemWLUT after cache isolation

- **Status**: `[ ] Open`
- **Location**: [psxmem.c:102-138,284-298](file:///Users/kbld/WiiSXRX/psxmem.c#L102-L138) (`psxmem.c`) — `psxMemReset`
- **Details**: `psxMemReset()` clears `psxM`, `psxP`, and `psxR`, but never resets `static int writeok = 1;` or restores the RAM entries (`0x0000..0x007f`, `0x8000..0x807f`, `0xa000..0xa07f`) of `psxMemWLUT` if cache isolation (`0x800`/`0x804` written to `0xfffe0130`) had zeroed them prior to reset.
- **Impact**: If a reset or game reload occurs while `writeok == 0`, all subsequent writes to PSX RAM are silently discarded until `0x1e988` is written to `0xfffe0130`, completely breaking execution (especially under HLE BIOS, which never writes `0xfffe0130`).
- **Suggested Fix**: Reset `writeok = 1;` and restore `psxMemWLUT` entries for `0x0000..0x007f`, `0x8000..0x807f`, and `0xa000..0xa07f` inside `psxMemReset()`.

### BUG-025 — `[MEDIUM]` `[emulation-accuracy]` Missing KSEG0/KSEG1 mirrors for scratchpad, hardware I/O (0x9f80/0xbf80), and BIOS ROM (0x1fc0/0x9fc0)

- **Status**: `[ ] Open`
- **Location**: [psxmem.c:78-98,140-264](file:///Users/kbld/WiiSXRX/psxmem.c#L78-L98) (`psxmem.c`) — `psxMemInit / psxMemRead8 / psxMemRead16 / psxMemRead32 / psxMemWrite8 / psxMemWrite16 / psxMemWrite32`
- **Details**: `psxMemRead8/16/32` and `psxMemWrite8/16/32` only check `t == 0x1f80` for scratchpad and hardware I/O registers, omitting the KSEG0 (`0x9f80xxxx`) and KSEG1 (`0xbf80xxxx`) mirrors. Similarly, `psxMemInit()` only maps `0xbfc0..0xbfc7` in `psxMemRLUT`, omitting the KUSEG (`0x1fc0xxxx`) and KSEG0 (`0x9fc0xxxx`) BIOS ROM mirrors.
- **Impact**: PS1 games or homebrew accessing scratchpad via `0x9f80xxxx`, hardware registers via `0xbf80xxxx`, or BIOS ROM via `0x1fc0xxxx`/`0x9fc0xxxx` read `0` and have writes silently ignored.
- **Suggested Fix**: Map `0x1fc0..0x1fc7` and `0x9fc0..0x9fc7` to `psxR` in `psxMemRLUT`, and check `(t & 0x1fff) == 0x1f80` (with `(mem & 0xffff) < 0x1000` for scratchpad and `0x1f800000 | (mem & 0xffff)` passed to `psxHw*`) in `psxMemRead*`/`psxMemWrite*`.

### BUG-026 — `[MEDIUM]` `[emulation-accuracy]` Unchecked NULL dereference on EPC in psxException() and corrupted CP0.Cause bit handling

- **Status**: `[ ] Open`
- **Location**: [r3000a.c:79-109](file:///Users/kbld/WiiSXRX/r3000a.c#L79-L109) (`r3000a.c`) — `psxException / MTC0 / psxTestSWInts`
- **Details**: In `r3000a.c:103-106`, `psxException()` dereferences `PSXMu32(psxRegs.CP0.n.EPC)` without checking if `PSXM(psxRegs.CP0.n.EPC)` is `NULL` (and modifies `PSXMu32ref` without calling `psxCpu->Clear`). Additionally, `psxException()` line 81 overwrites `psxRegs.CP0.n.Cause = code;` (discarding pending software interrupt bits `0x300`), while `MTC0` case 13 (`psxinterpreter.c:655`) writes `val & ~(0xfc00)` instead of restricting writes to the only writable `Cause` bits (`0x0300`), allowing software to corrupt read-only `ExcCode`/`BD` fields that `psxTestSWInts()` then passes verbatim to `psxException()`.
- **Impact**: An exception occurring with an unmapped `EPC` causes a NULL dereference crash when `!Config.HLE`; software interrupts (`CP0.Cause` bits 8-9) can be lost across hardware/syscall exceptions or dispatched with a corrupted `ExcCode`.
- **Suggested Fix**: Check `PSXM(psxRegs.CP0.n.EPC) != NULL` before reading/modifying `EPC` in `psxException()` (and call `psxCpu->Clear` if modified), preserve `Cause & 0x300` in `psxException()`, restrict `MTC0` Cause writes in `psxinterpreter.c:655` to `(psxRegs.CP0.n.Cause & ~0x0300) | (val & 0x0300)`, and pass `psxRegs.CP0.n.Cause & 0x0300` (ExcCode 0) in `psxTestSWInts()`.

### BUG-027 — `[LOW]` `[memory-safety]` psxMemPointer() indexes psxH with unmasked mem (0x1f800xxx), returning a ~504 MB OOB pointer

- **Status**: `[ ] Open`
- **Location**: [psxmem.c:310-326](file:///Users/kbld/WiiSXRX/psxmem.c#L310-L326) (`psxmem.c`) — `psxMemPointer`
- **Details**: When `t == 0x1f80 && mem < 0x1f801000`, `psxMemPointer()` returns `(void *)&psxH[mem]` instead of `(void *)&psxH[mem & 0xffff]`, adding `0x1f800000` (~504 MB) out-of-bounds past the 64 KB `psxH` buffer. (Currently unused in the tree.)
- **Impact**: Any future caller invoking `psxMemPointer()` on a scratchpad address receives a wild out-of-bounds pointer ~504 MB past `psxH`, causing an immediate crash or arbitrary memory corruption.
- **Suggested Fix**: Return `(void *)&psxH[mem & 0xffff]` (or `&psxH[mem & 0xfff]`) on line 316.

### BUG-028 — `[LOW]` `[logic-bug]` Extra unmatched closing parenthesis in psxMu8 macro definition

- **Status**: `[ ] Open`
- **Location**: [psxmem.h:56-56](file:///Users/kbld/WiiSXRX/psxmem.h#L56-L56) (`psxmem.h`) — `psxMu8`
- **Details**: `#define psxMu8(mem) (*(u8*)&psxM[(mem) & 0x1fffff]))` has an extra unmatched closing parenthesis `)` at the end. (Currently unused in the tree.)
- **Impact**: Any code attempting to use `psxMu8(mem)` fails to compile with a syntax error.
- **Suggested Fix**: Remove the extra trailing `)`: `#define psxMu8(mem) (*(u8*)&psxM[(mem) & 0x1fffff])`.

---

## 2. PowerPC Dynamic Recompiler (Dynarec)

**Files reviewed (8)** · **Bugs: 21** (Critical: 2, High: 10, Medium: 6, Low: 3)

### BUG-029 — `[CRITICAL]` `[memory-safety]` recClear NULL/low-memory memset, unaligned JIT pointer corruption, and recRAM buffer overflow

- **Status**: `[ ] Open`
- **Location**: [pR3000A.c:1050-1052](file:///Users/kbld/WiiSXRX/ppc/pR3000A.c#L1050-L1052) (`ppc/pR3000A.c`) — `recClear`
- **Details**: recClear() unconditionally computes memset((void*)PC_REC(Addr), 0, Size * 4) where PC_REC(x) = psxRecLUT[x >> 16] + (x & 0xffff). First, allocMem() leaves psxRecLUT[0x1f00] (parallel port, which IS mapped in psxMemWLUT) and all unmapped regions as 0; writes to 0x1f00xxxx or writes while !writeok (psxmem.c:220,244,269,275) cause recClear() to memset address 0x0000xxxx (NULL/low-memory overwrite). Similarly, execute() (line 1032), iJump() (line 789), and iBranch() (line 864) dereference PC_REC(pc) without checking psxRecLUT[pc >> 16] != 0. Second, psxMemWrite16 (psxmem.c:244) calls Clear(mem & ~1, 1); when mem & 3 == 2, recClear() zeroes bytes 2..5 of the 4-byte entry, leaving a corrupted non-zero half-zeroed PPC function pointer (e.g. 0x805A0000) in recRAM. Third, DMA clears (cdrom.c:1072, psxdma.c:64,102) crossing the 2MB recRAM boundary overflow recRAM[0x200000] into adjacent BSS (recROM).
- **Impact**: Guaranteed DSI crash on writes to parallel port / unmapped pages with cache isolated, arbitrary code execution / crash from half-zeroed JIT function pointers after unaligned 16-bit writes to code pages, and BSS buffer overflow on wrapping DMA clears.
- **Suggested Fix**: In recClear(), align Addr &= ~3 (adjusting Size if spanning words), iterate in 64KB chunks while clamping within mapped pages, and skip any page where psxRecLUT[page] == 0. Also check psxRecLUT[pc >> 16] != 0 in execute(), iJump(), and iBranch() before dereferencing PC_REC().

### BUG-030 — `[CRITICAL]` `[dynarec]` Unmasked variable shift counts in recSLLV/recSRLV/recSRAV emit illegal PPC opcodes and wrong 6-bit PPC shifts

- **Status**: `[ ] Open`
- **Location**: [pR3000A.c:2163-2200](file:///Users/kbld/WiiSXRX/ppc/pR3000A.c#L2163-L2200) (`ppc/pR3000A.c`) — `recSLLV / recSRLV / recSRAV`
- **Details**: recSLLV, recSRLV, and recSRAV fail to mask the shift count in Rs to 5 bits (& 0x1F) as required by MIPS R3000A. In the register-register path (lines 2172, 2185, 2198), PowerPC slw/srw/sraw inspect the low 6 bits of the shift register (0..63), returning 0 (for slw/srw) or all sign bits (for sraw) whenever bit 5 of Rs is set instead of shifting by Rs & 0x1F. In the constant-Rs path (lines 2170, 2183, 2196), unmasked iRegs[_Rs_].k is passed to SLWI/SRWI/SRAWI, whose underlying RLWINM/SRAWI macros in ppc/ppc_mnemonics.h (lines 337-373) do not mask SHIFT or (31 - SHIFT) to 5 bits; any constant Rs >= 32 overflows into the rA/rS/opcode fields (and negative (31 - _shift) << 1 ORs 0xFFFFFFFF into the instruction word), emitting corrupted/illegal PPC opcodes. In the both-constant path (lines 2168, 2181, 2194), shifting by >= 32 is C undefined behavior.
- **Impact**: Emits illegal/corrupted PowerPC machine instructions (crashing the Wii/GC with Program/DSI exception or clobbering arbitrary registers) whenever Rs is a compile-time constant >= 32, and computes completely wrong shift results whenever runtime Rs has bit 5 set (Rs & 0x20 != 0).
- **Suggested Fix**: Mask shift amounts to 5 bits in all three paths: use (iRegs[_Rs_].k & 0x1F) in both constant paths, and in the dynamic register path emit RLWINM(0, GetHWReg32(_Rs_), 0, 27, 31) before SLW/SRW/SRAW with r0 as the shift operand. Also mask SHIFT/START/END with & 0x1F in RLWINM and SRAWI in ppc/ppc_mnemonics.h.

### BUG-031 — `[HIGH]` `[emulation-accuracy]` recSLTIU zero-extends instead of sign-extending the immediate before unsigned comparison

- **Status**: `[ ] Open`
- **Location**: [pR3000A.c:1134-1148](file:///Users/kbld/WiiSXRX/ppc/pR3000A.c#L1134-L1148) (`ppc/pR3000A.c`) — `recSLTIU`
- **Details**: MIPS R3000A SLTIU sign-extends its 16-bit immediate to 32 bits before performing an unsigned comparison: (u32)Rs < (u32)(s32)(s16)imm (as in psxinterpreter.c:344). recSLTIU gets both paths wrong: the constant path (line 1139) compares iRegs[_Rs_].k < _ImmU_ (zero-extended 0..0xFFFF), and the dynamic path (line 1142) emits CMPLWI(GetHWReg32(_Rs_), _Imm_), which is PowerPC cmplwi and always zero-extends its 16-bit immediate in hardware regardless of C type.
- **Impact**: For any SLTIU instruction with a negative immediate (0x8000..0xFFFF, e.g. sltiu \$v0, \$a0, -1), comparisons against values in [0x8000, 0xFFFF7FFF] (including all normal PS1 RAM pointers) produce the inverted boolean result, breaking game logic and bounds checks.
- **Suggested Fix**: In the constant path use iRegs[_Rs_].k < (u32)(s32)_Imm_. In the dynamic path, use CMPLWI only when _Imm_ >= 0; when _Imm_ < 0, emit LI(0, _Imm_) (which sign-extends to 32 bits) followed by CMPLW(GetHWReg32(_Rs_), 0).

### BUG-032 — `[HIGH]` `[dynarec]` Power-of-two constant multiply optimization in recMULT/recMULTU computes HI off by one bit

- **Status**: `[ ] Open`
- **Location**: [pR3000A.c:1450-1459, 1516-1525](file:///Users/kbld/WiiSXRX/ppc/pR3000A.c#L1450-L1459) (`ppc/pR3000A.c`) — `recMULT / recMULTU`
- **Details**: In the power-of-two constant multiply fast path of recMULT (lines 1450-1459) and recMULTU (lines 1516-1525), when multiplying by k = 1 << shift (shift in 0..29), HI is computed using right-shift amount (31 - shift) instead of (32 - shift): SRAWI(PutHWReg32(REG_HI), GetHWReg32(r), 31-shift) in recMULT and SRWI(PutHWReg32(REG_HI), GetHWReg32(r), 31-shift) in recMULTU. For shift >= 1 (k = 2, 4, 8, ...), the upper 32 bits of the 64-bit product r * (1 << shift) is r >> (32 - shift), so shifting by 31 - shift produces twice the true HI value. Additionally, in recMULTU for shift == 0 (k == 1), HI must be 0, whereas SRWI(..., 31) sets HI to r >> 31 (1 whenever bit 31 of r is set).
- **Impact**: Every signed or unsigned multiply by a constant power of two produces an incorrect HI register value (2x too large for k >= 2, or 1 instead of 0 for unsigned k == 1), directly breaking fixed-point math in PS1 games (as even noted by the author's FIXME comment for Gran Turismo's wrong-way marker on line 1412).
- **Suggested Fix**: Handle shift == 0 specially (recMULT: SRAWI(REG_HI, r, 31); recMULTU: MapConst(REG_HI, 0)). For shift > 0, shift right by (32 - shift) instead of (31 - shift).

### BUG-033 — `[HIGH]` `[dynarec]` recMULTU/recDIV/recDIVU run isPsxRegUsed on fall-through PC when in a branch/jump delay slot, dropping HI/LO writes

- **Status**: `[ ] Open`
- **Location**: [pR3000A.c:1513-1514, 1560, 1616](file:///Users/kbld/WiiSXRX/ppc/pR3000A.c#L1513-L1514) (`ppc/pR3000A.c`) — `recMULTU / recDIV / recDIVU`
- **Details**: recMULTU (lines 1513-1514), recDIV (line 1560), and recDIVU (line 1616) call isPsxRegUsed(pc, REG_HI) (and REG_LO for recMULTU) without checking whether the instruction is executing inside a branch or jump delay slot (branch != 0). In a delay slot, pc points to the sequential address immediately following the delay slot rather than the branch/jump target (branchPC or TARGET). isPsxRegUsed(pc, ...) therefore scans unrelated code after the jump (such as the next function or unmapped padding where PSXM(pc) == NULL returns REGUSE_WRITE). If that unrelated code writes HI/LO before reading it, isPsxRegUsed() returns 0 and the recompiler omits computing HI (and LO for recMULTU).
- **Impact**: When MULTU, DIV, or DIVU appears in a branch/jump delay slot and the sequential code after the delay slot overwrites HI/LO, the recompiler skips generating the HI (or LO) computation even though the branch target reads it via MFHI/MFLO, corrupting arithmetic results.
- **Suggested Fix**: When branch != 0, bypass isPsxRegUsed(pc, ...) and unconditionally set usehi = 1 (and uselo = 1 in recMULTU), matching the workaround already present in recMULT (lines 1446-1447).

### BUG-034 — `[HIGH]` `[dynarec]` Broken power-of-two codegen (stale carry, off-by-one mask, wrong signed remainder) and const div-by-zero UB in recDIV/recDIVU

- **Status**: `[ ] Open`
- **Location**: [pR3000A.c:1554-1569, 1610-1625](file:///Users/kbld/WiiSXRX/ppc/pR3000A.c#L1554-L1569) (`ppc/pR3000A.c`) — `recDIV / recDIVU`
- **Details**: The power-of-two constant division fast paths in recDIV (lines 1562-1569) and recDIVU (lines 1618-1624) contain three codegen bugs plus compile-time divide-by-zero UB: (1) Both recDIV (line 1568) and recDIVU (line 1623) emit RLWINM(PutHWReg32(REG_HI), GetHWReg32(_Rs_), 0, (31-shift), 31) for remainder, which in PPC bit numbering (0=MSB, 31=LSB) keeps 32-(31-shift) = shift+1 bits instead of shift bits (off by one, e.g. Rs % 4 computes Rs & 7, and Rs % 1 computes Rs & 1); (2) in recDIV, bit-masking yields an unsigned modulo instead of signed remainder for negative Rs (e.g. -5 % 4 must be -1, not positive); (3) in recDIV when shift == 0 (Rt == 1), SRAWI(..., 0) expands to MR (ADDI), which does NOT update XER[CA], so the immediately following ADDZE adds a stale carry bit from an unrelated earlier instruction (randomly giving Rs + 1 instead of Rs / 1); (4) constant folding on lines 1554-1558 and 1610-1614 executes C / and % without checking Rt != 0 (or INT32_MIN / -1 in recDIV), triggering compile-time UB.
- **Impact**: Produces wrong remainders (HI) for all divisions by constant powers of two, wrong signed remainders for negative dividends, sporadic off-by-one quotients when dividing by constant 1, and undefined behavior when folding constant division by zero or INT32_MIN / -1.
- **Suggested Fix**: For shift == 0, emit MapCopy(REG_LO, _Rs_) and MapConst(REG_HI, 0) without ADDZE. For shift > 0, use RLWINM(..., 0, 32 - shift, 31) in recDIVU, and in recDIV compute signed remainder as SLWI(REG_HI, REG_LO, shift); SUB(REG_HI, _Rs_, REG_HI). Guard constant folding against iRegs[_Rt_].k == 0 (and INT32_MIN / -1 in recDIV).

### BUG-035 — `[HIGH]` `[dynarec]` MoveHWRegToCPUReg leaks HWUSAGE_RESERVED onto relocated registers, exhausting register allocator slots

- **Status**: `[ ] Open`
- **Location**: [pR3000A.c:239-263](file:///Users/kbld/WiiSXRX/ppc/pR3000A.c#L239-L263) (`ppc/pR3000A.c`) — `MoveHWRegToCPUReg`
- **Details**: ReserveArgs() (lines 298-306) sets HWUSAGE_RESERVED | HWUSAGE_HARDWIRED | HWUSAGE_ARG on the HWRegisters entries currently assigned to PPC r3..r(3+args-1). When a PSX register already occupies r3 (which routinely happens immediately after recLW/recLHU/recLBU because they map _Rt_ to r3 via SetDstCPUReg(3)) and the next instruction prepares arguments via PutHWRegSpecial(ARG1) -> MoveHWRegToCPUReg(3, index), line 248 executes HWRegisters[dstreg].usage &= ~(HWUSAGE_HARDWIRED | HWUSAGE_ARG), clearing HWUSAGE_ARG while leaving HWUSAGE_RESERVED set on the relocated PSX register (now moved to a non-volatile PPC register). Because HWUSAGE_ARG was cleared, ReleaseArgs() never clears HWUSAGE_RESERVED, permanently pinning that non-volatile register for the rest of the block.
- **Impact**: Repeated load/store sequences (e.g., lw \$v0, 0(\$a0); lw \$v1, 4(\$v0) or lw \$v0, ...; sw \$v0, ...) leak HWUSAGE_RESERVED onto non-volatile PPC registers until the allocator exhausts free non-volatile registers, forcing thrashing onto volatile registers or causing GetFreeHWReg() to overwrite a reserved register.
- **Suggested Fix**: In MoveHWRegToCPUReg(), clear HWUSAGE_RESERVED when clearing HWUSAGE_ARG on dstreg: if (HWRegisters[dstreg].usage & HWUSAGE_ARG) HWRegisters[dstreg].usage &= ~(HWUSAGE_RESERVED | HWUSAGE_HARDWIRED | HWUSAGE_ARG); else HWRegisters[dstreg].usage &= ~HWUSAGE_HARDWIRED;.

### BUG-036 — `[HIGH]` `[emulation-accuracy]` recMTC0 to Status/Cause in a branch/jump delay slot calls iRet() early and drops the branch/jump

- **Status**: `[ ] Open`
- **Location**: [pR3000A.c:2606-2618](file:///Users/kbld/WiiSXRX/ppc/pR3000A.c#L2606-L2618) (`ppc/pR3000A.c`) — `recMTC0`
- **Details**: When MTC0 writes CP0 Status (\$12) or Cause (\$13), recMTC0() unconditionally writes fall-through pc into psxRegs.pc, calls psxTestSWInts(), sets branch = 2, and calls iRet() (which emits Return()). When mtc0 \$rt, \$12 or mtc0 \$rt, \$13 executes inside a branch or jump delay slot (e.g., jr \$k0; mtc0 \$t0, \$12), recMTC0() returns to execute() before the enclosing SetBranch()/iJump()/iBranch() can write the branch target into psxRegs.pc, making the branch-target epilogue unreachable dead code.
- **Impact**: Any branch or jump whose delay slot contains mtc0 to Status (\$12) or Cause (\$13) is silently dropped and execution falls through to the instruction after the delay slot instead of jumping to the target.
- **Suggested Fix**: Check if (branch) before emitting the early block termination in recMTC0(): in a delay slot, update CP0.r[_Rd_] and set psxRegs.interrupt |= 0x80000000 (for _Rd_ == 12), deferring psxRegs.pc update and block exit to the enclosing branch/jump handler (and handling software interrupts with bd = 1 if triggered).

### BUG-037 — `[HIGH]` `[memory-safety]` Potential recMem buffer overflow in 500-instruction loop and guaranteed NULL dereference after recError()

- **Status**: `[ ] Open`
- **Location**: [pR3000A.c:2768-2787](file:///Users/kbld/WiiSXRX/ppc/pR3000A.c#L2768-L2787) (`ppc/pR3000A.c`) — `recRecompile`
- **Details**: recRecompile() checks if (((u32)ppcPtr - (u32)recMem) >= (RECMEM_SIZE - 0x10000)) only once before entering the 500-instruction compilation loop (line 2769), with no bounds check inside the loop. A 500-instruction block containing heavy instructions (e.g. REC_FUNC/CP2_FUNC/memory ops with register flushes emitting ~40+ PPC instructions = 160+ bytes each) can exceed 0x10000 bytes (64KB) and overflow recMem[] into recRAM[] in BSS. Furthermore, on line 2784, if (p == NULL) recError(); does not return/abort (SysRunGui() in GamecubeMain.cpp:771 is an empty stub), so line 2785 immediately dereferences NULL *(u32 *)p.
- **Impact**: Large basic blocks near the end of recMem can overflow into recRAM (corrupting the JIT LUT with PPC code), and recompiling from an unmapped PS1 PC immediately crashes with a NULL pointer dereference.
- **Suggested Fix**: Check remaining recMem space inside the compilation loop (stopping the block early before approaching RECMEM_SIZE) and return immediately after recError() when p == NULL (instead of falling through to dereference p).

### BUG-038 — `[HIGH]` `[dynarec]` FlushPsxReg32 queries nextPsxRegUse(pc - 4) instead of pc, silently dropping writes from the 500th instruction of a block

- **Status**: `[ ] Open`
- **Location**: [pR3000A.c:352-357, 2782-2798](file:///Users/kbld/WiiSXRX/ppc/pR3000A.c#L352-L357) (`ppc/pR3000A.c`) — `FlushPsxReg32 / recRecompile`
- **Details**: In recRecompile(), pc is incremented by 4 before compiling each instruction, so pc - 4 is the just-compiled instruction and pc is the next instruction. When a non-branching block terminates at the 500-instruction limit (count == 500, branch == 0), line 2795 calls iFlushRegs(pc). Even when iFlushReg(pc, reg) determines that the next block at pc reads reg and calls FlushHWReg() -> FlushPsxReg32(), FlushPsxReg32() line 353 ignores nextpc and calls nextPsxRegUse(pc - 4, reg), inspecting instruction #500 itself. For any instruction #500 that writes reg without reading it (addiu, lui, lw, addu, sll, mfhi, mult, etc.), nextPsxRegUse(pc - 4, reg) immediately returns REGUSE_WRITE, causing FlushPsxReg32() to skip STW and silently drop the register update.
- **Impact**: Whenever a basic block hits the 500-instruction limit and its 500th instruction writes a register without also reading it, that register's new value is never flushed to psxRegs.GPR, silently corrupting CPU state at the block boundary.
- **Suggested Fix**: Pass the liveness start PC into FlushPsxReg32 (or unconditionally emit STW when called from iFlushReg after iFlushReg has already performed the nextPsxRegUse(nextpc, reg) check, or use pc rather than pc - 4 once the current instruction has finished compiling).

### BUG-039 — `[HIGH]` `[dynarec]` CP2_FUNCNC omits FlushAllHWReg before C calls (clobbering volatile special regs) and omits << 2 in cop2readypc

- **Status**: `[ ] Open`
- **Location**: [pR3000A.c:978-986](file:///Users/kbld/WiiSXRX/ppc/pR3000A.c#L978-L986) (`ppc/pR3000A.c`) — `CP2_FUNCNC`
- **Details**: Unlike CP2_FUNC (lines 966-976), CP2_FUNCNC (used for 17 GTE instructions: RTPS, RTPT, NCLIP, DPCS, INTPL, NCDS, NCDT, CDP, NCCS, CC, NCS, NCT, DCPL, DPCT, AVSZ3, AVSZ4, NCCT) calls iFlushRegs(0) and then directly CALLFunc((u32)gte##f) WITHOUT calling FlushAllHWReg() or InvalidateCPURegs(). Because iFlushRegs(0) only flushes PSX GPRs (1..33), any special register (REG_RZERO, TARGET, TARGETPTR, CYCLECOUNT, PSXPC) mapped to a volatile PPC register (r3-r12) is clobbered by the C call while the allocator still considers it live. Additionally, line 985 sets cop2readypc = pc + psxCP2time[_fFunct_(psxRegs.code)] without << 2 (unlike line 975), making GTE busy stall accounting 4x too small because pc advances by 4 bytes per instruction and line 981 divides (cop2readypc - pc) >> 2.
- **Impact**: Caller-saved PPC registers holding special dynarec values (\$zero constant REG_RZERO or jump TARGET when a GTE op is in a jr delay slot) are silently clobbered across C calls to GTE functions, causing corrupted math or wild jumps in 3D PS1 games, alongside 4x-underestimated GTE stall cycles.
- **Suggested Fix**: Add FlushAllHWReg() (or InvalidateCPURegs()) before CALLFunc((u32)gte##f) in CP2_FUNCNC, and change line 985 to cop2readypc = pc + (psxCP2time[_fFunct_(psxRegs.code)] << 2).

### BUG-040 — `[HIGH]` `[memory-safety]` Stack writes/reads below SP (red-zone violation) in recRun/returnPC corrupt saved registers on interrupts

- **Status**: `[ ] Open`
- **Location**: [pasm.s:44-47, 61-65](file:///Users/kbld/WiiSXRX/ppc/pasm.s#L44-L47) (`ppc/pasm.s`) — `recRun / returnPC`
- **Details**: recRun saves non-volatile registers r14-r31 below the current stack pointer (stmw r14, -72(r1) on line 45) BEFORE decrementing r1 (stwu r1, -80(r1) on line 47). Symmetrically, returnPC increments r1 (addi r1, r1, 80 on line 62) BEFORE reloading r14-r31 (lmw r14, -72(r1) on line 64). PowerPC EABI has no red zone (0 bytes below sp), and libogc hardware interrupt/exception handlers (VI, AI/DSP threaded audio, decrementer/timer, EXI) push their exception context frame directly below r1 on the interrupted thread's stack.
- **Impact**: Any hardware interrupt arriving in the instruction window between stmw and stwu or between addi and lmw overwrites the saved r14-r31 slots below sp, silently corrupting callee-saved registers and causing intermittent crashes during gameplay (especially with THREADED_AUDIO enabled).
- **Suggested Fix**: Allocate the frame before storing registers in recRun: stwu r1, -80(r1); stw r0, 84(r1); stmw r14, 8(r1). In returnPC, reload all registers before popping the frame: lwz r0, 84(r1); mtlr r0; lmw r14, 8(r1); addi r1, r1, 80; blr.

### BUG-041 — `[MEDIUM]` `[logic-bug]` recReset zeroes iRegs[].reg to 0 right after recRecompile initializes it to -1

- **Status**: `[ ] Open`
- **Location**: [pR3000A.c:1012-1015, 2761-2770](file:///Users/kbld/WiiSXRX/ppc/pR3000A.c#L1012-L1015) (`ppc/pR3000A.c`) — `recReset / recRecompile`
- **Details**: recRecompile() initializes iRegs[0..33].reg = -1 on lines 2761-2764, then checks whether recMem is nearly full and calls recReset() on line 2770. recReset() (line 1012) executes memset(iRegs, 0, sizeof(iRegs)), overwriting every iRegs[i].reg from -1 back to 0. Because callers like MapConst() (line 603) and preMemRead() (lines 1651, 1658) pass iRegs[reg].reg directly to DisposeHWReg() without checking IsMapped(), they invoke DisposeHWReg(0) on HWRegisters[0] (hardwired PSXREGS / r31), and MapPsxReg32() triggers its double-mapped register error for every PSX register allocated in the block.
- **Impact**: Violates the unmapped register invariant (iRegs[].reg == -1) on every block immediately following a recReset(), erroneously calling DisposeHWReg(0) on PSXREGS and triggering MapPsxReg32 double-map errors.
- **Suggested Fix**: Perform the recMem fullness check / recReset() BEFORE initializing iRegs[] in recRecompile(), and initialize iRegs[i].reg = -1 inside recReset() as well.

### BUG-042 — `[MEDIUM]` `[endianness]` recLH constant BIOS halfword load fails to sign-extend due to SWAP16 masking

- **Status**: `[ ] Open`
- **Location**: [pR3000A.c:1773-1778](file:///Users/kbld/WiiSXRX/ppc/pR3000A.c#L1773-L1778) (`ppc/pR3000A.c`) — `recLH`
- **Details**: In recLH(), the constant-address BIOS ROM fast path (line 1776) calls MapConst(_Rt_, psxRs16(addr)). In psxmem.h (lines 30, 84), psxRs16(mem) expands to SWAP16(*(s16*)&psxR[(mem) & 0x7ffff]), where SWAP16(v) = ((((v)&0xff00)>>8) | (((v)&0xff)<<8)). Because the bitmasks clear bits 16..31 of the promoted int, psxRs16(addr) always evaluates to an unsigned value in 0x0000..0xFFFF without sign extension, unlike the non-constant path which emits EXTSH.
- **Impact**: Signed halfword loads (LH) from BIOS ROM (0xbfc0xxxx) with a constant base register zero-extend negative 16-bit values (bit 15 set) instead of sign-extending them to 32 bits.
- **Suggested Fix**: Cast the byte-swapped result to signed 16-bit before widening: MapConst(_Rt_, (s32)(s16)psxRs16(addr));.

### BUG-043 — `[MEDIUM]` `[emulation-accuracy]` recBLTZAL/recBGEZAL only link r31 when taken while reguse.c marks r31 unconditionally written

- **Status**: `[ ] Open`
- **Location**: [pR3000A.c:2312-2366](file:///Users/kbld/WiiSXRX/ppc/pR3000A.c#L2312-L2366) (`ppc/pR3000A.c`) — `recBLTZAL / recBGEZAL`
- **Details**: In MIPS R3000A, BLTZAL and BGEZAL unconditionally write the return address (pc + 4) into \$ra (r31) whether the branch is taken or not. recBLTZAL and recBGEZAL only call MapConst(31, pc + 4) on the taken path (lines 2319, 2334, 2347, 2362). Worse, ppc/reguse.c (lines 103-104) marks both BLTZAL and BGEZAL with REGUSE_R31_W (unconditional write to r31), so FlushPsxReg32() considers any prior dirty value in r31 dead and skips flushing it before the branch — leaving psxRegs.GPR.r[31] holding stale garbage on the not-taken path.
- **Impact**: Code relying on BLTZAL/BGEZAL linking \$ra when not taken (such as the bltzal \$zero idiom to obtain PC) gets the wrong \$ra, and even code expecting \$ra to be preserved when not taken can get a stale/unflushed r31 value due to reguse.c marking REGUSE_R31_W.
- **Suggested Fix**: After evaluating the branch condition on _Rs_ (so _Rs_ == 31 still tests the old value), call MapConst(31, pc + 4) unconditionally before compiling both the not-taken and taken paths (including both branches of the IsConst(_Rs_) path).

### BUG-044 — `[MEDIUM]` `[emulation-accuracy]` recJALR writes _Rd_ before reading _Rs_, breaking jalr when rd == rs

- **Status**: `[ ] Open`
- **Location**: [pR3000A.c:2393-2407](file:///Users/kbld/WiiSXRX/ppc/pR3000A.c#L2393-L2407) (`ppc/pR3000A.c`) — `recJALR`
- **Details**: recJALR() overwrites the link register with MapConst(_Rd_, pc + 4) on lines 2396-2398 BEFORE reading the jump target register _Rs_ on lines 2400-2405. If _Rd_ == _Rs_ (e.g., jalr \$ra, \$ra or jalr \$t9, \$t9), _Rs_ is overwritten with pc + 4 first, causing IsConst(_Rs_) to evaluate true and iJump(pc + 4) to jump to the fall-through address instead of the original target address in _Rs_ (compare psxinterpreter.c:488-490, which saves _rRs_ before writing _Rd_).
- **Impact**: Any JALR instruction with rd == rs jumps to pc + 4 instead of the target register's original value.
- **Suggested Fix**: Capture the target from _Rs_ first (save u32 targetPC = iRegs[_Rs_].k if IsConst(_Rs_), or emit MR(PutHWRegSpecial(TARGET), GetHWReg32(_Rs_)) otherwise), then call MapConst(_Rd_, pc + 4) if _Rd_ != 0, and finally invoke iJump(targetPC) or SetBranch().

### BUG-045 — `[MEDIUM]` `[logic-bug]` recRecompile clears branch before checking if (!branch), emitting dead epilogue code on every block

- **Status**: `[ ] Open`
- **Location**: [pR3000A.c:2789-2798](file:///Users/kbld/WiiSXRX/ppc/pR3000A.c#L2789-L2798) (`ppc/pR3000A.c`) — `recRecompile`
- **Details**: In recRecompile(), lines 2789-2792 handle block termination via if (branch) { branch = 0; break; }. Immediately after the loop, line 2794 checks if (!branch) { iFlushRegs(pc); LIW(PutHWRegSpecial(PSXPC), pc); iRet(); }. Because line 2790 already cleared branch to 0 before breaking, if (!branch) is ALWAYS true even for blocks that ended cleanly with a branch/jump/syscall/HLE return.
- **Impact**: Appends ~10 dead PPC instructions (~40 bytes) of unreachable epilogue code to every single recompiled basic block, wasting recMem code cache space and triggering premature full recReset() flushes.
- **Suggested Fix**: Remove branch = 0 from inside the loop (just break; when if (branch) is true), and reset branch = 0 AFTER the if (!branch) { ... } block.

### BUG-046 — `[MEDIUM]` `[dynarec]` Delay-slot load handlers use GetHWRegSpecial(PSXPC) instead of PutHWRegSpecial(PSXPC), never storing psxRegs.pc

- **Status**: `[ ] Open`
- **Location**: [pR3000A.c:711, 752, 832](file:///Users/kbld/WiiSXRX/ppc/pR3000A.c#L711) (`ppc/pR3000A.c`) — `SetBranch / iJump / iBranch`
- **Details**: In all three branch delay-slot load handlers (iLoadTest() == 1 in SetBranch line 711, iJump line 752, and iBranch line 832), the code emits LIW(GetHWRegSpecial(PSXPC), pc); followed by FlushAllHWReg(); CALLFunc((u32)psxDelayTest);. Because GetHWRegSpecial(PSXPC) sets only HWUSAGE_READ and NOT HWUSAGE_WRITE, it emits a useless LWZ from psxRegs.pc, overwrites that register with pc, and then FlushRegSpecial() (line 456) skips emitting STW because HWUSAGE_WRITE is clear. Consequently, psxRegs.pc is never updated in memory before psxDelayTest(). Additionally, in iBranch (line 832), pc has not yet been incremented by 4 (unlike SetBranch and iJump; pc += 4 is on line 840), so it also passes pc instead of pc + 4.
- **Impact**: psxRegs.pc holds a stale block-start PC during psxDelayTest() execution of delay-slot loads (affecting any exception/memory/BIOS access triggered by the delay-slot load), and wastes instructions on every delay-slot load.
- **Suggested Fix**: Replace GetHWRegSpecial(PSXPC) with PutHWRegSpecial(PSXPC) on lines 711, 752, and 832, and pass pc + 4 on line 832 in iBranch().

### BUG-047 — `[LOW]` `[emulation-accuracy]` recLW/recLHU skip side-effecting MMIO reads (GPU_readData, SPU_readRegister) when Rt is \$zero

- **Status**: `[ ] Open`
- **Location**: [pR3000A.c:1834-1846, 1931-1952](file:///Users/kbld/WiiSXRX/ppc/pR3000A.c#L1834-L1846) (`ppc/pR3000A.c`) — `recLHU / recLW`
- **Details**: In recLHU (lines 1835, 1849) and recLW (lines 1932, 1943), constant-address MMIO fast paths for SPU_readRegister (0x1f801c00-0x1f801dff), psxRcntRcount (0x1f801100/1110/1120), GPU_readData (0x1f801810), and GPU_readStatus (0x1f801814) return early with if (!_Rt_) return; without calling the hardware read function. Unlike RAM loads, MMIO reads such as GPU_readData have hardware side effects (advancing/popping the GPU VRAM-to-CPU FIFO), which psxinterpreter.c (lines 524-538) properly preserves even when _Rt_ == 0.
- **Impact**: Games executing lw \$zero, 0x1810(\$r) (or lhu \$zero to SPU registers) to discard FIFO data or trigger read side effects will desynchronize GPU/SPU state under the dynarec.
- **Suggested Fix**: Remove the early if (!_Rt_) return; before CALLFunc() on MMIO reads with side effects, and guard only SetDstCPUReg(3); PutHWReg32(_Rt_); with if (_Rt_).

### BUG-048 — `[LOW]` `[dynarec]` GetHWReg32 passes DstCPUReg (-1) instead of dst to MR(), emitting an illegal PPC opcode if reached

- **Status**: `[ ] Open`
- **Location**: [pR3000A.c:386-395](file:///Users/kbld/WiiSXRX/ppc/pR3000A.c#L386-L395) (`ppc/pR3000A.c`) — `GetHWReg32`
- **Details**: In GetHWReg32() lines 386-395, DstCPUReg is copied to local dst and immediately reset to -1 (DstCPUReg = -1;), after which the else branch on line 393 executes MR(DstCPUReg, HWRegisters[iRegs[reg].reg].code) using DstCPUReg (-1) instead of dst. MR(-1, src) emits ADDI(-1, src, 0), ORing (-1 << 21) = 0xFFE00000 into the instruction word and producing an illegal PPC opcode. (Currently latent because all existing SetDstCPUReg() call sites precede PutHWReg32() rather than GetHWReg32().)
- **Impact**: Latent codegen bug: any call to SetDstCPUReg() followed by GetHWReg32() on a non-volatile mapped register emits an illegal PPC opcode.
- **Suggested Fix**: Change line 393 from MR(DstCPUReg, HWRegisters[iRegs[reg].reg].code); to MR(dst, HWRegisters[iRegs[reg].reg].code); (or MoveHWRegToCPUReg(dst, iRegs[reg].reg) if relocation is intended).

### BUG-049 — `[LOW]` `[emulation-accuracy]` iBranch savectx fails to save and restore cop2readypc and idlecyclecount

- **Status**: `[ ] Open`
- **Location**: [pR3000A.c:810-815, 891-896](file:///Users/kbld/WiiSXRX/ppc/pR3000A.c#L810-L815) (`ppc/pR3000A.c`) — `iBranch`
- **Details**: In iBranch() when savectx == 1 (lines 810-815 and 891-896), iRegs, HWRegisters, HWRegUseCount, and resp are saved and restored around compiling the not-taken path, but cop2readypc and idlecyclecount are not saved or restored. When a conditional branch has a GTE instruction in its delay slot, compiling the not-taken path updates cop2readypc and idlecyclecount, and those modified values leak into the taken path compiled immediately afterward by iBranch(bpc, 0), causing false GTE stall cycles to be added on the taken path.
- **Impact**: Overcounts idlecyclecount on the taken path whenever a conditional branch has a GTE instruction in its delay slot.
- **Suggested Fix**: Save cop2readypc and idlecyclecount when savectx is non-zero and restore them on lines 891-896 before returning.

---

## 3. PSX BIOS, GTE, MDEC, SIO/Memory Cards & Savestates

**Files reviewed (12)** · **Bugs: 31** (Critical: 6, High: 15, Medium: 9, Low: 1)

### BUG-050 — `[CRITICAL]` `[endianness]` Missing SWAP32 on t_addr/t_size in LoadCdromFile crashes Wii/GC, plus u32 underflow and exename[256] overflow

- **Status**: `[ ] Open`
- **Location**: [misc.c:205-262](file:///Users/kbld/WiiSXRX/misc.c#L205-L262) (`misc.c`) — `LoadCdromFile / LoadCdrom`
- **Details**: `LoadCdromFile` copies the raw little-endian `EXE_HEADER` from the CD sector at line 247 and immediately reads `size = head->t_size; addr = head->t_addr;` (lines 248-249) WITHOUT `SWAP32` (unlike `LoadCdrom` at lines 205-206). On big-endian Wii/GC, `addr` is byte-swapped (frequently mapping to `psxMemRLUT[addr >> 16] == NULL`, which line 255 dereferences without a NULL check) and `size` is byte-swapped. Furthermore, `while (size)` with `size -= 2048` (both here at lines 251-258 and in `LoadCdrom` at lines 209-218) underflows `u32` if `t_size` is not an exact multiple of 2048. At line 230, `sscanf(filename, "cdrom:\\%256s", exename);` can write 257 bytes (256 chars + NUL) into `u8 exename[256]` and leaves `exename` uninitialized if `sscanf` fails.
- **Impact**: Every HLE game calling BIOS `Load()` (`A0:42`) or `LoadExec()` (`A0:51`) crashes immediately on Wii/GC due to byte-swapped `t_addr`/`t_size` and unchecked `psxMemRLUT`; non-2048-aligned executables also trigger an unsigned underflow loop overwriting PSX RAM.
- **Suggested Fix**: Use `size = SWAP32(head->t_size); addr = SWAP32(head->t_addr);`, use `PSXM(addr)` with a NULL check, copy `size < 2048 ? size : 2048` bytes and clamp `size` instead of `size -= 2048` in both `LoadCdrom` and `LoadCdromFile`, and initialize `exename[0] = 0` with `%255s` in `sscanf`.

### BUG-051 — `[CRITICAL]` `[emulation-accuracy]` psxBiosException never calls LoadRegs() on interrupt return, clobbering guest registers

- **Status**: `[ ] Open`
- **Location**: [psxbios.c:2314-2382](file:///Users/kbld/WiiSXRX/psxbios.c#L2314-L2382) (`psxbios.c`) — `psxBiosException`
- **Details**: In `psxBiosException` (`Cause & 0x3c == 0x00`), line 2322 calls `SaveRegs()` to preserve guest GPRs/LO/HI before invoking `biosInterrupt()` (which calls `softCall()` for VSync/RCnt events) and the `SysIntRP` loop (lines 2326-2333, which sets `s0` and calls `softCall()`). `softCall()` overwrites `ra = 0x80001000` and executes guest handlers that clobber registers. When `jmp_int == NULL`, control breaks at line 2352 and returns to `EPC` at lines 2376-2382 without ever calling `LoadRegs()` (defined at lines 2194-2198 and completely unused). Additionally, `queue = (u32*)PSXM(SysIntRP[i])` at line 2328 is dereferenced without checking for `NULL`.
- **Impact**: Whenever an interrupt executes any VSync, root counter, or `SysIntRP` callback under HLE without `HookEntryInt`, `ra` (set to `0x80001000`), `s0`, and caller-saved guest registers/LO/HI are permanently corrupted in the interrupted code, causing crashes. An unmapped `SysIntRP[i]` address also causes a NULL dereference.
- **Suggested Fix**: Call `LoadRegs();` before `break;` at line 2352 when `jmp_int == NULL`, and check `if (queue != NULL)` before dereferencing `queue[1]`/`queue[2]` at lines 2330-2331.

### BUG-052 — `[CRITICAL]` `[logic-bug]` Inverted Config.HLE check in psxBiosFreeze breaks all HLE savestates and corrupts state on load

- **Status**: `[ ] Open`
- **Location**: [psxbios.c:2437-2473](file:///Users/kbld/WiiSXRX/psxbios.c#L2437-L2473) (`psxbios.c`) — `psxBiosFreeze`
- **Details**: In `psxBiosFreeze`, line 2441 checks `if ((Mode == 1) && Config.HLE) return;` — the `Config.HLE` condition is inverted (should be `!Config.HLE`). Because `SaveState()` (`misc.c:470-472`) only calls `psxBiosFreeze(1)` when `Config.HLE` is enabled, saving HLE BIOS state always returns immediately without writing the `"HLE "` signature or any HLE state into `psxR[0x40000]`. On `LoadState()` (`misc.c:559-560`), `psxBiosFreeze(0)` calls `biosSwap()` at line 2444, reads zeroed bytes from `psxR[0x40000]`, fails `memcmp(signature, "HLE ", 4)` at line 2448, sets `Config.HLE = 0`, and returns early at line 2453 without calling the second `biosSwap()` at line 2472.
- **Impact**: Saving and loading savestates under HLE BIOS is completely broken: HLE state is never saved, and loading any HLE savestate silently disables `Config.HLE` (switching to a zeroed BIOS ROM and crashing on the next BIOS call) while leaving `regs`, `SysIntRP`, `Thread`, and `FDesc` byte-swapped in memory.
- **Suggested Fix**: Change line 2441 to `if ((Mode == 1) && !Config.HLE) return;`, and move `biosSwap()` (or call `biosSwap()` before returning at line 2453) so the signature check runs before mutating HLE globals on load.

### BUG-053 — `[CRITICAL]` `[memory-safety]` psxBios_malloc has 16x pointer-arithmetic OOB write, NULL dereference, double-SWAP32 corruption, and missing pc0=ra

- **Status**: `[ ] Open`
- **Location**: [psxbios.c:499-528](file:///Users/kbld/WiiSXRX/psxbios.c#L499-L528) (`psxbios.c`) — `psxBios_malloc`
- **Details**: `psxBios_malloc` contains four severe bugs: (1) Line 508 returns on `chunk == NULL` without setting `pc0 = ra;`, causing an infinite loop on the A0 trap. (2) Line 510 iterates `for (; ((a0 > SWAP32(chunk->size)) || chunk->stat == SWAP32(INUSE)) || (chunk->fd != NULL); ...)` with `||` instead of `&&` and no `chunk != NULL` check, walking off the end of the list and dereferencing `NULL`. (3) Line 513 computes `fd = chunk + sizeof(malloc_chunk) + a0;` on a `malloc_chunk *` (16 bytes/element), advancing by `16 * (16 + a0)` bytes instead of `16 + a0` bytes. (4) Lines 514-516 double-swap already little-endian fields `chunk->stat`, `chunk->fd`, and compute `SWAP32(chunk->size - a0)` by subtracting host-endian `a0` from byte-swapped `chunk->size` (and omitting `sizeof(malloc_chunk)`).
- **Impact**: Any HLE game calling BIOS `malloc()` immediately corrupts the heap and writes up to 16x the requested allocation size past `psxM` into host Wii/GC memory, or crashes via NULL pointer dereference / infinite loop.
- **Suggested Fix**: Set `pc0 = ra` on all return paths; check `chunk != NULL` while traversing with `while (chunk && (SWAP32(chunk->stat) == INUSE || SWAP32(chunk->size) < a0 + sizeof(malloc_chunk)))`; compute `fd = (malloc_chunk *)((u8 *)chunk + sizeof(malloc_chunk) + a0)` with bounds checking against `psxM + 0x200000`; and byte-swap `chunk->size` before subtracting `a0 + sizeof(malloc_chunk)` without double-swapping `chunk->stat` or `chunk->fd`.

### BUG-054 — `[CRITICAL]` `[memory-safety]` sioFreeze passes &scalar to gzfreezel(), overwriting 2-3 bytes past 1/2-byte globals in BSS on every LoadState

- **Status**: `[ ] Open`
- **Location**: [sio.c:574-592](file:///Users/kbld/WiiSXRX/sio.c#L574-L592) (`sio.c`) — `sioFreeze`
- **Details**: `sioFreeze` uses `gzfreezel(&StatReg)`, `gzfreezel(&ModeReg)`, `gzfreezel(&CtrlReg)`, `gzfreezel(&BaudReg)` (`unsigned short`, 2 bytes each) and `gzfreezel(&adrH)`, `gzfreezel(&adrL)` (`unsigned char`, 1 byte each). Because `gzfreezel(ptr)` is defined as `gzfreeze(ptr, sizeof(ptr))` (`psxcommon.h:129`), passing `&var` evaluates `sizeof(&var)` to `sizeof(pointer) == 4` bytes on 32-bit PowerPC rather than `sizeof(var)`.
- **Impact**: On every `LoadState()`, `gzread(f, &var, 4)` writes 2 bytes past `StatReg`/`ModeReg`/`CtrlReg`/`BaudReg` and 3 bytes past `adrH`/`adrL`, deterministically corrupting adjacent BSS globals (`padst`, `mcd1Written`/`mcd2Written`, or neighboring variables). On `SaveState()`, it reads 2-3 bytes out of bounds past each variable.
- **Suggested Fix**: Replace `gzfreezel(&var)` with `gzfreeze(&var, sizeof(var))` for all scalar variables in `sioFreeze` (keeping `gzfreezel(buf)` and `gzfreezel(Unused)` only for arrays).

### BUG-055 — `[CRITICAL]` `[memory-safety]` Unchecked SIO memory card sector address allows 8 MB OOB MEM2/BSS read/write and unbounded buf[parp] read

- **Status**: `[ ] Open`
- **Location**: [sio.c:70-105, 207-245](file:///Users/kbld/WiiSXRX/sio.c#L70-L105) (`sio.c`) — `sioRead8 / sioWrite8`
- **Details**: In `sioRead8` (lines 83, 87) and `sioWrite8` (lines 209, 213), memory card accesses compute `Mcd1Data + (adrL | (adrH << 8)) * 128` and `Mcd2Data + (adrL | (adrH << 8)) * 128` without validating that the 16-bit sector number is `< 1024` (`MCD_SIZE / 128`). Guest-written `adrH`/`adrL` (`0..0xFFFF`) allow offsets up to 8 MB past the 128 KB card buffer. Additionally, `sioWrite8` lines 210 and 214 erroneously set `mcd1Written = 1` / `mcd2Written = 1` on memory card reads, and in `mcdst == 5` (line 239) `parp++` is incremented unboundedly while `sioRead8` checks `parp == bufcount` (instead of `>=`) and reads `buf[parp]` without checking `parp < sizeof(buf)`.
- **Impact**: Games probing invalid memory card sectors (e.g. `0xFFFF`, which real PS1 games do to test card bounds) or malformed SIO transfers read/write up to 8 MB out of bounds in Wii MEM2 (`Mcd2Data`, `FONT_LO`, `FONTWORK_LO`, heap) or GameCube BSS, causing memory corruption and crashes; extra SIO writes in `mcdst == 5` also cause OOB reads from `buf[256]`.
- **Suggested Fix**: Validate `sector = (adrL | (adrH << 8)) < (MCD_SIZE / 128)` before any `memcpy` on `Mcd1Data`/`Mcd2Data` (returning bad-sector status `0x4E` otherwise); remove `mcd1Written = 1`/`mcd2Written = 1` from the read branch; clamp `parp` and check `parp >= bufcount` and `parp < sizeof(buf)` in `sioRead8`/`sioWrite8`.

### BUG-056 — `[HIGH]` `[emulation-accuracy]` Wrong fixed-point scaling in gteDCPL, corrupted FIFO CODE in gteDPCT, and premature gteFLAG=0 wiping flags

- **Status**: `[ ] Open`
- **Location**: [gte.c:1583-1597, 1793-1810, 1888-1938, 2271-2287](file:///Users/kbld/WiiSXRX/gte.c#L1583-L1597) (`gte.c`) — `gteDCPL / gteDPCS / gteDPCT / gteINTPL`
- **Details**: Four GTE depth-cueing/interpolation instructions have critical bugs: (1) `gteDCPL` (line 1587), `gteDPCS` (line 1797), `gteDPCT` (line 1926), and `gteINTPL` (line 2274) execute `gteFLAG = 0;` AFTER calling `FlimA1S..3S` (and in `gteDPCT`, after vertices 0 and 1's `FlimB1..3`), wiping out saturation flags. (2) `gteDCPL` (lines 1583-1585) shifts `gteR*gteIR1` by `>> 12` instead of `>> 8` inside `FlimA1S(gteRFC - ...)`, and shifts the Q16 fog term `(gteIR0 * FlimA1S(...))` by `>> 8` instead of `>> 12` (16x too large). (3) `gteDPCT` (lines 1901, 1918, 1936) writes `gteCODE2 = gteCODE;` instead of preserving `gteCODE0` from each FIFO entry before shifting `gteRGB0 = gteRGB1; gteRGB1 = gteRGB2;`.
- **Impact**: `DCPL` produces 16x over-bright/saturated fog colors, `DPCT` overwrites GPU primitive command bytes in the RGB FIFO with stale `RGBC.code`, and all four instructions drop IR saturation flags from `gteFLAG`.
- **Suggested Fix**: Move `gteFLAG = 0;` to the start of `gteDCPL`, `gteDPCS`, `gteDPCT`, and `gteINTPL`; fix `gteDCPL` to `((s32)gteR * gteIR1 >> 8) + ((gteIR0 * FlimA1S(gteRFC - ((gteR * gteIR1) >> 8))) >> 12)`; and in `gteDPCT`, save `u8 c0 = gteCODE0;` before shifting the RGB FIFO and assign `gteCODE2 = c0;`.

### BUG-057 — `[HIGH]` `[emulation-accuracy]` gteCDP omits all fixed-point scaling shifts, causing 4096x overflow and completely broken output

- **Status**: `[ ] Open`
- **Location**: [gte.c:2344-2371](file:///Users/kbld/WiiSXRX/gte.c#L2344-L2371) (`gte.c`) — `gteCDP`
- **Details**: `gteCDP` (lines 2346-2351) omits all fixed-point right shifts (`>> 12` / `>> 8`) and intermediate IR clamping: `RR0 = NC_OVERFLOW1(gteRBK + (gteLR1*gteIR1 + gteLR2*gteIR2 + gteLR3*gteIR3))` fails to divide the matrix product by 4096, and `gteMAC1 = gteR*RR0 + gteIR0*limA1S(gteRFC-gteR*RR0)` fails to divide `gteR*RR0` and `gteIR0*limA1S(...)` by 256/4096. The resulting `float` values overflow 32-bit signed `s32` when assigned to `gteMAC1..3` (undefined behavior).
- **Impact**: Any game using the GTE `CDP` (Color Depth Que) instruction gets completely corrupted colors, registers (`MAC1..3`, `IR1..3`, `RGB2`), and undefined float-to-int overflow behavior.
- **Suggested Fix**: Implement `gteCDP` in 64-bit integer fixed-point matching PS1 hardware: `IR1..3 = FlimA1..3U(RBK + ((LR * IR) >> 12))`, then depth-cue `(R * IR1) >> 8` toward `RFC` using `IR0` with `>> 12`.

### BUG-058 — `[HIGH]` `[emulation-accuracy]` Negative left-shift UB at gte.c:323 and 4096x wrong F12limA clamping in NCCS/NCDS/NCS lighting macros

- **Status**: `[ ] Open`
- **Location**: [gte.c:322-325, 359-364, 944-954, 1163-1176, 1962-1968](file:///Users/kbld/WiiSXRX/gte.c#L322-L325) (`gte.c`) — `_LIMX / F12limA1S..F12limA3U / GTE_NCCS / GTE_NCDS / GTE_NCS`
- **Details**: `F12limA1S`, `F12limA2S`, and `F12limA3S` (lines 359-361) pass `-32768<<12` into `_LIMX` (line 323), invoking C11 undefined behavior (left shift of negative signed integer, triggering GCC's `-Wshift-negative-value` warning at `gte.c:323`). More importantly, `GTE_NCCS` (lines 945-950), `GTE_NCDS` (lines 1164-1169), and `GTE_NCS` (lines 1963-1968) call `F12limA1U..3U` (clamping to `[0, 32767 << 12]` = `[0, 134213632]`) on values that were ALREADY right-shifted by `>> 12`, instead of `FlimA1U..3U` (`[0, 32767]`). Additionally, in `GTE_NCDS` (lines 1174-1176), `(s64)(gteRFC << 8)` shifts 32-bit signed `gteRFC` before casting to `s64` (UB/truncation) and clamps with `F12limA1S` (`<< 12`) instead of `<< 8`.
- **Impact**: Triggers signed left-shift UB at `gte.c:323` and prevents IR1..3 positive clamping (and `gteFLAG` bits 24..22) in `NCCS`/`NCCT`/`NCDS`/`NCDT`/`NCS`/`NCT`; unclamped intermediate `gte_LL1..3` values (up to 786,384) can overflow 32-bit `int` in `gteLR1 * gte_LL1 + ...`, corrupting lighting colors.
- **Suggested Fix**: Replace `-32768<<12` with `-(32768LL<<12)` (or `-134217728LL`), use `FlimA1U..3U` (`[0, 32767]`) for `gte_LL1..3`, `gte_RRLT..BBLT`, and `GTE_NCS` MAC outputs, and cast `((s64)gteRFC << 8)` before shifting with proper `[-32768<<8, 32767<<8]` clamping in `GTE_NCDS`.

### BUG-059 — `[HIGH]` `[memory-safety]` mdecFreeze serializes raw host pointer mdec.rl directly into savestates

- **Status**: `[ ] Open`
- **Location**: [mdec.c:170-175, 528-537](file:///Users/kbld/WiiSXRX/mdec.c#L170-L175) (`mdec.c`) — `mdecFreeze`
- **Details**: `struct mdec` (`mdec.c:170-175`) stores a raw host memory pointer `unsigned short *rl;` pointing into `psxM`. `mdecFreeze` (`mdec.c:531`) serializes and deserializes `&mdec` verbatim via `gzfreeze(&mdec, sizeof(mdec))`, writing and reloading the raw host pointer address.
- **Impact**: Loading a savestate created by a different build, console (Wii vs GC), or memory layout restores an invalid/dangling host pointer into `mdec.rl`, causing an arbitrary host memory read or crash when `psxDma1` calls `rl2blk(blk, mdec.rl)`.
- **Suggested Fix**: Serialize `mdec.rl` as a 32-bit byte offset relative to `psxM` (clamped to `0..0x1ffffe`) on save and reconstruct `(u16*)((u8*)psxM + offset)` on load, just as `psxBiosFreeze` does for `psxM` pointers.

### BUG-060 — `[HIGH]` `[memory-safety]` Unclamped roundtbl[c + 384] lookup in MDEC YUV-to-RGB causes OOB reads on saturated/overshoot blocks

- **Status**: `[ ] Open`
- **Location**: [mdec.c:395, 419-428, 446-525](file:///Users/kbld/WiiSXRX/mdec.c#L395) (`mdec.c`) — `ROUND / yuv2rgb15 / yuv2rgb24`
- **Details**: `roundtbl` has size `256 * 3 = 768` bytes (`mdec.c:419`), and `ROUND(c)` is defined as `roundtbl[((c)+128+256)]` (`mdec.c:395`) with no bounds clamping (`&0x3ff` is commented out and would still exceed 767). This requires `-384 <= c <= 383`. However, `RANGE(n)` is a no-op (`(n)`) and `idct` never clamps its output (`Y`, `Cr`, `Cb`). Even on valid saturated frames with slight IDCT overshoot, `Y + MULB(Cb)` (where `MULB(Cb) ≈ 1.772 * Cb`) easily exceeds `383` or goes below `-384`; high DC/quantization values can produce IDCT outputs in the thousands.
- **Impact**: Out-of-bounds reads before or after `roundtbl[768]` during MDEC FMV decoding, causing corrupted pixel colors on saturated scenes or a DSI crash on Wii/GC if a malformed/high-energy block produces a large out-of-range index.
- **Suggested Fix**: Clamp `c` explicitly in `ROUND(c)` (e.g., `static inline u8 round_clamp(int c) { c += 128; return (c < 0) ? 0 : (c > 255 ? 255 : (u8)c); }`) and clamp IDCT output in `RANGE(n)` to `[-128, 127]` (or `[-256, 255]`).

### BUG-061 — `[HIGH]` `[logic-bug]` GetCdromFile never switches mdir to ddir on subdirectory traversal, aborts on sector-1 padding, and returns 0 on miss

- **Status**: `[ ] Open`
- **Location**: [misc.c:107-142](file:///Users/kbld/WiiSXRX/misc.c#L107-L142) (`misc.c`) — `GetCdromFile`
- **Details**: In `GetCdromFile`, when a directory entry matches a path prefix (lines 124-133), line 131 loads the subdirectory into local buffer `char ddir[4096]` and resets `i = 0`, but never updates `mdir = (u8*)ddir;`. The loop immediately re-scans the original root directory `mdir` instead of `ddir`. Additionally, line 119 returns `-1` as soon as `dir->length[0] == 0`, which aborts the search at ISO9660 sector-1 end padding before ever scanning the second sector `mdir[2048..4095]`. Finally, if `while (i < 4096)` exits without a match, line 141 returns `0` (success) instead of `-1`.
- **Impact**: Games whose `SYSTEM.CNF` boot executable or `Load()` target resides in a subdirectory or in the second sector of a directory fail to boot/load under HLE, and overflowing a 4096-byte directory falsely reports file-found (`0`) with a stale sector timestamp.
- **Suggested Fix**: Set `mdir = (u8*)ddir;` after `READDIR(ddir);`; when `dir->length[0] == 0`, advance to `2048` if `i < 2048` before returning `-1`; and return `0` inside the match branch and `-1` after the `while` loop ends.

### BUG-062 — `[HIGH]` `[memory-safety]` NULL pointer dereference on ptr[i] before NULL check and uninitialized exename in CheckCdrom/LoadCdrom

- **Status**: `[ ] Open`
- **Location**: [misc.c:178-195, 264-340](file:///Users/kbld/WiiSXRX/misc.c#L178-L195) (`misc.c`) — `CheckCdrom / LoadCdrom`
- **Details**: In `CheckCdrom`, line 294 calls `char *ptr = strstr((char*)buf+12, "cdrom:");` and lines 295-298 immediately dereference `ptr[i]` in a loop (`for (i=0; i<32; i++)`) BEFORE checking `if (ptr)` at line 299. In both `CheckCdrom` (lines 290-303) and `LoadCdrom` (lines 180-191), `exename[256]` is uninitialized when `sscanf` fails to match (e.g. `BOOT=cdrom:\...` without spaces around `=`), passing uninitialized stack garbage to `GetCdromFile`. In the `strstr` fallback, `strncpy(exename, ptr, 256)` neither strips `"cdrom:"` nor NUL-terminates `exename[255]`, and `LoadCdrom` fails to return `-1` when `ptr == NULL`. Also `CheckCdrom` never clears `CdromId` before filling backwards from index 8 (retaining stale chars across disc switches) and lines 330-334 replace all internal spaces in `CdromLabel` with `\0`.
- **Impact**: Discs with non-standard or uppercase `SYSTEM.CNF` `BOOT` lines trigger a NULL pointer dereference crash in `CheckCdrom` or operate on uninitialized stack memory; switching discs can corrupt `CdromId` and thus savestate/memcard filenames.
- **Suggested Fix**: Initialize `exename[0] = 0` and check `sscanf(...) == 1`; check `if (!ptr) return -1;` BEFORE dereferencing `ptr`; advance `ptr` past `"cdrom:"` and any leading spaces/backslashes and NUL-terminate `exename[255] = 0`; zero `CdromId` before populating; and break on the first non-space when trimming trailing spaces in `CdromLabel`/`CdromId`.

### BUG-063 — `[HIGH]` `[resource-leak]` Savestate error paths leak gzFile, leave removal thread suspended, falsely report success (-1), and crash on invalid Size/OOM

- **Status**: `[ ] Open`
- **Location**: [misc.c:432-592](file:///Users/kbld/WiiSXRX/misc.c#L432-L592) (`misc.c`) — `SaveState / LoadState`
- **Details**: In `SaveState`, if `malloc(128*96*3)` fails at line 465, the function returns `-1` without calling `gzclose(f)` (leaking the open file handle and zlib buffers) and without calling `continueRemovalThread()` (leaving the SD/USB device removal thread permanently suspended). In `LoadState`, if the `"STv3 PCSX"` header check fails at line 548 (where `header` is also uninitialized if `gzread` fails), it returns `-1` without calling `continueRemovalThread()` after `psxCpu->Reset()` has already reset the CPU. Because `CurrentRomFrame.cpp:325,334` test `if (LoadState())` and `if (SaveState())`, returning `-1` is treated as truthy ("Loaded/Saved Successfully"). Additionally, `malloc()` calls at lines 442, 482, 491, 495, 525, 563, 573 and `gzread(f, &Size, 4)` at line 572 are unchecked — a truncated/corrupt savestate yielding an invalid `Size` causes `malloc(Size)` to return `NULL` and crash in `gzread(f, NULL, Size)`.
- **Impact**: Failed or corrupt savestate operations leak open file handles, permanently freeze the SD/USB removal thread, falsely report success in the UI, or crash via NULL dereference on malformed `Size` or OOM.
- **Suggested Fix**: Return `0` on all error paths to match callers (`CurrentRomFrame.cpp`); always call `gzclose(f)` and `continueRemovalThread()` on error exits; initialize `header` and `Size`, verify `gzread` return counts and `Size > 0 && Size < max_sane_size`, and check every `malloc` result before use.

### BUG-064 — `[HIGH]` `[memory-safety]` Out-of-bounds Thread[8] access in CloseTh/ChangeTh and infinite loop on full table in OpenTh

- **Status**: `[ ] Open`
- **Location**: [psxbios.c:1049-1118](file:///Users/kbld/WiiSXRX/psxbios.c#L1049-L1118) (`psxbios.c`) — `psxBios_OpenTh / psxBios_CloseTh / psxBios_ChangeTh`
- **Details**: `Thread` is declared as `static TCB Thread[8]` (`psxbios.c:278`), yet `psxBios_CloseTh` (line 1073) and `psxBios_ChangeTh` (line 1094) mask the handle with `int th = a0 & 0xff;` (range `0..255`) and index `Thread[th]` without checking `th < 8`. Additionally, when all slots `1..7` are occupied in `psxBios_OpenTh`, line 1054 executes `if (th > 7) return;` without setting `v0 = -1` or `pc0 = ra;`.
- **Impact**: Passing an invalid thread handle (e.g., `0xffffffff` when `OpenTh` failed, giving `th == 255`) reads and writes out of bounds past `Thread[8]` into adjacent BSS (`CurThread`, `FDesc`), and exhausting the 7 thread slots causes an infinite loop on the `OpenTh` trap.
- **Suggested Fix**: In `psxBios_OpenTh`, set `v0 = 0xffffffff; pc0 = ra; return;` when `th > 7`. In `psxBios_CloseTh` and `psxBios_ChangeTh`, check `if (th >= 8)` and return `v0 = 0; pc0 = ra;` before accessing `Thread[th]`.

### BUG-065 — `[HIGH]` `[memory-safety]` InitPAD maps NULL guest buffer to psxM[0] and PADpoll ignores buffer lengths, clobbering PSX kernel RAM

- **Status**: `[ ] Open`
- **Location**: [psxbios.c:1120-1131, 2201-2215, 2284-2291](file:///Users/kbld/WiiSXRX/psxbios.c#L1120-L1131) (`psxbios.c`) — `psxBios_InitPAD`
- **Details**: `psxBios_InitPAD` assigns `pad_buf1 = (char*)Ra0` and `pad_buf2 = (char*)Ra2` using `SANE_PSXM(mem)` (`psxbios.c:180`). When a game passes `NULL` (`0`) for an unused port (e.g., `InitPAD(buf1, 34, 0, 0)`), `psxMemRLUT[0]` is `&psxM[0]`, so `pad_buf2` becomes `&psxM[0]` (non-NULL!). On every interrupt, `biosInterrupt()` checks `if (pad_buf2)` and runs `psxBios_PADpoll(2)`, which ignores `pad_buf1len`/`pad_buf2len` completely and writes up to 34 bytes into `psxM[0..33]`, overwriting the HLE opcode at `0x0000`. Even for non-zero buffers, ignoring `pad_buf1len`/`pad_buf2len` overflows guest buffers smaller than 34 bytes when a pad returns `0x00`/`0xFF`.
- **Impact**: Single-player HLE games calling `InitPAD(buf1, len, 0, 0)` have PSX kernel memory `0x00000000..0x00000021` overwritten on every VSync interrupt, destroying the HLE vector at `0x0000`, and games using small pad buffers suffer guest RAM corruption.
- **Suggested Fix**: In `psxBios_InitPAD`, set `pad_buf1 = (a0 && a1) ? (char*)PSXM(a0) : NULL;` and `pad_buf2 = (a2 && a3) ? (char*)PSXM(a2) : NULL;`. In `psxBios_PADpoll`, bound the number of written bytes by `pad_buf##pad##len`.

### BUG-066 — `[HIGH]` `[memory-safety]` Unchecked guest indices and offsets in HLE memcard/file syscalls allow MEM2/BSS OOB writes and break sequential I/O

- **Status**: `[ ] Open`
- **Location**: [psxbios.c:1224-1385, 1570-1612](file:///Users/kbld/WiiSXRX/psxbios.c#L1224-L1385) (`psxbios.c`) — `psxBios_lseek / psxBios__card_write / psxBios_read / psxBios_write`
- **Details**: Multiple HLE memory card / file descriptor syscalls lack bounds checks on guest-supplied indices and offsets: (1) `psxBios_lseek` (lines 1299, 1306) indexes `FDesc[a0]` with unchecked `u32 a0` (`FDesc` has only 32 entries), allowing arbitrary BSS writes (e.g. if `open` returned `-1`). (2) `psxBios__card_write` (lines 1580, 1583) and `psxBios__card_read` (lines 1603, 1605) access `Mcd1Data + a1 * 128` / `Mcd2Data + a1 * 128` without checking `a1 < 1024` (`MCD_SIZE / 128`), allowing OOB read/write into adjacent MEM2 buffers (`Mcd2Data`, `FONT_LO`, `FONTWORK_LO`) on Wii. (3) `buread`/`buwrite` (lines 1316-1317, 1346-1349) do not bounds-check `8192 * mcfile + offset + a2` against `MCD_SIZE` and never advance `FDesc[1 + slot].offset += a2` after I/O. (4) `buopen` (lines 1225, 1251) does unbounded `strcpy` from `Ra0+5` into `FDesc[1+slot].name[32]` and into the 20-byte memcard directory entry filename field.
- **Impact**: Out-of-bounds sector numbers, file descriptors, offsets, or filenames corrupt Wii MEM2 memory (`Mcd2Data`, font buffers) or BSS globals; missing offset advancement in `buread`/`buwrite` breaks sequential multi-chunk reads/writes to memory card saves.
- **Suggested Fix**: Validate `a0 < 32` in `psxBios_lseek`; validate `a1 < (MCD_SIZE / 128)` (and check `PSXM(a2) != NULL`) in `_card_read`/`_card_write`; bounds-check `offset + a2 <= MCD_SIZE` and advance `FDesc[1 + slot].offset += a2` in `buread`/`buwrite`; and use bounded copies (`strncpy` with NUL termination) in `buopen`.

### BUG-067 — `[HIGH]` `[logic-bug]` psxBios_firstfile always returns non-NULL even when no memcard file matches, plus ffile[64] overflow

- **Status**: `[ ] Open`
- **Location**: [psxbios.c:1417-1473](file:///Users/kbld/WiiSXRX/psxbios.c#L1417-L1473) (`psxbios.c`) — `psxBios_firstfile`
- **Details**: In `psxBios_firstfile`, lines 1464 and 1469 unconditionally execute `v0 = _dir;` immediately after `bufile(1)` / `bufile(2)`, overwriting `v0 = 0` even when `bufile` found no matching file on the memory card. Additionally, line 1459 performs an unbounded `strcpy(ffile, Ra0)` into `char ffile[64]`, and if `Ra0` is shorter than 5 bytes (e.g. `"bu00"`), `pfile = ffile + 5` points past the NUL terminator into stale bytes. In `bufile` (line 1432), `strcpy(dir->name+i, ptr+i)` is unbounded against the 20-byte `dir->name`.
- **Impact**: HLE games calling `firstfile("bu00:*", &dir)` on an empty memory card or checking for a nonexistent save always receive a non-NULL pointer to an uninitialized `DIRENTRY`, breaking save-file detection and enumeration; long paths overflow `ffile[64]` in BSS.
- **Suggested Fix**: Remove the unconditional `v0 = _dir;` statements at lines 1464 and 1469 (since `bufile` already sets `v0 = _dir` on a match). Use `strncpy(ffile, Ra0, sizeof(ffile) - 1); ffile[sizeof(ffile) - 1] = 0;`, verify `strlen(ffile) >= 5`, and bound copies into `dir->name` to 20 bytes.

### BUG-068 — `[HIGH]` `[memory-safety]` Missing a0 & 3 mask and NULL check in psxBios_ChangeClearRCnt causes crash or RAM corruption

- **Status**: `[ ] Open`
- **Location**: [psxbios.c:1748-1762](file:///Users/kbld/WiiSXRX/psxbios.c#L1748-L1762) (`psxbios.c`) — `psxBios_ChangeClearRCnt`
- **Details**: Unlike `SetRCnt`, `GetRCnt`, `StartRCnt`, `StopRCnt`, and `ResetRCnt` (lines 849, 870, 881, 893, 905) which all mask `a0 &= 0x3`, `psxBios_ChangeClearRCnt` computes `ptr = (u32*)PSXM((a0 << 2) + 0x8600);` directly from raw guest `a0` and dereferences `*ptr` without checking for `NULL`. Passing a standard PSX root-counter spec `0xF2000000..0xF2000003` computes `0xC8008600..0xC800860C`, where `PSXM()` returns `NULL`; other values `a0 >= 4` overwrite arbitrary guest RAM.
- **Impact**: Immediate NULL pointer dereference crash on Wii/GC if a game passes `RCntCNT0..3` (`0xF200000x`), or arbitrary guest RAM corruption if `a0 >= 4`.
- **Suggested Fix**: Mask `a0 &= 0x3;` before computing `(a0 << 2) + 0x8600` and check `if (ptr != NULL)` before dereferencing.

### BUG-069 — `[HIGH]` `[logic-bug]` bfreezes/bfreezeslast save and restore only 1 element of regs, SysIntRP, Thread, and FDesc

- **Status**: `[ ] Open`
- **Location**: [psxbios.c:2393-2394, 2465-2470](file:///Users/kbld/WiiSXRX/psxbios.c#L2393-L2394) (`psxbios.c`) — `psxBiosFreeze`
- **Details**: `bfreezes(ptr)` and `bfreezeslast(ptr)` expand to `bfreeze(ptr, sizeof(*ptr))` (`psxbios.c:2393-2394`), which expects a pointer to an array (like `&signature` at line 2446). However, lines 2465, 2466, 2468, and 2470 pass bare array names `regs` (`u32[35]`), `SysIntRP` (`u32[8]`), `Thread` (`TCB[8]`), and `FDesc` (`FileDesc[32]`), which decay to element pointers. `sizeof(*ptr)` therefore evaluates to 4 bytes instead of 140 (`regs`), 4 instead of 32 (`SysIntRP`), `sizeof(TCB)` instead of `8 * sizeof(TCB)` (`Thread`), and `sizeof(FileDesc)` instead of `32 * sizeof(FileDesc)` (`FDesc`).
- **Impact**: Even after fixing the inverted `Config.HLE` check, only element 0 of `regs`, `SysIntRP`, `Thread`, and `FDesc` is serialized or restored across savestates, losing all secondary interrupt chains, threads, open memory card descriptors, and saved exception registers.
- **Suggested Fix**: Pass `&regs`, `&SysIntRP`, `&Thread`, and `&FDesc` to `bfreezes`/`bfreezeslast` (or use `bfreeze(regs, sizeof(regs))` explicitly for each array).

### BUG-070 — `[HIGH]` `[memory-safety]` GPU_dw and mem2vram read 1-byte Rsp[4] instead of 32-bit pointer at sp+16, and GPU_dw underflows on size==0

- **Status**: `[ ] Open`
- **Location**: [psxbios.c:689-725](file:///Users/kbld/WiiSXRX/psxbios.c#L689-L725) (`psxbios.c`) — `psxBios_GPU_dw`
- **Details**: `Rsp` is defined as `(char*)SANE_PSXM(sp)` (`psxbios.c:186`). In `psxBios_GPU_dw` (line 701: `ptr = (long*)PSXM(Rsp[4])`) and `psxBios_mem2vram` (line 720: `psxHwWrite32(0x1f8010a0, (unsigned long)Rsp[4])`), `Rsp[4]` reads a single byte at `sp + 4` instead of the 32-bit little-endian 5th MIPS O32 stack argument at `sp + 16` (`PSXMu32(sp + 16)`). Furthermore, `psxBios_GPU_dw` does not check `ptr != NULL`, and its `do { ... } while(--size);` loop (lines 702-705) underflows `size` to `-1` and iterates 2^32 times if `a2 == 0` or `a3 == 0`.
- **Impact**: Both `GPU_dw` and `mem2vram` HLE calls read VRAM upload pixels from bogus guest address `0x00..0xFF` instead of the caller's image pointer, corrupting GPU uploads; a zero width/height call to `GPU_dw` walks off the end of `psxM` and crashes the Wii/GC.
- **Suggested Fix**: Read the 5th argument as `u32 src = psxMu32(sp + 16);`, verify `ptr = (u32*)PSXM(src)` is non-NULL, and guard the loop with `while (size-- > 0)` in `psxBios_GPU_dw` (and pass `src` to `psxHwWrite32(0x1f8010a0, src)` in `psxBios_mem2vram`).

### BUG-071 — `[MEDIUM]` `[undefined-behavior]` Negative shift UB (1 << -1) and signed shift UB (1 << 31) in MTC2 LZCS/LZCR loop

- **Status**: `[ ] Open`
- **Location**: [gte.c:215-231](file:///Users/kbld/WiiSXRX/gte.c#L215-L231) (`gte.c`) — `MTC2`
- **Details**: In `MTC2` case 30 (LZCS/LZCR calculation), when `value == 0xFFFFFFFF` (`a == -1`), `a ^= 0xffffffff` sets `a = 0`. The loop `for (i=31; (a & (1 << i)) == 0 && i >= 0; i--);` evaluates `1 << i` BEFORE checking `i >= 0`. This invokes signed left-shift overflow UB (`1 << 31`) on the first iteration and negative shift-count UB (`1 << -1`) after `i == 0`. Under GCC 15 with `-Ofast`, the compiler may assume `i >= 0` is never violated after `1 << i` and miscompile the loop (potentially into an infinite loop).
- **Impact**: Undefined behavior on every `MTC2` write to `LZCS` (and negative shift UB on `0xFFFFFFFF`), risking miscompilation or hangs under GCC 15 `-Ofast`.
- **Suggested Fix**: Check `i >= 0` before the shift and use an unsigned literal `1u << i` (or compute `LZCR` directly with `(a == 0 || a == -1) ? 32 : __builtin_clz(a < 0 ? ~a : a)`).

### BUG-072 — `[MEDIUM]` `[emulation-accuracy]` Wrong MAC overflow flag bits, 32-bit overflow before s64 widening in RTPS/MVMVA, wrong MVMVA sf=0 translation, and wrong FlimE clamp

- **Status**: `[ ] Open`
- **Location**: [gte.c:294-320, 378, 429-433, 692-756](file:///Users/kbld/WiiSXRX/gte.c#L294-L320) (`gte.c`) — `FNC_OVERFLOW1..4 / GTE_RTPS1 / gteMVMVA / FlimE`
- **Details**: Several GTE math/flag helpers are incorrect: (1) `FNC_OVERFLOW1..3` (lines 294-313) set bits 29/28/27 on negative overflow and 26/25/24 on positive overflow — off by 1 bit and sign-inverted vs PS1 hardware (positive = 30/29/28, negative = 27/26/25; bit 24 is IR1 saturation) — and check 32-bit instead of 44-bit bounds; `FNC_OVERFLOW4` (lines 315-320) also swaps bits 16 and 15. (2) `GTE_RTPS1` (lines 430-432) and `_MVMVA_FUNC` (lines 693-695) accumulate three `s16 * s16` products in 32-bit signed `int`/`long` before `>> 12` or `s64` conversion, overflowing `INT32_MAX` (max sum `3 * 32768^2 = 3.22e9`) and making `FNC_OVERFLOW1..3` unreachable in `GTE_RTPS1`. (3) `gteMVMVA` (lines 735-756) adds `gteTRX`/`gteRBK`/`gteRFC` without `<< 12` when `sf == 0`. (4) `FlimE` (line 378) clamps `gteIR0` to `[0, 65535]` instead of `[0, 4096]`.
- **Impact**: Incorrect `gteFLAG` bits, silent 32-bit wrap-around on large vertex/matrix transforms in `RTPS`/`RTPT`/`MVMVA`, 4096x wrong translation vector in `MVMVA` with `sf == 0`, and out-of-range `IR0` depth-cueing values.
- **Suggested Fix**: Use 64-bit accumulators for matrix products and check 44-bit MAC1..3 bounds setting bits 30/29/28 (pos) and 27/26/25 (neg) (and 16 pos / 15 neg for MAC0); add `(s64)TR << 12` before applying the `sf` right shift in `gteMVMVA`; and clamp `FlimE` to `[0, 4096]`.

### BUG-073 — `[MEDIUM]` `[memory-safety]` Unchecked PSXM NULL derefs, unskipped 0xFE00 padding, and unbounded mdec_rl/image access in MDEC DMA

- **Status**: `[ ] Open`
- **Location**: [mdec.c:242-288, 350-380](file:///Users/kbld/WiiSXRX/mdec.c#L242-L288) (`mdec.c`) — `psxDma0 / psxDma1 / rl2blk`
- **Details**: `psxDma0` (line 243) and `psxDma1` (line 270) dereference `PSXM(adr)` without checking for `NULL`. In `rl2blk` (lines 359-369), leading `NOP` (`0xfe00`) padding halfwords between blocks are not skipped — causing `0xfe00` to be parsed as a block header (`q_scale = 63, DC = -512`) and desynchronizing the bitstream — and `mdec_rl++` is incremented in an unbounded loop with no check against `mdec.rlsize` or the end of `psxM`. Likewise, `psxDma1` does not verify that `image` writes remain inside `psxM`.
- **Impact**: Unmapped MDEC DMA addresses cause NULL pointer dereferences; padded MDEC bitstreams corrupt video decoding; and missing `0xfe00` EOB markers or oversized DMA1 transfers cause unbounded OOB reads past `psxM` (and OOB writes past `psxM` via `image`).
- **Suggested Fix**: Check `PSXM(adr) != NULL` in `psxDma0` and `psxDma1`, pass an end pointer (`mdec_rl_end` bounded by `psxM + 0x200000` and `mdec.rlsize`) into `rl2blk`, skip leading `0xfe00` words before block headers, and clamp DMA1 macroblock count so `image` stays within `psxM`.

### BUG-074 — `[MEDIUM]` `[emulation-accuracy]` Double-swapped Cr/Cb pointers and R/B outputs apply wrong YCbCr-to-RGB coefficients to all FMVs

- **Status**: `[ ] Open`
- **Location**: [mdec.c:394, 409-412, 433-434, 482-483](file:///Users/kbld/WiiSXRX/mdec.c#L394) (`mdec.c`) — `yuv2rgb15 / yuv2rgb24 / MAKERGB15 / RGB24`
- **Details**: `rl2blk` decodes PS1 MDEC blocks in hardware order: Cr (block 0), Cb (block 1), Y1..Y4 (blocks 2..5). However, `yuv2rgb15` (lines 433-434) and `yuv2rgb24` (lines 482-483) swap them (`Cbblk = blk; Crblk = blk + DCTSIZE2;`), while `MAKERGB15` (line 394) and `RGB24` (lines 409-412) simultaneously swap R and B output channels (placing `R` in B's bits/byte and `B` in R's bits/byte). As a result, although red and blue land in the right positions, `Cr` is multiplied by `MULB` (`1.772` instead of `1.402`), `Cb` is multiplied by `MULR` (`1.402` instead of `1.772`), and `G` computes `-0.3437*Cr - 0.7143*Cb` instead of `-0.7143*Cr - 0.3437*Cb`.
- **Impact**: Every MDEC FMV has distorted YCbCr-to-RGB color reproduction (over-saturated reds, under-saturated blues, and shifted green tint).
- **Suggested Fix**: Set `Crblk = blk; Cbblk = blk + DCTSIZE2;` in both `yuv2rgb15` and `yuv2rgb24`, put `R` in bits 0..4 and `B` in bits 10..14 in `MAKERGB15`, and put `R` at `image[n+0]` and `B` at `image[n+2]` in `RGB24`.

### BUG-075 — `[MEDIUM]` `[endianness]` Broken CPE/COFF detection (u32 mybuf + missing SWAP16) and unchecked PSXM/error return in EXE loader

- **Status**: `[ ] Open`
- **Location**: [misc.c:343-411](file:///Users/kbld/WiiSXRX/misc.c#L343-L411) (`misc.c`) — `PSXGetFileType / Load`
- **Details**: In `PSXGetFileType`, `mybuf` is declared as `u32 mybuf[2048]` (line 345), so line 358 (`mybuf[0]=='C' && mybuf[1]=='P' && mybuf[2]=='E'`) compares 32-bit words at byte offsets 0, 4, and 8 instead of bytes 0, 1, and 2, making CPE detection impossible. Line 362 (`coff_hdr->f_magic == 0x0162`) compares raw little-endian bytes from disk without `SWAP16` on big-endian PPC (reading `0x6201`). In `Load`, line 380 returns `retval = 0` (success) when `isoFile_readFile` fails to open/read the file, and line 388 passes `PSXM(SWAP32(tmpHead.t_addr))` to `isoFile_readFile` without checking for `NULL` or verifying that `t_addr + t_size` stays within the 2 MB `psxM` buffer.
- **Impact**: Homebrew CPE/COFF files are misclassified as invalid on Wii/GC, unreadable executable files falsely report load success (`0`), and malformed PSX-EXE headers with bad `t_addr`/`t_size` can write to `NULL` or overflow `psxM`.
- **Suggested Fix**: Declare `u8 mybuf[2048]` in `PSXGetFileType`, check `SWAP16(coff_hdr->f_magic) == 0x0162`, return `-1` on read error in `Load`, and validate `PSXM(t_addr) != NULL` and `(t_addr & 0x1fffff) + t_size <= 0x200000` before reading the executable payload.

### BUG-076 — `[MEDIUM]` `[memory-safety]` Unchecked priority index a0 allows out-of-bounds write on SysIntRP[8]

- **Status**: `[ ] Open`
- **Location**: [psxbios.c:1724-1746](file:///Users/kbld/WiiSXRX/psxbios.c#L1724-L1746) (`psxbios.c`) — `psxBios_SysEnqIntRP / psxBios_SysDeqIntRP`
- **Details**: `psxBios_SysEnqIntRP` (line 1729) and `psxBios_SysDeqIntRP` (line 1743) write `SysIntRP[a0] = a1;` and `SysIntRP[a0] = 0;` without validating `a0 < 8` against `static u32 SysIntRP[8]`.
- **Impact**: A guest passing `a0 >= 8` performs an out-of-bounds write into static BSS memory adjacent to `SysIntRP`.
- **Suggested Fix**: Check `if (a0 < 8)` before writing `SysIntRP[a0]`.

### BUG-077 — `[MEDIUM]` `[memory-safety]` psxBios_strtok(NULL, delim) maps a0==0 to psxM[0] and writes NULs into PSX kernel RAM

- **Status**: `[ ] Open`
- **Location**: [psxbios.c:453-461](file:///Users/kbld/WiiSXRX/psxbios.c#L453-L461) (`psxbios.c`) — `psxBios_strtok`
- **Details**: In `psxBios_strtok`, `pcA0` is initialized from `Ra0` (`SANE_PSXM(a0)`). When guest code makes the standard continuation call `strtok(NULL, delim)` (`a0 == 0`), `SANE_PSXM(0)` evaluates to `&psxM[0]` (non-NULL) instead of `NULL`. `strtok(pcA0, Ra1)` therefore begins tokenizing guest memory starting at `0x00000000`, overwriting bytes in PSX kernel RAM with NUL terminators, and even if `NULL` were passed, `v0 = a0 + pcRet - pcA0` would compute a host pointer instead of a guest address.
- **Impact**: Any HLE game using `strtok(NULL, delim)` fails to tokenize strings and corrupts PSX low memory / HLE vectors at `0x00000000`.
- **Suggested Fix**: Track the guest base pointer (or pass `a0 ? (char*)PSXM(a0) : NULL` to `strtok` and convert `pcRet` back to a guest address via `(u32)((u8*)pcRet - (u8*)psxM) | 0x80000000` or relative to the saved base).

### BUG-078 — `[MEDIUM]` `[memory-safety]` Stack buffer overflow, trailing-% OOB read, and NULL %s dereference in psxBios_printf

- **Status**: `[ ] Open`
- **Location**: [psxbios.c:553-624](file:///Users/kbld/WiiSXRX/psxbios.c#L553-L624) (`psxbios.c`) — `psxBios_printf`
- **Details**: `psxBios_printf` formats into fixed stack buffers `char tmp[1024]` and `char tmp2[1024]` using unbounded `sprintf` and pointer increments (`*ptmp++`, `tmp2[j++]`). Furthermore, if the format string ends with a trailing `'%'`, `Ra0[++i]` reads `'\0'`, exits the format switch, and line 611 (`i++`) advances past the NUL terminator into arbitrary subsequent guest memory. For `%s` (line 607), `(char*)PSXM(psxMu32(t))` is passed to `sprintf` without checking for `NULL`. All of this runs on every guest `printf` call even though line 621 (`SysPrintf(tmp)`) is commented out.
- **Impact**: Long guest `printf` outputs, malformed format specifiers, trailing `'%'`, or invalid `%s` pointers cause stack buffer overflows or NULL-dereference crashes on Wii/GC.
- **Suggested Fix**: Use `snprintf` with remaining buffer size checks for `tmp` and `tmp2`, check `if (!Ra0[i]) break;` after `++i`, and substitute `"(null)"` when `PSXM(psxMu32(t))` is `NULL` (or short-circuit when output logging is disabled).

### BUG-079 — `[MEDIUM]` `[emulation-accuracy]` 33-bit typo 0x010000401 in psxBios_GPU_SendPackets clears DMA start bit

- **Status**: `[ ] Open`
- **Location**: [psxbios.c:748-765](file:///Users/kbld/WiiSXRX/psxbios.c#L748-L765) (`psxbios.c`) — `psxBios_GPU_SendPackets`
- **Details**: `psxBios_GPU_SendPackets` writes `0x010000401` (9 hex digits = 33 bits) to `0x1f8010a8` (DMA2 CHCR) at line 754. When truncated to `u32`, this becomes `0x00000401`, clearing bit 24 (the DMA start/busy bit `0x01000000`) required by `psxHwWrite32` / `psxDma2` (`psxdma.c:126` expects `0x01000401`). Similarly, `psxBios_sys_a0_4c` (lines 760-762) passes 7-digit values `0x0400000`, `0x0200000`, `0x0100000` to `GPU_writeData` instead of GP1 control words `0x04000000`, `0x02000000`, `0x01000000` to `GPU_writeStatus`.
- **Impact**: HLE `SendPackets` (`A0:4B`) never triggers the GPU linked-list DMA transfer, dropping all packets submitted via that BIOS call.
- **Suggested Fix**: Fix line 754 to `psxHwWrite32(0x1f8010a8, 0x01000401);` and fix lines 760-762 to write `0x04000000`, `0x02000000`, `0x01000000` via `GPU_writeStatus`.

### BUG-080 — `[LOW]` `[memory-safety]` Off-by-one OOB write, missing SWAP16 on CLUT, and unterminated Name in GetMcdBlockInfo

- **Status**: `[ ] Open`
- **Location**: [sio.c:497-572](file:///Users/kbld/WiiSXRX/sio.c#L497-L572) (`sio.c`) — `GetMcdBlockInfo`
- **Details**: In `GetMcdBlockInfo`, the loop `for (i=0; i < 48; i++)` reads 96 bytes starting at `block * 8192 + 4` (overrunning the 64-byte Shift-JIS title into the icon CLUT at `+0x60`) and then writes `str[i] = 0;` at line 542 — if 48 non-zero halfwords are read, `Info->Title[48] = 0` writes 1 byte past `char Title[48]` into `Info->sTitle[0]`. At line 547, `clut[i] = *((unsigned short*)ptr);` reads little-endian PS1 CLUT entries without `SWAP16` on big-endian PPC. At line 571, `strncpy(Info->Name, ptr, 16);` does not NUL-terminate `char Name[16]`.
- **Impact**: 1-byte OOB write into `McdBlock.sTitle`, corrupted icon palette colors on big-endian Wii/GC, and potentially unterminated `McdBlock.Name` if `GetMcdBlockInfo` is invoked. (Currently has no active callers in WiiSXRX.)
- **Suggested Fix**: Limit the Shift-JIS title loop to `i < 32` (64 bytes, or `i < 47` for `Title[48]`), apply `SWAP16` when reading `clut[i]`, validate `data != NULL` and `block < 16`, and NUL-terminate `Info->Name[15] = 0` (or enlarge `Name[17]`).

---

## 4. CD-ROM, XA Audio Decoder & cdrmooby28

**Files reviewed (23)** · **Bugs: 28** (Critical: 3, High: 12, Medium: 8, Low: 5)

### BUG-081 — `[CRITICAL]` `[memory-safety]` Use-after-free of TrackParser* tp on multi-track discs (and leak on exception)

- **Status**: `[ ] Open`
- **Location**: [CDInterface.hpp:122-145](file:///Users/kbld/WiiSXRX/cdrmooby28/CDInterface.hpp#L122-L145) (`cdrmooby28/CDInterface.hpp`) — `CDInterface::open`
- **Details**: In CDInterface::open(), TrackParser* tp is deleted at line 126 immediately after copying trackList, and then dereferenced twice via tp->getPregapLength() at line 131 (passed to new PlayCDDAData) and line 144 (passed to image->setPregap) whenever trackList.size() > 2. Between lines 126 and 144, PlayCDDAData, FileInterfaceFactory, and SubchannelDataFactory perform multiple heap allocations that can overwrite the freed TrackParser object. Additionally, if tp->parse() or tp->postProcess() throws an exception (lines 123-124), tp is leaked.
- **Impact**: Deterministic heap use-after-free on every multi-track PS1 disc (any game with CDDA tracks). Corrupted pregapLength values corrupt CDLength and every subsequent sector seek after track 2, or crash the emulator.
- **Suggested Fix**: Copy `CDTime pregap = tp->getPregapLength();` before `delete tp;` (or manage `tp` with `std::unique_ptr<TrackParser>` so it is also freed on exception) and pass `pregap` to `PlayCDDAData` and `image->setPregap()`.

### BUG-082 — `[CRITICAL]` `[logic-bug]` Missing isoFile_deinit(&isoFile) on open/close leaves stale FILE* open on disc swap

- **Status**: `[ ] Open`
- **Location**: [FileInterface.cpp:155-165](file:///Users/kbld/WiiSXRX/cdrmooby28/FileInterface.cpp#L155-L165) (`cdrmooby28/FileInterface.cpp`) — `FileInterface::openFile`
- **Details**: FileInterface::openFile() calls isoFile_deinit(&cddaFile) before reusing FILE_BROWSER_CDDA_FILE_PTR (line 161), and SubchannelData.cpp calls isoFile_deinit(&subFile) before reusing FILE_BROWSER_SUB_FILE_PTR, but FileInterface::openFile() never calls isoFile_deinit(&isoFile) for FILE_BROWSER_ISO_FILE_PTR (lines 155-159). Furthermore, FileInterface::~FileInterface() (FileInterface.hpp:43-50) and the SubchannelData destructors never call isoFile_deinit(filePtr) on close. Because fileBrowser_libfatROM_readFile() caches open FILE* handles in fd[file->attr] (`if(!fd[file->attr]) fd[file->attr] = fopen(...)`), fd[0] stays open on the previously loaded disc image.
- **Impact**: Swapping discs via loadISOSwap() (or closing and reopening a different ISO on the same device without re-entering LoadRomFrame) silently keeps reading from Disc 1's cached FILE* handle instead of opening Disc 2, breaking multi-disc games and leaking open FILE* handles on CDRclose/CDRshutdown.
- **Suggested Fix**: Call `isoFile_deinit(&isoFile);` before `memcpy(&isoFile, &tempFile, ...)` in `FileInterface::openFile()`, and call `if (filePtr) isoFile_deinit(filePtr);` in `FileInterface::~FileInterface()` and the `SubchannelData` destructors.

### BUG-083 — `[CRITICAL]` `[memory-safety]` NULL pointer dereference and unbounded buffer read/write in cdrRead2 and psxDma3

- **Status**: `[ ] Open`
- **Location**: [cdrom.c:112-117, 969-982, 1052-1075](file:///Users/kbld/WiiSXRX/cdrom.c#L112-L117) (`cdrom.c`) — `StartReading / cdrRead2 / psxDma3`
- **Details**: Three compounding memory-safety flaws affect sector data transfers: (1) StartReading() sets `cdr.Readed = 0xff` (non-zero) while `cdr.pTransfer` is still NULL after cdrReset() (or pointing at the end of a prior sector); any cdrRead2() or psxDma3() before cdrReadInterrupt() sets `cdr.Readed = 0` passes `if (cdr.Readed == 0)` and dereferences NULL or reads past cdr.Transfer. (2) Neither cdrRead2() (`*cdr.pTransfer++`) nor psxDma3() (`cdsize = (bcr & 0xffff) * 4; memcpy(ptr, cdr.pTransfer, cdsize); cdr.pTransfer += cdsize;`) bounds-checks `cdr.pTransfer` against `cdr.Transfer + 2352`, allowing up to 262 KB out-of-bounds reads past cdr.Transfer. (3) psxDma3() does not check that `madr + cdsize` fits within the 2 MB PSX RAM (`psxM`), permitting OOB writes past `psxM`.
- **Impact**: NULL pointer dereference crash (DSI exception on Wii/GC) or arbitrary out-of-bounds read from cdrStruct / out-of-bounds write past psxM when a game reads CD data early, requests oversized DMA3 transfers, or issues repeated PIO/DMA reads.
- **Suggested Fix**: Initialize `cdr.pTransfer = cdr.Transfer` in `cdrReset()`, do not treat `cdr.Readed == 0xff` as ready (`if (cdr.Readed != 1)` instead of `== 0`), track remaining bytes in the transfer buffer (clamping or rejecting reads past `cdr.Transfer + 2340`), and clamp `psxDma3` writes to `psxM` bounds.

### BUG-084 — `[HIGH]` `[memory-safety]` Stack buffer overflow via unbounded strcpy into fileBrowser_file::name[128]

- **Status**: `[ ] Open`
- **Location**: [FileInterface.cpp:146-148](file:///Users/kbld/WiiSXRX/cdrmooby28/FileInterface.cpp#L146-L148) (`cdrmooby28/FileInterface.cpp`) — `FileInterface::openFile`
- **Details**: fileBrowser_file::name has fixed size FILE_BROWSER_MAX_PATH_LEN (128 bytes in Gamecube/fileBrowser/fileBrowser.h:30,46), yet FileInterface::openFile() (line 148) and SubchannelData.cpp (lines 35, 45, 54, 78, 119, 193) copy std::string paths into `tempFile.name` with unbounded `strcpy()`. Paths constructed from directory + CUE-referenced image filename or `fileroot + ".sub"` can easily exceed 127 bytes.
- **Impact**: Stack buffer overflow corrupting `tempFile` fields (discoffset, offset, size, attr) and stack frames whenever an image, CUE-referenced BIN, or subchannel path is >= 128 characters.
- **Suggested Fix**: Check `str.size() >= FILE_BROWSER_MAX_PATH_LEN` (returning an error/throwing `Exception` if too long) or use `snprintf(tempFile.name, sizeof(tempFile.name), "%s", str.c_str())` in both `FileInterface.cpp` and `SubchannelData.cpp`.

### BUG-085 — `[HIGH]` `[memory-safety]` Missing NULL checks on theCD and invalid NULL+12 pointer returned by Mooby2CDRgetBuffer

- **Status**: `[ ] Open`
- **Location**: [Open.cpp:122-235](file:///Users/kbld/WiiSXRX/cdrmooby28/Open.cpp#L122-L235) (`cdrmooby28/Open.cpp`) — `Mooby2CDRgetBuffer`
- **Details**: None of the Mooby2CDR* entry points (play, stop, getStatus, getTN, getBufferSub, getTD, readTrack, getBuffer) check `if (!theCD)` before dereferencing `theCD`, even though Mooby2CDRinit(), Mooby2CDRclose(), and failed Mooby2CDRopen() set `theCD = NULL`. In addition, Mooby2CDRgetBuffer() returns `theCD->readDataPointer() + 12` unconditionally (line 234). Before the first seek, `FileInterface::bufferPointer` is NULL, so `Mooby2CDRgetBuffer()` returns `0x0000000C` instead of NULL, bypassing cdrom.c:608's `if (buf == NULL)` check.
- **Impact**: Immediate NULL pointer dereference crash if any CDR callback is invoked after failed open or close (e.g., menu calls to Mooby2CDRgetTN), and invalid read from address 0x0000000C in `memcpy(cdr.Transfer, buf, 2340)` if CDR_getBuffer() is called before a successful seek.
- **Suggested Fix**: Guard all `Mooby2CDR*` functions with `if (!theCD) return -1;` (or `NULL` for pointer-returning functions), and in `Mooby2CDRgetBuffer()` check `unsigned char *p = theCD->readDataPointer(); return p ? p + 12 : NULL;`.

### BUG-086 — `[HIGH]` `[logic-bug]` Uncaught C++ exceptions cross extern "C" boundary and crash emulator on invalid track or seek past EOF

- **Status**: `[ ] Open`
- **Location**: [Open.cpp:200-235](file:///Users/kbld/WiiSXRX/cdrmooby28/Open.cpp#L200-L235) (`cdrmooby28/Open.cpp`) — `Mooby2CDRgetTD / Mooby2CDRreadTrack`
- **Details**: Mooby2CDRgetTD() calls `theCD->getTrackInfo(...)` (which throws `Exception` whenever `track >= trackList.size()`), and Mooby2CDRreadTrack() calls `theCD->moveDataPointer(now)` -> `FileInterface::seek()` (which throws `Exception("Seek past end of disc")` whenever `seekTime >= CDLength`). Neither extern "C" entry point (nor CD_GetTD / CD_Read) catches exceptions, whereas cdrom.c:148 and cdrom.c:370 expect a `-1` return value on error.
- **Impact**: Any PS1 game that queries an out-of-range track number (e.g., probing tracks or lead-out 0xAA) or seeks past the end of the disc image throws an uncaught C++ exception across the extern "C" boundary into C code (cdrom.c), invoking std::terminate() and immediately aborting the emulator.
- **Suggested Fix**: Wrap `Mooby2CDRgetTD`, `Mooby2CDRreadTrack`, `CD_GetTD`, and `CD_Read` in `try { ... } catch (...) { return -1; }` (or `NULL` for `CD_Read`).

### BUG-087 — `[HIGH]` `[logic-bug]` SBISubchannelData::openFile fails on 100% of SBI files due to offset 0 start and wrong record stride

- **Status**: `[ ] Open`
- **Location**: [SubchannelData.cpp:114-170](file:///Users/kbld/WiiSXRX/cdrmooby28/SubchannelData.cpp#L114-L170) (`cdrmooby28/SubchannelData.cpp`) — `SBISubchannelData::openFile`
- **Details**: SBISubchannelData::openFile() has four bugs that make .sbi parsing fail 100% of the time: (1) Line 138 starts the record loop at `i = 0` instead of `i = 4`, re-reading the 4-byte "SBI\0" file header where `buffer[3] == 0` and immediately throwing "Unknown buffer type in SBI file". (2) Line 138 increments `i += 4` and seeks to `i` (line 140), failing to advance past the 10-byte payload (type 1) or 3-byte payload (type 2/3) of each record. (3) Line 133 `string((char*)&buffer) != string("SBI")` treats non-NUL-terminated 4-byte stack array `buffer[4]` as a C-string, reading out of bounds on non-SBI files. (4) If `isoFile_open(&tempFile)` fails (line 120), `filePtr` remains NULL and lines 130/138 dereference NULL.
- **Impact**: 100% of .sbi subchannel files (used for PAL LibCrypt games) fail to load and throw an exception that aborts opening the disc image; invalid files trigger a stack OOB read.
- **Suggested Fix**: Throw an exception if `isoFile_open` fails, validate the header with `memcmp(buffer, "SBI\0", 4) != 0`, start the loop at `i = 4`, and advance `i` by `4 + 10` (case 1) or `4 + 3` (cases 2 and 3) instead of `i += 4`.

### BUG-088 — `[HIGH]` `[logic-bug]` M3SSubchannelData::openFile advances by 4 bytes instead of 16 bytes per record

- **Status**: `[ ] Open`
- **Location**: [SubchannelData.cpp:188-216](file:///Users/kbld/WiiSXRX/cdrmooby28/SubchannelData.cpp#L188-L216) (`cdrmooby28/SubchannelData.cpp`) — `M3SSubchannelData::openFile`
- **Details**: In M3SSubchannelData::openFile(), each M3S record is 16 bytes (`isoFile_readFile(filePtr, (char*)&buffer, 16)`), yet line 203 increments the file offset by `i += 4` instead of `i += 16` and seeks to `i` at line 205. Additionally, if `isoFile_open(&tempFile)` fails at line 194, `filePtr` remains NULL and line 203 dereferences `filePtr->size`.
- **Impact**: Every .m3s subchannel frame after the first reads overlapping 4-byte-shifted garbage and only covers the first 15 seconds of minute 3 before hitting the 04:00:00 loop exit, breaking M3S LibCrypt subchannel emulation.
- **Suggested Fix**: Change the loop increment to `i += 16` (checking `i + 16 <= filePtr->size`), copy only the 10 Q-subchannel bytes into `subf.subData[12]` (or 12 with CRC), and throw an exception if `isoFile_open` fails.

### BUG-089 — `[HIGH]` `[logic-bug]` CUE/CCD parsers fail or drop final track without trailing newline, and break on REM/CATALOG/tabs

- **Status**: `[ ] Open`
- **Location**: [TrackParser.cpp:104-170, 187-247](file:///Users/kbld/WiiSXRX/cdrmooby28/TrackParser.cpp#L104-L170) (`cdrmooby28/TrackParser.cpp`) — `CueParser::parse / CCDParser::parse`
- **Details**: Three concrete parser bugs break common CUE and CCD files: (1) Both CueParser::parse() (line 116) and CCDParser::parse() (line 198) enable `theCueSheet.exceptions(ios::eofbit|ios::badbit|ios::failbit)`. When a .cue or .ccd file lacks a trailing newline on its last line, `getline()` sets `eofbit` and throws `ios::failure` before the loop body processes that line: in CueParser, `doneReading` is `false` after `TRACK`, causing the entire disc open to fail; in CCDParser, single-track discs fail and multi-track discs silently drop the final track. (2) CueParser::parse() (lines 123-128) assumes line 1 always contains a quoted `"filename"`; leading `REM`/`CATALOG` lines or unquoted `FILE` lines yield `npos` and corrupt `cuefilename`. (3) `word()` (Utils.hpp:115, 119) only splits on ASCII space `' '`, not `'\t'` or `'\r'`, silently skipping every tab-indented `TRACK`/`PREGAP`/`INDEX` line.
- **Impact**: Valid Redump/CDRWin/CloneCD .cue and .ccd files without a trailing newline, with leading REM/CATALOG lines, or with tab indentation fail to open or lose tracks and CDDA boundaries.
- **Suggested Fix**: Do not set `ios::eofbit` in `theCueSheet.exceptions()` (iterate with `while (std::getline(theCueSheet, thisLine))`), scan lines for `FILE` instead of assuming line 1 is `FILE "..."`, guard `find('"') != npos`, and split on `" \t\r"` in `Utils.hpp::word()`.

### BUG-090 — `[HIGH]` `[emulation-accuracy]` CdlGetlocP reads all Subchannel Q fields shifted by 1 byte due to struct SubQ offset mismatch

- **Status**: `[ ] Open`
- **Location**: [cdrom.c:318-327](file:///Users/kbld/WiiSXRX/cdrom.c#L318-L327) (`cdrom.c`) — `cdrInterrupt`
- **Details**: In CdlGetlocP, cdrom.c casts CDR_getBufferSub() to `struct SubQ *` (defined in plugins.h:128-137 with `char res0[11]` — 11 bytes before ControlAndADR, placing TrackNumber at offset 12, IndexNumber at 13, TrackRelativeAddress at 14..16, and AbsoluteAddress at 18..20). However, Mooby2CDRgetBufferSub() returns byte 0 of the standard 96-byte raw PW subchannel frame (SubchannelData.hpp:77-87), where the P-channel occupies 12 bytes (0..11) and Q-channel begins at byte 12 (ControlAndADR=12, TrackNumber=13, IndexNumber=14, TrackRelativeAddress=15..17, Zero=18, AbsoluteAddress=19..21).
- **Impact**: Every CdlGetlocP call returns all 8 result bytes shifted by 1 byte: TrackNumber is reported as 0x41 (ControlAndADR), IndexNumber as TrackNumber, TrackRelativeAddress as {Index, RelMin, RelSec}, and AbsoluteAddress as {0x00, AbsMin, AbsSec}. Breaks games checking disc position, audio playback position, and LibCrypt subchannel protection.
- **Suggested Fix**: Fix `struct SubQ` in `plugins.h` to have `char res0[12];` (and `unsigned char CRC[2];` before `res1[72]`, total 96 bytes), or offset into the raw 96-byte buffer at byte 12 (`sub + 12`) in `cdrom.c`.

### BUG-091 — `[HIGH]` `[emulation-accuracy]` Inverted cdr.Muted leaves XA audio muted at reset, and XA filter checks File even when disabled

- **Status**: `[ ] Open`
- **Location**: [cdrom.c:628-640, 855-867, 1087-1092](file:///Users/kbld/WiiSXRX/cdrom.c#L628-L640) (`cdrom.c`) — `cdrReadInterrupt / cdrReset`
- **Details**: In cdrom.c, CdlMute sets `cdr.Muted = 0`, CdlDemute sets `cdr.Muted = 1`, and cdrReadInterrupt() only plays XA audio when `cdr.Muted == 1` (line 628), inverting the field so 1 means unmuted and 0 means muted. However, cdrReset() zeroes the entire `cdr` struct (`cdr.Muted = 0`) and neither cdrReset(), CdlInit, nor CdlReset sets `cdr.Muted = 1`, leaving XA audio muted by default on boot/reset (real PS1 hardware boots unmuted). Furthermore, line 630-631 checks `(cdr.Transfer[4 + 0] == cdr.File)` unconditionally even when the XA filter enable bit `cdr.Mode & 0x08` is clear, dropping XA audio sectors whose file number differs from `cdr.File` (default 1).
- **Impact**: Games that play XA-ADPCM audio without first sending an explicit CdlDemute command have completely silent XA audio; games that stream XA without enabling Setmode bit 3 (XA filter) lose audio whenever the XA file number != 1.
- **Suggested Fix**: Restore standard polarity (`CdlMute` sets `cdr.Muted = 1`, `CdlDemute`/reset/`CdlInit` set `cdr.Muted = 0`, check `cdr.Muted == 0` in `cdrReadInterrupt`), and gate BOTH `File` and `Channel` comparisons on `(cdr.Mode & 0x08)`: `(!(cdr.Mode & 0x08) || (cdr.Transfer[4 + 0] == cdr.File && cdr.Transfer[4 + 1] == cdr.Channel))`.

### BUG-092 — `[HIGH]` `[emulation-accuracy]` CD-ROM register Index 2/3 aliasing corrupts command, parameter FIFO, and IRQ enable state

- **Status**: `[ ] Open`
- **Location**: [cdrom.c:706-717, 731-751, 984-1005, 1018-1042](file:///Users/kbld/WiiSXRX/cdrom.c#L706-L717) (`cdrom.c`) — `cdrWrite0 / cdrWrite1 / cdrWrite2 / cdrWrite3`
- **Details**: cdrWrite0() writes `cdr.Ctrl = rt | (cdr.Ctrl & ~0x3)` without masking `rt & 0x3` (allowing upper bits to corrupt status flags), and cdrWrite1(), cdrWrite2(), and cdrWrite3() only test `cdr.Ctrl & 0x1` instead of `cdr.Ctrl & 0x3`. Thus writes to PS1 CD-ROM Index 2 and Index 3 registers (such as CD audio volume mixing via libcd CdMix()) alias onto Index 0 and Index 1: Index 2 writes to 0x1802 push volume bytes into `cdr.Param[]`, Index 2 writes of 0x80 to 0x1803 falsely start a sector transfer, Index 2 writes to 0x1801 execute spurious CD commands, and Index 3 writes to 0x1802 overwrite `cdr.Reg2` (a volume byte of 0x18 silently disables all CD-ROM IRQs at line 577; 0x07 sets ResultReady and clears index). Additionally, cdrWrite1() clobbers `cdr.Cmd = rt; cdr.OCUP = 0;` (lines 738-739) before checking `if (cdr.Ctrl & 0x1) return;` (line 750).
- **Impact**: Standard PS1 CD audio volume writes (CdMix) corrupt the CD-ROM parameter FIFO, trigger false commands/transfers, clear cdr.OCUP, or silently disable CD-ROM interrupts.
- **Suggested Fix**: Mask `rt & 0x3` in `cdrWrite0`, dispatch `cdrWrite1`/`cdrWrite2`/`cdrWrite3` explicitly on `cdr.Ctrl & 0x3` (handling Index 2/3 volume registers separately without touching command/param/IRQ state), and move `cdr.Cmd = rt; cdr.OCUP = 0;` after the Index 0 check in `cdrWrite1`.

### BUG-093 — `[HIGH]` `[memory-safety]` Out-of-bounds read past cdr.Result[8] in cdrRead1 after cdrWrite2(0x07)

- **Status**: `[ ] Open`
- **Location**: [cdrom.c:719-729, 988-995](file:///Users/kbld/WiiSXRX/cdrom.c#L719-L729) (`cdrom.c`) — `cdrRead1 / cdrWrite2`
- **Details**: In cdrWrite2() (lines 990-995), case 0x07 sets `cdr.ResultReady = 1` without resetting `cdr.ResultP = 0`. If `cdr.ResultP` is already equal to `cdr.ResultC` (e.g., after draining a previous command's response, or when `cdr.ResultC == 0`), subsequent calls to cdrRead1() execute `cdr.Result[cdr.ResultP++]` and check `if (cdr.ResultP == cdr.ResultC)` (exact equality). Because `cdr.ResultP` is now strictly greater than `cdr.ResultC`, `cdr.ResultReady` remains 1 for 255 reads until `unsigned char ResultP` wraps around modulo 256.
- **Impact**: Out-of-bounds read of up to 255 bytes past `cdr.Result[8]` into adjacent fields of `cdrStruct` (`ParamC`, `Reading`, `SetSector`, `Xa`, etc.) returned to the emulated PS1.
- **Suggested Fix**: In `cdrRead1()`, change the bounds check to `if (cdr.ResultP >= cdr.ResultC || cdr.ResultP >= sizeof(cdr.Result)) cdr.ResultReady = 0;` and guard indexing with `cdr.ResultP < sizeof(cdr.Result)`. In `cdrWrite2()` case `0x07`, do not set `cdr.ResultReady = 1` (or reset `cdr.ResultP = 0` only if `cdr.ResultC > 0`).

### BUG-094 — `[HIGH]` `[emulation-accuracy]` 8-bit XA-ADPCM decoding calls 4-bit decoder, duplicates channels, and doubles nsamples

- **Status**: `[ ] Open`
- **Location**: [decode_xa.c:133-263, 309-328](file:///Users/kbld/WiiSXRX/decode_xa.c#L133-L263) (`decode_xa.c`) — `xa_decode_data / parse_xa_audio_sector`
- **Details**: 8-bit XA-ADPCM decoding in decode_xa.c has multiple fatal bugs: (1) Level A loops (lines 136-164 stereo, 199-227 mono) pack 28 8-bit samples into 14 u16 words and then pass them to 4-bit ADPCM_DecodeBlock16(), which only reads 7 u16 words and interprets each byte as two 4-bit nibbles. (2) Both stereo and mono Level A loops extract the exact same `sound_datap + i` bytes for both the first and second blocks (duplicating left into right / unit 0 into unit 1) and never read bytes at offsets +2, +3, +6, +7... of each group. (3) parse_xa_audio_sector() (lines 326-327) sets `xdp->nsamples = 18 * 28 * 8` (halved for stereo) regardless of `xdp->nbits`, which is 2x the actual sample count for 8-bit mode (`nbits = 2`, producing 18*28*4 mono / 18*28*2 stereo samples), causing SPU FeedXA to read 2016 stale/uninitialized shorts past the decoded data. (4) 8-bit 18.9 kHz fails `(xdp->nbits == 8) && (xdp->freq == 37800)` and falls into the 4-bit decoder; invalid `nbits == 0` is not rejected with `-1`.
- **Impact**: Any PS1 game using 8-bit XA-ADPCM audio (Level A 37.8 kHz or 8-bit 18.9 kHz) produces completely garbled audio, wrong duration/pitch, duplicated channels, and playback of stale PCM buffer contents.
- **Suggested Fix**: Implement a dedicated 8-bit `ADPCM_DecodeBlock8()` function decoding 28 signed 8-bit samples per unit, extract interleaved 8-bit units correctly (`i*2` and `i*2+1` for `i = 0..1`, `sound_datap2 += 4`), branch on `xdp->nbits == 8` regardless of frequency, return `-1` if `xdp->nbits == 0`, and set `xdp->nsamples = 18 * 28 * (xdp->nbits == 4 ? 8 : 4)` (halved if stereo).

### BUG-095 — `[HIGH]` `[memory-safety]` Out-of-bounds read on K0[4]/K1[4] via unmasked 4-bit filterid and unclamped IIR feedback

- **Status**: `[ ] Open`
- **Location**: [decode_xa.c:53-65, 85-120](file:///Users/kbld/WiiSXRX/decode_xa.c#L53-L65) (`decode_xa.c`) — `ADPCM_DecodeBlock16`
- **Details**: In ADPCM_DecodeBlock16(), `filterid` is extracted as `(filter_range >> 4) & 0x0f` (values 0..15) at line 92 and used directly to index the 4-element static arrays `K0[4]` and `K1[4]` via `IK0(filterid)` and `IK1(filterid)` at lines 108-111. In PS1 XA-ADPCM, the filter index is only 2 bits (`(filter_range >> 4) & 0x03`). Additionally, lines 108-111 update the IIR delay line (`fy1 = fy0; fy0 = x0..x3`) with unclamped values prior to `XACLAMP` at lines 113-116, and lines 103-106/113-116 perform signed left shifts on negative values (`x0 <<= SH`, `-32768<<SH`), which is C11 UB.
- **Impact**: Any XA sound parameter byte with bits 6..7 set causes an out-of-bounds read past K0[4]/K1[4], feeding garbage coefficients into the ADPCM IIR filter and producing loud corruption or filter overflow. Unclamped feedback can overflow 32-bit s32 on resonant blocks.
- **Suggested Fix**: Mask `filterid = (filter_range >> 4) & 0x03;` (and clamp `range = (range > 12) ? 9 : range;`), clamp `x0..x3` to `[-32768<<SH, 32767<<SH]` before storing into `fy0`, and use multiplication or unsigned shifts to avoid left-shifting negative signed integers.

### BUG-096 — `[MEDIUM]` `[concurrency]` PlayCDDAData destructor destroys semaphores before joining audioThread

- **Status**: `[ ] Open`
- **Location**: [CDDAData.cpp:148-157](file:///Users/kbld/WiiSXRX/cdrmooby28/CDDAData.cpp#L148-L157) (`cdrmooby28/CDDAData.cpp`) — `PlayCDDAData::~PlayCDDAData`
- **Details**: PlayCDDAData::~PlayCDDAData() calls `LWP_SemDestroy(audioReady)` and `LWP_SemDestroy(firstAudio)` at lines 153-154 BEFORE calling `LWP_JoinThread(audioThread, NULL)` at line 155. Additionally, `audioReady` is a file-scope `static sem_t` shared across instances, initialized in the constructor and destroyed in the destructor.
- **Impact**: Destroying synchronization primitives while `audioThread` may still be active/waking from `LWP_SemPost(firstAudio)` is a race/use-after-destroy bug in libogc LWP.
- **Suggested Fix**: Join `audioThread` with `LWP_JoinThread(audioThread, NULL)` before calling `LWP_SemDestroy()` on `firstAudio` and `audioReady`, and make `audioReady` a non-static member variable of `PlayCDDAData`.

### BUG-097 — `[MEDIUM]` `[memory-safety]` CDDA callbacks offset short* by byte count (2x OOB read) and omit little-endian PCM swap

- **Status**: `[ ] Open`
- **Location**: [CDDAData.cpp:31-132](file:///Users/kbld/WiiSXRX/cdrmooby28/CDDAData.cpp#L31-L132) (`cdrmooby28/CDDAData.cpp`) — `CDDACallbackRepeat / CDDACallbackOneTrackStop`
- **Details**: In both CDDACallbackRepeat() (lines 41-56) and CDDACallbackOneTrackStop() (lines 90-110), `buffer` is a `short*` (2-byte stride), yet `buffer += data->frameOffset;` advances it by `data->frameOffset` which is tracked in bytes (`data->frameOffset += 4` per stereo frame and compared against `bytesPerFrame = 2352`). For any `frameOffset >= 1176`, `buffer` starts past the end of the 2352-byte sector. Furthermore, raw CDDA audio samples on disc are 16-bit little-endian signed PCM, but `*buffer++ * volume` reads them directly without byte-swapping on big-endian PowerPC. (Currently latent only because `CDDAThread` at lines 26-28 is stubbed out.)
- **Impact**: Reads up to 2352 bytes out-of-bounds past the sector buffer on the second half of every CDDA sector and outputs byte-swapped white noise on Wii/GC once CDDAThread is hooked up.
- **Suggested Fix**: Advance `buffer` by `data->frameOffset / sizeof(short)` (i.e. `data->frameOffset >> 1`) and byte-swap each 16-bit little-endian PCM sample (`__builtin_bswap16`) before scaling by `volume`.

### BUG-098 — `[MEDIUM]` `[logic-bug]` Unsigned underflow on seeks before 00:02:00 and ignored isoFile_readFile errors cache garbage

- **Status**: `[ ] Open`
- **Location**: [FileInterface.cpp:175-184](file:///Users/kbld/WiiSXRX/cdrmooby28/FileInterface.cpp#L175-L184) (`cdrmooby28/FileInterface.cpp`) — `UncompressedFileInterface::seekUnbuffered`
- **Details**: UncompressedFileInterface::seekUnbuffered() (`cdt - CDTime(0,2,0)` at FileInterface.cpp:178), SUBSubchannelData::seek() (`(cdt.getAbsoluteFrame() - 150) * SubchannelFrameSize` at SubchannelData.cpp:100), and SubchannelFrame::setTime() (`time - CDTime(0,2,0)` at SubchannelData.hpp:73) all subtract 2 seconds (150 frames) using unsigned arithmetic (`CDTime::operator-=` at CDTime.hpp:303) without checking `cdt >= CDTime(0,2,0)`. Any seek into 00:00:00..00:01:74 underflows to ~4 GiB and seeks past EOF. Moreover, both `seekUnbuffered()` and `SUBSubchannelData::seek()` ignore `isoFile_readFile()`'s return value (the `catch(...)` in `SUBSubchannelData::seek` is unreachable since `isoFile_*` are C functions that return error codes rather than throwing), caching stale/uninitialized buffer contents on read failures or partial reads near EOF.
- **Impact**: Seeks below 00:02:00 or I/O errors silently return stale/uninitialized sector or subchannel garbage and mark it valid in the read cache (`bufferPos..bufferEnd`).
- **Suggested Fix**: Guard against `cdt < CDTime(0,2,0)` (clamping to 0 or throwing/returning error), check `isoFile_readFile()` return values, zero-fill any short read tail (or cap `bufferEnd` to actual frames read), and fall back to `sf.setTime(cdt)` when `isoFile_readFile()` returns `< SubchannelFrameSize` in `SUBSubchannelData::seek()`.

### BUG-099 — `[MEDIUM]` `[resource-leak]` Heap leaks on openFile() exception in factories and substr(npos) crash on extensionless path

- **Status**: `[ ] Open`
- **Location**: [FileInterface.cpp:67-120](file:///Users/kbld/WiiSXRX/cdrmooby28/FileInterface.cpp#L67-L120) (`cdrmooby28/FileInterface.cpp`) — `FileInterfaceFactory / SubchannelDataFactory`
- **Details**: In FileInterfaceFactory() (FileInterface.cpp:70-73, 84-104, 117-118), `image = new UncompressedFileInterface(1)` is allocated before calling `image->openFile(...)`; if `openFile()` throws `Exception`, `image` (including its 23,520-byte `fileBuffer` and 2,352-byte `Frame`) is never deleted. Likewise, SubchannelDataFactory() (SubchannelData.cpp:39-40, 48-49, 57-58) leaks `scd` whenever `scd->openFile(...)` throws (guaranteed for `.sbi`). Additionally, FileInterface.cpp:116 calls `filename.substr(filename.find_last_of('.'))` without checking for `npos`, throwing `std::out_of_range` on extensionless filenames.
- **Impact**: ~26 KB heap leak per failed disc open in MEM1/MEM2, plus crash/exception on extensionless filenames.
- **Suggested Fix**: Hold newly allocated `image` and `scd` in `std::unique_ptr` until `openFile()` succeeds (returning `.release()`), and check `auto dot = filename.find_last_of('.'); extension = (dot == std::string::npos) ? "" : filename.substr(dot);`.

### BUG-100 — `[MEDIUM]` `[memory-safety]` cdrFreeze UB pointer subtraction when pTransfer is NULL and unvalidated offset on load

- **Status**: `[ ] Open`
- **Location**: [cdrom.c:1094-1104](file:///Users/kbld/WiiSXRX/cdrom.c#L1094-L1104) (`cdrom.c`) — `cdrFreeze`
- **Details**: In cdrFreeze() (lines 1094-1104), saving a state (`Mode == 1`) while `cdr.pTransfer == NULL` (true from reset until first sector read) evaluates `tmp = cdr.pTransfer - cdr.Transfer`, which is UB and stores a wrapped uintptr_t value. On load (`Mode == 0`), `tmp` is left uninitialized before `gzfreezel(&tmp)` (retaining stack garbage if gzread fails/truncates) and is added directly to `cdr.Transfer` without bounds checking.
- **Impact**: Loading a save state saved before the first CD read (or a truncated/corrupt save state) sets `cdr.pTransfer` to a wild out-of-bounds pointer, causing crashes or memory corruption on the next `cdrRead2()` or `psxDma3()`.
- **Suggested Fix**: Initialize `uintptr_t tmp = 0;`, on save clamp/encode NULL as `0` (or `cdr.pTransfer >= cdr.Transfer && cdr.pTransfer <= cdr.Transfer + sizeof(cdr.Transfer)`), and on load validate `tmp <= sizeof(cdr.Transfer)` before computing `cdr.pTransfer = cdr.Transfer + tmp`.

### BUG-101 — `[MEDIUM]` `[emulation-accuracy]` CdlSeekL and CdlSeekP never seek the underlying drive, leaving GetlocL/GetlocP stale

- **Status**: `[ ] Open`
- **Location**: [cdrom.c:382-416, 917-929](file:///Users/kbld/WiiSXRX/cdrom.c#L382-L416) (`cdrom.c`) — `cdrInterrupt / cdrWrite1`
- **Details**: Neither cdrWrite1() (lines 917-929) nor cdrInterrupt() (lines 382-416) calls ReadTrack() or CDR_readTrack() when executing CdlSeekL or CdlSeekP. As a result, neither `cdr.Transfer` nor `cdrmooby28`'s subchannel buffer is updated to the sector set by CdlSetloc.
- **Impact**: Games issuing the standard `CdlSetloc` -> `CdlSeekL`/`CdlSeekP` -> `CdlGetlocL`/`CdlGetlocP` sequence receive stale header/subchannel data from the previously read sector instead of the seek destination.
- **Suggested Fix**: Call `ReadTrack()` during `CdlSeekL` and `CdlSeekP` (and populate `cdr.Transfer` from `CDR_getBuffer()` for `CdlSeekL`) so subsequent `CdlGetlocL` and `CdlGetlocP` commands reflect the sought sector.

### BUG-102 — `[MEDIUM]` `[emulation-accuracy]` cdrWrite3 ignores non-0x07 IRQ acks (e.g. 0x1F/0x47) and DiskError path omits hardware IRQ

- **Status**: `[ ] Open`
- **Location**: [cdrom.c:607-619, 1018-1031](file:///Users/kbld/WiiSXRX/cdrom.c#L607-L619) (`cdrom.c`) — `cdrWrite3 / cdrReadInterrupt`
- **Details**: In cdrWrite3() (line 1022), checking `rt == 0x07` (exact equality) instead of `(rt & 0x07)` fails to acknowledge CD-ROM interrupts when a game writes `0x1F`, `0x47`, or `0x5F` (standard PS1 writes clearing INT1-INT5 plus INT8/INT10 or bit 6 param-FIFO reset), leaving `cdr.Stat` non-zero and wedging the CD-ROM IRQ queue. Separately, in cdrReadInterrupt() (lines 608-619), when `CDR_getBuffer()` returns NULL, it sets `cdr.Stat = DiskError` and returns without raising the PSX CD-ROM hardware interrupt (`psxHu32ref(0x1070) |= SWAP32(0x4); psxRegs.interrupt |= 0x80000000;`), deadlocking the guest and spinning line 592 forever.
- **Impact**: Games acknowledging CD-ROM IRQs with values other than exact 0x07 (such as 0x1F or 0x47), or encountering a DiskError read failure, hang permanently waiting for CD-ROM interrupts.
- **Suggested Fix**: Check `(rt & 0x07)` (and handle `rt & 0x40` to reset `ParamP`/`ParamC`) in `cdrWrite3()` when `(cdr.Ctrl & 0x3) == 1`, and assert the PSX CD-ROM interrupt before returning in `cdrReadInterrupt()`'s `buf == NULL` path.

### BUG-103 — `[MEDIUM]` `[emulation-accuracy]` CD-ROM status bit 6 (DRQSTS) in cdrRead0 is never cleared after first sector read

- **Status**: `[ ] Open`
- **Location**: [cdrom.c:681-699](file:///Users/kbld/WiiSXRX/cdrom.c#L681-L699) (`cdrom.c`) — `cdrRead0`
- **Details**: In cdrRead0() (lines 687-690), `cdr.Ctrl |= 0x40` (DRQSTS, data FIFO ready) is set whenever `cdr.OCUP` is non-zero, but the `else cdr.Ctrl &= ~0x40;` branch is commented out and no other code in cdrom.c ever clears bit 6 of `cdr.Ctrl`. Once the first sector read completes, bit 6 of 0x1F801800 remains stuck at 1 permanently even after the sector is drained or reading is stopped.
- **Impact**: Any PS1 game that polls `!(REG_CD0 & 0x40)` to detect end of PIO sector data (e.g. `while (REG_CD0 & 0x40) *dst++ = REG_CD2;`) hangs in an infinite loop and reads out-of-bounds past `cdr.Transfer`.
- **Suggested Fix**: Restore `else cdr.Ctrl &= ~0x40;` in `cdrRead0()`, and clear `cdr.OCUP = 0` once all bytes of the current sector have been read via `cdrRead2()` or `psxDma3()`.

### BUG-104 — `[LOW]` `[logic-bug]` CDTime::operator>> fails to set conversions = msf before convertTime()

- **Status**: `[ ] Open`
- **Location**: [CDTime.hpp:478-483](file:///Users/kbld/WiiSXRX/cdrmooby28/CDTime.hpp#L478-L483) (`cdrmooby28/CDTime.hpp`) — `operator>>(std::istream&, CDTime&)`
- **Details**: `operator>>(std::istream& i, CDTime& cdt)` reads into `cdt.MSF` and calls `cdt.convertTime()` without setting `cdt.conversions = CDTime::msf;`. On a default-constructed `CDTime` (`conversions == 0`), `convertTime()` immediately throws `Exception("Cannot perform time conversion")`; on an already-populated `CDTime` (`conversions == allTypes`), `convertTime()` does nothing, leaving `absoluteByte` and `absoluteFrame` stale.
- **Impact**: Stream extraction into a `CDTime` either throws unconditionally or leaves the object in an inconsistent state.
- **Suggested Fix**: Set `cdt.conversions = CDTime::msf;` before calling `cdt.convertTime();` (or call `cdt.setMSF(msf)`).

### BUG-105 — `[LOW]` `[logic-bug]` Frame::operator== returns raw memcmp() result (inverted equality)

- **Status**: `[ ] Open`
- **Location**: [Frame.hpp:53-56](file:///Users/kbld/WiiSXRX/cdrmooby28/Frame.hpp#L53-L56) (`cdrmooby28/Frame.hpp`) — `Frame::operator==`
- **Details**: Frame::operator== returns `memcmp(data, r.data, bytesPerFrame)` directly, which evaluates to 0 (false) when two frames are equal and non-zero (true) when they differ — completely inverting equality semantics.
- **Impact**: Any equality comparison between two `Frame` objects returns the opposite boolean result.
- **Suggested Fix**: Change to `bool operator==(const Frame& r) const { return memcmp(data, r.data, bytesPerFrame) == 0; }`.

### BUG-106 — `[LOW]` `[logic-bug]` THROW(Exception(e.what())) constructs 4 temporaries and discards file/line info

- **Status**: `[ ] Open`
- **Location**: [Open.cpp:87-91](file:///Users/kbld/WiiSXRX/cdrmooby28/Open.cpp#L87-L91) (`cdrmooby28/Open.cpp`) — `openIt`
- **Details**: The `THROW(e)` macro (Exception.hpp:54) expands `e` four times (`e.setLine(__LINE__); e.setFile(__FILE__); moobyMessage(e.text().c_str()); throw(e);`). In Open.cpp:90, `THROW(Exception(e.what()))` passes a temporary constructor expression, creating four separate temporary `Exception` objects so the line number and filename set on the first two temporaries are discarded and the thrown exception has `line == 0` and empty `file`.
- **Impact**: Lost file/line diagnostics and duplicate `moobyMessage()` logging whenever a `std::exception` is caught in `openIt()`.
- **Suggested Fix**: Construct a named local `Exception ex(e.what()); THROW(ex);` (and wrap `THROW(e)` in `do { ... } while (0)` using a local reference or inline helper function).

### BUG-107 — `[LOW]` `[logic-bug]` TimeCache LRU splice is a no-op and duplicate inserts cause cache.erase(cache.end()) crash

- **Status**: `[ ] Open`
- **Location**: [TimeCache.hpp:35-73](file:///Users/kbld/WiiSXRX/cdrmooby28/TimeCache.hpp#L35-L73) (`cdrmooby28/TimeCache.hpp`) — `TimeCache::find / TimeCache::insert / TimeCache::popOne`
- **Details**: In TimeCache::find() (lines 45-46), `order.splice(order.begin(), order, (*itr).second.second, (*itr).second.second)` passes an empty iterator range `[it, it)` instead of the 3-argument single-element splice overload, making LRU promotion a no-op. In TimeCache::insert() (lines 56-64), re-inserting an already-cached `time` pushes a duplicate entry onto `order` without removing the old one; later `popOne()` erases `time` from `cache` on the first duplicate and calls `cache.erase(cache.end())` (UB/crash) when the second duplicate is evicted. (Currently low severity because FileInterface defaults to `oldMode` with `maxSize=1` and SUBSubchannelData has `enableCache=0`.)
- **Impact**: If `newMode` or `SUBSubchannelData` caching is enabled with `maxSize > 1`, LRU ordering does not work and duplicate inserts corrupt the cache and crash on eviction.
- **Suggested Fix**: Use the 3-argument `order.splice(order.begin(), order, (*itr).second.second);` in `find()`, and in `insert()` check if `time` already exists in `cache` (updating value and splicing to front instead of pushing a duplicate).

### BUG-108 — `[LOW]` `[logic-bug]` CdlTest copies 4 instead of 8 bytes for Test22/Test23 and CdlGetTD leaves Result[0] stale on error

- **Status**: `[ ] Open`
- **Location**: [cdrom.c:365-380, 418-434](file:///Users/kbld/WiiSXRX/cdrom.c#L365-L380) (`cdrom.c`) — `cdrInterrupt`
- **Details**: In cdrInterrupt(), CdlTest subcommands 0x22, 0x23, and 0x24 call `SetResultSize(8)` for the 8-byte arrays `Test22` ("for Euro") and `Test23` ("CXD2940Q"), but lines 427 and 431 only copy 4 bytes (`memcpy(cdr.Result, Test22, 4)` and `memcpy(cdr.Result, Test23, 4)`), leaving `cdr.Result[4..7]` with stale bytes from prior commands. In CdlGetTD (lines 370-372), the `CDR_getTD() == -1` error branch executes `cdr.Result[0] |= 0x01` without first initializing `cdr.Result[0] = cdr.StatP` (unlike CdlGetTN at line 354).
- **Impact**: Games querying CD controller region/chip ID via CdlTest 0x22/0x23/0x24 receive truncated 4-byte strings followed by 4 stale garbage bytes; CdlGetTD errors return corrupted status byte in Result[0].
- **Suggested Fix**: Copy all 8 bytes (`memcpy(cdr.Result, Test22, 8)` / `memcpy(cdr.Result, Test23, 8)`), handle unknown `CdlTest` subcommands cleanly, and assign `cdr.Result[0] = cdr.StatP;` before the `CDR_getTD()` check.

---

## 5. SPU Audio Core & Wii/GC Audio Thread (franspu)

**Files reviewed (9)** · **Bugs: 18** (Critical: 4, High: 7, Medium: 7, Low: 0)

### BUG-109 — `[CRITICAL]` `[memory-safety]` Missing SPU RAM bounds/wrap check on ADPCM pCurr causes arbitrary OOB read and crash

- **Status**: `[ ] Open`
- **Location**: [franspu.c:188-247](file:///Users/kbld/WiiSXRX/franspu/franspu.c#L188-L247) (`franspu/franspu.c`) — `SPU_async_1ms`
- **Details**: In `SPU_async_1ms()`, the ADPCM block pointer `start = pChannel->pCurr` advances by 16 bytes per decoded 28-sample block and is stored back into `pChannel->pCurr` without ever checking or wrapping against the 512 KB SPU RAM bounds (`spuMemC` .. `spuMemC + 0x80000`). Even a valid `H_SPUStartAdr` of `0xFFFF` sets `pStart = spuMemC + 0x7FFF8`, leaving only 8 bytes before the end of `spuMem` while the decoder reads 16 bytes. Moreover, `FRAN_SPU_open()` initializes `pStart = spuMemC` pointing at zeroed RAM (`flags == 0`), so any keyed-on channel without a `flags & 1` terminator walks indefinitely past the end of `spuMem`.
- **Impact**: Voices playing near the end of SPU RAM or through unterminated/zeroed SPU RAM read past `spuMem[256*1024]` into adjacent BSS globals and eventually unmapped Wii/GC memory, producing garbage audio and crashing with a DSI exception.
- **Suggested Fix**: Wrap `start` into SPU RAM before reading each 16-byte block (or wrap byte-by-byte at 0x80000): compute offset `(start - spuMemC) & 0x7ffff`, wrap `start` back to `spuMemC` whenever `start >= spuMemC + 0x80000` (and handle a block straddling `0x7fff8..0x80000` safely).

### BUG-110 — `[CRITICAL]` `[memory-safety]` Wrong register offset (+0xc8/+0xca) in LoadState corrupts SPU registers and writes H_SPUdata OOB

- **Status**: `[ ] Open`
- **Location**: [franspu.c:562-566](file:///Users/kbld/WiiSXRX/franspu/franspu.c#L562-L566) (`franspu/franspu.c`) — `FRAN_SPU_freeze`
- **Details**: In `FRAN_SPU_freeze()` load-state mode, the loop meant to repair ADSR1 (`+0x08`) and ADSR2 (`+0x0a`) registers for all 24 channels adds `+0xc8` and `+0xca` (an error of `+0xc0`, i.e., 12 channels too high) and indexes `regArea[(i<<3)+0x64]` and `+0x65`. Consequently: channels 0..11 ADSR registers are never restored; `i=12` writes `H_SPUon1`/`H_SPUon2` triggering spurious key-ons; `i=14` writes `H_SPUdata` (which writes OOB to `spuMem - 2` if `spuAddr == 0xffffffff`, e.g., when loading a savestate immediately after boot) and clobbers `H_SPUctrl` (undoing line 552); `i=16..19` overwrite reverb registers; and `i=20..23` write `0x1f801e08..0x1f801e3a` using un-saved `regArea[0x104..0x11d]` beyond the `0x200`-byte `cSPUPort` area.
- **Impact**: Every LoadState leaves channels 0..11 ADSR un-repaired, triggers bogus voice key-ons, clobbers `spuCtrl` (potentially muting audio or altering IRQ enable), corrupts SPU RAM via a stray `H_SPUdata` write, and causes an OOB BSS write/crash if `spuAddr` is still `0xffffffff`.
- **Suggested Fix**: Fix the register addresses and `regArea` offsets to `+0x08`/`+0x0a` and `(i<<3)+0x04`/`+0x05`:
`FRAN_SPU_writeRegister(0x1f801c00 + (i << 4) + 0x08, regArea[(i << 3) + 0x04]);`
`FRAN_SPU_writeRegister(0x1f801c00 + (i << 4) + 0x0a, regArea[(i << 3) + 0x05]);`

### BUG-111 — `[CRITICAL]` `[memory-safety]` 2x pointer arithmetic bug on SPU wrap-around DMA causes OOB read/write

- **Status**: `[ ] Open`
- **Location**: [spu_dma.c:15-20,37-42](file:///Users/kbld/WiiSXRX/franspu/spu_dma.c#L15-L20) (`franspu/spu_dma.c`) — `FRAN_SPU_readDMAMem / FRAN_SPU_writeDMAMem`
- **Details**: In both FRAN_SPU_readDMAMem() and FRAN_SPU_writeDMAMem(), when a DMA transfer wraps past the 512 KB (0x80000) end of SPU RAM, the second memcpy() advances pusPSXMem by `(0x7ffff - spuAddr + 1)`. Because pusPSXMem has type `unsigned short *` (stride 2 bytes) while `(0x7ffff - spuAddr + 1)` is a byte count, the pointer is actually advanced by `2 * (0x80000 - spuAddr)` bytes instead of `0x80000 - spuAddr` bytes.
- **Impact**: Any SPU DMA transfer that wraps around the end of 512 KB SPU RAM corrupts the transferred audio data and performs an out-of-bounds read (writeDMAMem) or out-of-bounds write (readDMAMem) past the end of the caller's PSX RAM buffer, potentially overflowing psxM and corrupting Wii/GC memory.
- **Suggested Fix**: Convert the byte offset to `unsigned short` elements by shifting right by 1 (`pusPSXMem + ((0x80000 - spuAddr) >> 1)`), or cast `pusPSXMem` to `unsigned char *` before adding the byte count.

### BUG-112 — `[CRITICAL]` `[memory-safety]` Unvalidated spuAddr (0xffffffff init) and oversized DMA wrap overflow spuMem

- **Status**: `[ ] Open`
- **Location**: [spu_dma.c:4-46](file:///Users/kbld/WiiSXRX/franspu/spu_dma.c#L4-L46) (`franspu/spu_dma.c`) — `FRAN_SPU_readDMAMem / FRAN_SPU_writeDMAMem / FRAN_SPU_readDMA / FRAN_SPU_writeDMA`
- **Details**: `spuAddr` is initialized to `0xffffffff` in `franspu/franspu.c` (lines 67, 361), and neither `spu_dma.c` (`FRAN_SPU_readDMA`, `FRAN_SPU_writeDMA`, `FRAN_SPU_readDMAMem`, `FRAN_SPU_writeDMAMem`) nor `spu_registers.c` (`H_SPUdata` lines 185-189, 287-293) masks or validates `spuAddr` against `0x7ffff` before indexing `spuMem[spuAddr >> 1]` or computing `0x7ffff - spuAddr + 1`. Additionally, if `(iSize << 1) > 0x80000` (or `iSize <= 0`), the wrapped second `memcpy()` overflows the 512 KB `spuMem` buffer and leaves `spuAddr >= 0x80000`, causing `0x7ffff - spuAddr + 1` to underflow to ~4 GB on the subsequent DMA transfer.
- **Impact**: Any `H_SPUdata` access or DMA transfer before `H_SPUaddr` is written (which happens reliably on LoadState right after boot due to the `franspu.c:564` register-offset bug) accesses `spuMem[0x7fffffff]` (`spuMem - 2` bytes on 32-bit PPC), corrupting adjacent BSS memory or crashing with a DSI exception. Oversized DMA transfers overflow `spuMem` and trigger a ~4 GB `memcpy` crash on the next transfer.
- **Suggested Fix**: Initialize `spuAddr = 0` in `franspu.c` (lines 67, 361), mask `spuAddr &= 0x7fffe` before every `spuMem` access, reject `iSize <= 0`, and implement `readDMAMem`/`writeDMAMem` as a bounded wrap-around loop clamping each chunk to `0x80000 - spuAddr` and wrapping `spuAddr` modulo `0x80000`.

### BUG-113 — `[HIGH]` `[concurrency]` Unsynchronized ISR/main-thread access to AESND ring buffer without volatile or overflow guard

- **Status**: `[ ] Open`
- **Location**: [cube_audio.c:28-30,68-103](file:///Users/kbld/WiiSXRX/franspu/cube_audio.c#L28-L30) (`franspu/cube_audio.c`) — `SoundFeedStreamData / SoundGetBytesBuffered / aesnd_callback`
- **Details**: `buffers[]`, `fill_buffer`, and `play_buffer` are shared between the main emulation thread (`SoundFeedStreamData`, `SoundGetBytesBuffered`, `SetupSound`) and `aesnd_callback()`, which executes asynchronously in libogc's DSP interrupt handler (ISR context). None of these variables are `volatile` or synchronized with `_CPU_ISR_Disable`/`_CPU_ISR_Restore`, and `SoundFeedStreamData()` has no ring-full check (`(fill_buffer + 1) % NUM_BUFFERS == play_buffer`). Under GCC 15.1.0 `-Ofast -flto`, writes to `fill_buffer` can be reordered ahead of `buffers[fill_buffer].buffer`/`.len` (or preempted mid-update by DSP IRQ), passing NULL/stale buffer pointers to `AESND_SetVoiceBuffer()`, and `SoundGetBytesBuffered()` can observe `play_buffer` advancing mid-loop. If the 4-entry ring fills, `fill_buffer` collides with `play_buffer`, dropping queued buffers while `FRAN_SPU_async` overwrites the `spuBuffer` slot still being streamed via `memcpy` in `aesndlib`.
- **Impact**: Race conditions between the emulation thread and DSP IRQ can cause audio corruption, skipped/dropped audio buffers, miscounted buffered bytes, or invalid memory reads (`memcpy` from NULL/stale pointer) inside libogc's AESND ISR.
- **Suggested Fix**: Mark `fill_buffer`, `play_buffer`, and `buffers[]` as `volatile`, wrap ring-buffer mutations and reads in `SoundFeedStreamData()`, `SoundGetBytesBuffered()`, and `SetupSound()` with `_CPU_ISR_Disable(level)` / `_CPU_ISR_Restore(level)`, and drop/wait in `SoundFeedStreamData()` if `(fill_buffer + 1) % NUM_BUFFERS == play_buffer` (and ensure `NUM_SPU_BUFFERS` has an extra slot for the buffer currently being streamed by AESND).

### BUG-114 — `[HIGH]` `[resource-leak]` AESND voice leaked on every SPU close/reopen, crashing after 32 game loads

- **Status**: `[ ] Open`
- **Location**: [cube_audio.c:45-62](file:///Users/kbld/WiiSXRX/franspu/cube_audio.c#L45-L62) (`franspu/cube_audio.c`) — `SetupSound / RemoveSound`
- **Details**: `SetupSound()` allocates a new AESND voice via `AESND_AllocateVoice(aesnd_callback)` on every `FRAN_SPU_open()` (called on each game load, ISO swap, or CPU/BIOS setting change via `SysClose()`/`SysInit()`), without checking for a `NULL` return. `RemoveSound()` only calls `AESND_SetVoiceStop(voice, true)` and never frees the voice with `AESND_FreeVoice(voice)` nor sets `voice = NULL`. Additionally, `SetupSound()` resets `fill_buffer = play_buffer = 0` only after `AESND_AllocateVoice`/`AESND_SetVoiceStream` and never clears `buffers[]`.
- **Impact**: Every `SysClose()`/`SysInit()` cycle permanently leaks one voice from libogc's fixed 32-voice AESND pool. After 32 game loads/restarts/core toggles, `AESND_AllocateVoice()` returns `NULL` and `AESND_SetVoiceFormat(NULL, ...)` crashes the Wii/GC. Stale `buffers[]` metadata also persists across game loads.
- **Suggested Fix**: In `RemoveSound()`, check `if (voice) { AESND_SetVoiceStop(voice, true); AESND_FreeVoice(voice); voice = NULL; }`. In `SetupSound()`, zero `buffers` and `fill_buffer = play_buffer = 0` before allocating the voice, and guard all `AESND_SetVoice*` calls with `if (!voice) return;`.

### BUG-115 — `[HIGH]` `[logic-bug]` Off-by-one ring-buffer accounting counts stale fill_buffer slot and starves audio buffering

- **Status**: `[ ] Open`
- **Location**: [cube_audio.c:68-79](file:///Users/kbld/WiiSXRX/franspu/cube_audio.c#L68-L79) (`franspu/cube_audio.c`) — `SoundGetBytesBuffered`
- **Details**: In `SoundGetBytesBuffered()`, `fill_buffer` always points to the *next empty slot* to be written by `SoundFeedStreamData()`, and `buffers[i].len` is never cleared when `aesnd_callback()` consumes a slot. Yet the `while(1)` loop starts at `i = fill_buffer` and unconditionally adds `buffers[i].len` before checking `if (i == play_buffer) break;`. Once the 4-entry ring wraps around (so all 4 entries hold 5760 bytes in NTSC or 7200 bytes in PAL), an empty queue (`fill_buffer == play_buffer`) reports 5760/7200 bytes buffered instead of 0, and a queue with only 1 buffer reports 11520/14400 bytes—exceeding the `8*1024` (8192) threshold in `FRAN_SPU_async()` line 320.
- **Impact**: After the first 4 audio chunks, `FRAN_SPU_async()` refuses to queue a second buffer whenever even 1 buffer is pending, defeating multi-buffering and causing frequent audio underruns, clicks, and stuttering.
- **Suggested Fix**: Iterate strictly over queued slots `[play_buffer, fill_buffer)` with interrupts disabled:
```c
u32 level;
unsigned long bytes_buffered = 0;
_CPU_ISR_Disable(level);
for (u32 i = play_buffer; i != fill_buffer; i = (i + 1) % NUM_BUFFERS)
    bytes_buffered += buffers[i].len;
_CPU_ISR_Restore(level);
return bytes_buffered;
```

### BUG-116 — `[HIGH]` `[memory-safety]` Out-of-bounds read on ADPCM filter table f[5][2] and unclamped IIR feedback overflow

- **Status**: `[ ] Open`
- **Location**: [franspu.c:166,199-218](file:///Users/kbld/WiiSXRX/franspu/franspu.c#L166) (`franspu/franspu.c`) — `SPU_async_1ms`
- **Details**: In `SPU_async_1ms()`, the ADPCM filter index `predict_nr = (*start) >> 4` ranges from `0` to `15`, but the coefficient table `const int f[5][2]` only has 5 entries. Any ADPCM header byte with high nibble `5..15` indexes `f[5..15]` out of bounds, reading arbitrary stack/rodata words as filter coefficients. In addition, decoded samples `fa` are written directly into `s_1`/`s_2` without clamping to signed 16-bit `[-32768, 32767]` (real PS1 SPU clamps each sample before feeding it back into `s_1`/`s_2`), allowing the IIR filter to diverge and overflow signed 32-bit `int`.
- **Impact**: Malformed ADPCM blocks or voices playing non-ADPCM/reverb SPU RAM read out-of-bounds memory for filter coefficients and cause IIR feedback divergence, signed integer overflow (UB), and loud audio spikes/static.
- **Suggested Fix**: Clamp `if (predict_nr > 4) predict_nr = 0;` (and map `shift_factor > 12` to `9` per PS1 hardware), and clamp `fa` to `[-32768, 32767]` before updating `s_2 = s_1; s_1 = fa;` and storing `pChannel->SB[i++] = fa;`.

### BUG-117 — `[HIGH]` `[logic-bug]` Savestate pointer relocation corrupts -1 stop sentinel and NULL pointers; spuAddr and XA buffer not restored/reset

- **Status**: `[ ] Open`
- **Location**: [franspu.c:432-439,453-455,507-518,527-543](file:///Users/kbld/WiiSXRX/franspu/franspu.c#L432-L439) (`franspu/franspu.c`) — `FRAN_SPU_freeze / LoadStateV5 / LoadStateUnknown`
- **Details**: During savestate serialization in `FRAN_SPU_freeze()` (lines 507-518), `if (pFO->s_chan[i].pCurr)` is true when `pCurr` holds the special stop sentinel `(unsigned char*)-1` (`0xffffffff`), so it subtracts `(unsigned long)spuMemC` and saves a session/build-address-dependent value. On LoadState in `LoadStateV5()` (lines 432-439), adding a different `spuMemC` yields a wild pointer instead of `(unsigned char*)-1`, which `SPU_async_1ms()` dereferences instead of stopping the channel. Conversely, any `NULL` `pStart`/`pCurr`/`pLoop` (saved as `0`) has `spuMemC` unconditionally added on load, turning `NULL` into `spuMemC`. Furthermore, `FRAN_SPU_freeze()` never saves/restores `spuAddr`, never flushes stale `XAPlay`/`XAFeed`/`XARepeat` on load, and `LoadStateUnknown()` (lines 453-455) assigns `pLoop = spuMemC` twice while leaving `pCurr` untouched.
- **Impact**: Loading savestates across builds or memory layouts can crash with a DSI exception on channels in the `(unsigned char*)-1` stop state; `NULL` loop pointers become valid SPU RAM pointers; `spuAddr` is corrupted or left at `0xffffffff` after LoadState; and pre-load XA audio bleeds into loaded states.
- **Suggested Fix**: Preserve `(unsigned char*)-1` and `NULL` explicitly during save/load pointer relocation (and mask valid offsets with `& 0x7ffff`), fix `LoadStateUnknown()` line 455 to set `s_chan[i].pCurr = spuMemC;`, save/restore `spuAddr` (or restore from `H_SPUaddr`), and reset `XAPlay = XAFeed = XAStart; XARepeat = 0;` at the start of LoadState before calling `FRAN_SPU_playADPCMchannel()`.

### BUG-118 — `[HIGH]` `[endianness]` Big-endian stereo XA Left/Right channel swap in FeedXA/MixXA

- **Status**: `[ ] Open`
- **Location**: [spu_xa.c:28-34,71-82](file:///Users/kbld/WiiSXRX/franspu/spu_xa.c#L28-L34) (`franspu/spu_xa.c`) — `MixXA / FeedXA`
- **Details**: `decode_xa.c` writes decoded stereo XA PCM into `short xap->pcm[]` as interleaved host-endian pairs (`pcm[2*n] = left`, `pcm[2*n+1] = right`). `FeedXA()` reads each stereo pair as a 32-bit word via `unsigned long *pS = (unsigned long *)xap->pcm; l = *pS++;`. On big-endian PowerPC (Wii/GC), this places the Left sample in the high 16 bits (`l >> 16`) and the Right sample in the low 16 bits (`l & 0xffff`). However, `MixXA()` uses little-endian extraction—mixing `XALastVal & 0xffff` into `SSumL` (with `iLeftXAVol`) and `(XALastVal >> 16) & 0xffff` into `SSumR` (with `iRightXAVol`).
- **Impact**: All stereo XA audio (FMVs, voices, music) has its Left and Right channels swapped on Wii/GC, and PS1 CD left/right volume controls (`H_CDLeft`/`H_CDRight`) attenuate the opposite channels.
- **Suggested Fix**: Either pack stereo samples explicitly in `FeedXA()` as `((unsigned long)(unsigned short)pS[0] | ((unsigned long)(unsigned short)pS[1] << 16))` (matching `MixXA()`'s low=left/high=right layout), or on big-endian swap the shifts in `MixXA()` so high 16 bits feed `SSumL` and low 16 bits feed `SSumR`.

### BUG-119 — `[HIGH]` `[emulation-accuracy]` Sign-extension bug in mono FeedXA destroys negative samples in right channel

- **Status**: `[ ] Open`
- **Location**: [spu_xa.c:98-111](file:///Users/kbld/WiiSXRX/franspu/spu_xa.c#L98-L111) (`franspu/spu_xa.c`) — `FeedXA`
- **Details**: In the mono branch of `FeedXA()`, `short s = 0;` is assigned to `unsigned long l = s;` and then packed as `*XAFeed++ = (l | (l << 16));`. Because `s` is a signed 16-bit integer, every negative sample (`s < 0`) is sign-extended to `0xFFFFxxxx`. Computing `l | (l << 16)` yields `0xFFFFxxxx`, permanently replacing the upper 16-bit sample with `0xFFFF` (`-1`) instead of `s`.
- **Impact**: All mono XA audio streams have every negative sample in the upper 16-bit channel (`SSumR`, right channel) clipped to `-1` while positive samples remain normal, causing severe half-wave distortion, loud buzzing, and DC offset in both stereo and mono-downmix output.
- **Suggested Fix**: Zero-extend the 16-bit sample before packing: `unsigned long l = (unsigned short)s; *XAFeed++ = (l | (l << 16));`.

### BUG-120 — `[MEDIUM]` `[emulation-accuracy]` ADPCM loop check `flags != 3` kills valid single-block loops (`flags == 7`)

- **Status**: `[ ] Open`
- **Location**: [franspu.c:236-245](file:///Users/kbld/WiiSXRX/franspu/franspu.c#L236-L245) (`franspu/franspu.c`) — `SPU_async_1ms`
- **Details**: In `SPU_async_1ms()`, when an ADPCM block has bit 0 set (`flags & 1`, loop end), line 241 checks `if (flags != 3 || pChannel->pLoop == NULL)` before deciding whether to stop or loop. On PS1 SPU, bit 0 is Loop End, bit 1 is Loop Repeat, and bit 2 is Loop Start; a single-block loop sets all three bits (`flags == 7` = `0x01 | 0x02 | 0x04`). Although line 236 correctly sets `pChannel->pLoop = start - 16`, line 241 sees `7 != 3` and terminates the voice (`start = (unsigned char*)-1`) instead of looping.
- **Impact**: Any PS1 game using single-block (16-byte) ADPCM synth/waveform loops (`flags == 7`) suffers prematurely cut-off/silent notes.
- **Suggested Fix**: Check only bits 0 and 1 (or bit 1): `if ((flags & 3) != 3 || pChannel->pLoop == NULL)`.

### BUG-121 — `[MEDIUM]` `[emulation-accuracy]` FRAN_SPU_async misinterprets PSX cycle count argument as NTSC/PAL boolean flag

- **Status**: `[ ] Open`
- **Location**: [franspu.c:317-335](file:///Users/kbld/WiiSXRX/franspu/franspu.c#L317-L335) (`franspu/franspu.c`) — `FRAN_SPU_async`
- **Details**: `FRAN_SPU_async(unsigned long cycle)` interprets its `cycle` parameter as an NTSC/PAL boolean (`int t = (cycle ? 32 : 40); /* cycle 1=NTSC 16 ms, 0=PAL 20 ms */`), whereas its sole caller `psxcounters.c:157` passes elapsed PSX CPU cycles `(psxRegs.cycle - psxCounters[4].sCycle) * BIAS` (~98304, always non-zero for both NTSC and PAL).
- **Impact**: The PAL 40 ms branch is unreachable dead code; PAL games always generate 32 ms chunks instead of 40 ms, and SPU processing is driven in coarse 32 ms bursts decoupled from actual emulated PSX cycle counts.
- **Suggested Fix**: Either check `Config.PsxType` (0 = NTSC -> 32 ms, 1 = PAL -> 40 ms) instead of `cycle` if keeping fixed-frame batching, or accumulate `cycle` and run `SPU_async_1ms()` proportionally to elapsed PSX cycles (`PSXCLK / 1000` cycles per ms).

### BUG-122 — `[MEDIUM]` `[emulation-accuracy]` ADSR SustainLevel missing +1 offset causes SL=0 silence and SL=15 volume dip

- **Status**: `[ ] Open`
- **Location**: [spu_registers.c:159](file:///Users/kbld/WiiSXRX/franspu/spu_registers.c#L159) (`franspu/spu_registers.c`) — `FRAN_SPU_writeRegister`
- **Details**: `FRAN_SPU_writeRegister()` (case 8, line 159) computes `s_chan[ch].ADSRX.SustainLevel = (lval & 0x000f) << 27;` and `FRAN_SPU_open()` (`franspu.c:379`) initializes it to `0xf << 27`. On PS1 SPU hardware, sustain level `SL` (`0..15`) encodes `(SL + 1) / 16` of maximum envelope volume (ranging from `1/16` to `16/16 = 100%`, never `0`). Omitting `+ 1` makes `SL = 0` decay all the way to silence (`0`) and `SL = 15` decay to `15/16` (`0x78000000`) instead of sustaining at full volume (`0x7FFFFFFF`).
- **Impact**: PS1 instruments using `SL = 0` fade out completely during decay instead of sustaining at 1/16 volume, and notes using maximum sustain `SL = 15` erroneously dip in volume during decay before sustaining.
- **Suggested Fix**: Compute `unsigned long sl = (lval & 0x000f) + 1; s_chan[ch].ADSRX.SustainLevel = (sl == 16) ? 0x7FFFFFFF : (sl << 27);` (and initialize `s_chan[i].ADSRX.SustainLevel = 0x7FFFFFFF;` in `FRAN_SPU_open()`).

### BUG-123 — `[MEDIUM]` `[emulation-accuracy]` H_SPUstat never mirrors spuCtrl bits 0..5 or IRQ9 flag

- **Status**: `[ ] Open`
- **Location**: [spu_registers.c:190-191,284-285](file:///Users/kbld/WiiSXRX/franspu/spu_registers.c#L190-L191) (`franspu/spu_registers.c`) — `FRAN_SPU_writeRegister / FRAN_SPU_readRegister`
- **Details**: In `FRAN_SPU_writeRegister()`, writing `H_SPUctrl` (`0x0daa`) updates `spuCtrl` but never copies bits `0..5` (CD enable, external audio enable, reverb enable, DMA transfer mode) into `spuStat`, while `H_SPUstat` (`0x0dae`) masks writes with `& 0xf800`. Likewise, `SPU_async_1ms()` never sets bit 6 (IRQ9 flag) of `spuStat` when `irqCallback()` fires. As a result, `FRAN_SPU_readRegister(H_SPUstat)` always returns `0` for bits `0..6`.
- **Impact**: PS1 games and Sony `libspu` routines that poll `SPUSTAT & 0x3F` (especially bits `4..5` for DMA transfer mode readiness) after writing `SPUCNT` can hang, time out, or skip SPU transfers.
- **Suggested Fix**: Mirror `spuCtrl & 0x3f` into `spuStat` on `H_SPUctrl` writes (`spuStat = (spuStat & ~0x3f) | (val & 0x3f);`, clearing bit 6 when `(val & 0x40) == 0`), make `H_SPUstat` read-only on hardware writes, and set bit 6 (`spuStat |= 0x40`) when an SPU IRQ triggers.

### BUG-124 — `[MEDIUM]` `[emulation-accuracy]` H_CDLeft/H_CDRight unsigned mask `& 0x7fff` mangles signed 16-bit CD/XA volumes

- **Status**: `[ ] Open`
- **Location**: [spu_registers.c:211-212](file:///Users/kbld/WiiSXRX/franspu/spu_registers.c#L211-L212) (`franspu/spu_registers.c`) — `FRAN_SPU_writeRegister`
- **Details**: In `FRAN_SPU_writeRegister()`, writes to `H_CDLeft` (`0x0db0`) and `H_CDRight` (`0x0db2`) mask the 16-bit register with `val & 0x7fff`. On real PS1 hardware, CD audio left/right volumes are signed 16-bit values (`-32768..+32767`, where negative values invert phase). Masking off bit 15 turns full inverted volume `0x8000` (`-32768`) into `0` (completely silent) and turns `-1` (`0xFFFF`, nearly silent) into `+32767` (maximum volume).
- **Impact**: Games that use negative/phase-inverted CD/XA volumes experience muted XA audio or full-blast volume bursts when writing values like `0x8000` or `0xFFFF`.
- **Suggested Fix**: Sign-extend the 16-bit register value: `iLeftXAVol = (short)val;` and `iRightXAVol = (short)val;`.

### BUG-125 — `[MEDIUM]` `[emulation-accuracy]` FMod channel 15/16 boundary corruption, stale iFMod leakage, and stuck modulated pitch

- **Status**: `[ ] Open`
- **Location**: [spu_registers.c:36-52](file:///Users/kbld/WiiSXRX/franspu/spu_registers.c#L36-L52) (`franspu/spu_registers.c`) — `FModOn / FModChangeFrequency / SPU_async_1ms`
- **Details**: Three interacting frequency modulation (FMod) bugs exist across `FModOn()`, `SPU_async_1ms()`, and `FModChangeFrequency()`: (1) `FModOn(16, 24, val)` sets `s_chan[15].bFMod = 2` when channel 16 enables FMod, but disabling channel 16 (`H_FMod2 = 0`) only loops `ch = 16..23`, leaving channel 15 permanently stuck at `bFMod = 2` (muted from `SSumL`/`SSumR`); conversely, writing `H_FMod1` overwrites `s_chan[15].bFMod = 0` and breaks channel 16's active FMod. (2) `iFMod[]` is never cleared between channels or frames in `SPU_async_1ms()`, so if channel `ch-1` writes `iFMod[ns]` while channel `ch` is inactive (`!bOn`), stale modulation values leak into higher FMod channels and future frames. (3) `FModChangeFrequency()` overwrites `pChannel->iActFreq` and `pChannel->iUsedFreq` with the modulated frequency `NP`, so when `iFMod[ns] == 0` or FMod is later disabled, `pChannel->sinc` remains stuck at the last modulated pitch instead of reverting to `iRawPitch << 4`.
- **Impact**: Games using SPU pitch modulation (FMod) can suffer permanently muted channel 15 audio, cross-channel pitch corruption, and stuck wrong pitches after modulation ends.
- **Suggested Fix**: In `FModOn()`, update `s_chan[ch-1].bFMod` cleanly when clearing `s_chan[ch].bFMod` (and preserve `s_chan[15].bFMod = 2` if `s_chan[16].bFMod == 1`). In `franspu/franspu.c`, clear `iFMod` whenever a channel finishes or at the start of `SPU_async_1ms()`, and in `FModChangeFrequency()` compute `pChannel->sinc` directly from `NP` without clobbering `pChannel->iActFreq` / `pChannel->iUsedFreq` (and always run modulation when `bFMod == 1`, even if `iFMod[ns] == 0`, so pitch returns to baseline).

### BUG-126 — `[MEDIUM]` `[logic-bug]` XA ring-buffer overflow at XAPlay == XAStart drops entire 44100-sample buffer

- **Status**: `[ ] Open`
- **Location**: [spu_xa.c:60-64,84-91,112-119](file:///Users/kbld/WiiSXRX/franspu/spu_xa.c#L60-L64) (`franspu/spu_xa.c`) — `FeedXA`
- **Details**: In both the stereo (lines 84-91) and mono (lines 112-119) loops of `FeedXA()`, when `XAFeed` wraps around to `XAStart` and catches up to `XAPlay` while `XAPlay == XAStart`, the guard `if (XAPlay != XAStart) XAFeed = XAPlay - 1;` is skipped, leaving `XAFeed == XAPlay`. Because `XAPlay == XAFeed` denotes an empty buffer in `MixXA()` and `SPU_async_1ms()`, the entire buffered ~1 second (44100 samples) of XA audio is immediately discarded. (Additionally, the pre-loop space checks at lines 60-64 are always false dead code.)
- **Impact**: Whenever the XA ring buffer fills while `XAPlay` happens to be at `XAStart`, ~1 second of queued XA music/dialogue is abruptly dropped, causing an audible skip/dropout.
- **Suggested Fix**: Handle the `XAPlay == XAStart` wrap case explicitly:
```c
if (XAFeed == XAPlay) {
    XAFeed = (XAPlay != XAStart) ? (XAPlay - 1) : (XAEnd - 1);
    break;
}
```
and remove or fix the dead space check at lines 60-64.

---

## 6. Software GPU Core, Primitives & GX Blitter (PeopsSoftGPU)

**Files reviewed (19)** · **Bugs: 25** (Critical: 1, High: 7, Medium: 10, Low: 7)

### BUG-127 — `[CRITICAL]` `[memory-safety]` Unmasked signed coordinates in primBlkFill allow arbitrary OOB write before VRAM

- **Status**: `[ ] Open`
- **Location**: [prim.c:618-639](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/prim.c#L618-L639) (`PeopsSoftGPU/prim.c`) — `primBlkFill`
- **Details**: primBlkFill reads sX = GETLEs16(&sgpuData[2]) and sY = GETLEs16(&sgpuData[3]) as signed 16-bit values without applying PS1 hardware VRAM masking (sX & 0x3f0, sY & 0x1ff), unlike primLoadImage/primStoreImage/primMoveImage. Its callee FillSoftwareArea (PeopsSoftGPU/soft.c:1225-1269) only checks upper bounds (y0 >= iGPUHeight, x0 > 1023) and never checks y0 < 0 or x0 < 0. If bit 15 of the X or Y parameter is set, sY can be as low as -32768, computing DSTPtr = psxVuw + (1024 * y0) + x0 up to 64 MB before psxVuw—far outside the 512 KB guard buffer in psxVSecure.
- **Impact**: Arbitrary out-of-bounds memory overwrite in Wii/GameCube RAM (up to 64 MB before VRAM) causing immediate crash or silent corruption, and dropped fills when sY >= 512 instead of wrapping mod 512.
- **Suggested Fix**: Mask sX and sY to PS1 VRAM bounds in primBlkFill: `short sX = GETLEs16(&sgpuData[2]) & 0x3f0; short sY = GETLEs16(&sgpuData[3]) & 0x1ff;` (and mask `sH = GETLEs16(&sgpuData[5]) & 0x1ff;`), and add `if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0;` defensive clamping in FillSoftwareArea.

### BUG-128 — `[HIGH]` `[memory-safety]` Negative width/height bypasses GX_Flip zero check and passes ~4 GB length to DCFlushRange

- **Status**: `[ ] Open`
- **Location**: [drawGX.c:353-363,413](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/drawGX.c#L353-L363) (`PeopsSoftGPU/drawGX.c`) — `GX_Flip`
- **Details**: GP1 0x06 (gpu.c:964-967) and GP1 0x07 (gpu.c:977-993) compute `Range.x1 -= Range.x0` and `Height = Range.y1 - Range.y0 + DisplayModeNew.y` without clamping negative results, so `PreviousPSXDisplay.Range.x1` (`iDX`) or `PreviousPSXDisplay.DisplayMode.y` (`iDY`, since `min(512, neg)` stays negative) can become negative during mode transitions. GX_Flip at line 353 only checks `if ((width == 0) || (height == 0)) return;`, allowing negative values through to `GX_InitTexObj(..., (u16)width, (u16)height, ...)` and `DCFlushRange(GXtexture, width * height * 2)` where a negative product converts to an unsigned 32-bit length of up to ~4 GB.
- **Impact**: Multi-gigabyte DCFlushRange loop causing Wii/GameCube hang or crash whenever a game sets an inverted display range (x1 < x0 or y1 < y0).
- **Suggested Fix**: Reject non-positive or out-of-range dimensions at the start of GX_Flip: `if (width <= 0 || height <= 0 || width > RESX_MAX || height > RESY_MAX) return;`, and clamp `PreviousPSXDisplay.Range.x1` and `PreviousPSXDisplay.DisplayMode.y` to `>= 0` in gpu.c.

### BUG-129 — `[HIGH]` `[cache-coherency]` GX_Flip tile-stride mismatch and DCFlushRange under-flush for non-multiple-of-4 resolutions

- **Status**: `[ ] Open`
- **Location**: [drawGX.c:356-414](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/drawGX.c#L356-L414) (`PeopsSoftGPU/drawGX.c`) — `GX_Flip`
- **Details**: GX_TF_RGB565 textures on Wii/GC GX hardware are tiled in 4x4 pixel blocks (32 bytes/tile) with a hardware tile stride of `ceil(width / 4)` tiles per 4-line strip and total size `((width + 3) & ~3) * ((height + 3) & ~3) * 2` bytes. However, ChangeDispOffsetsX (gpu.c:625, 631-632) aligns `PreviousPSXDisplay.Range.x1` (width) only to a multiple of 2 (e.g. 318, 638) and GP1 0x07 allows arbitrary heights (e.g. 239, 241, 254). In GX_Flip: (1) `for (w = 0; w < (width >> 2); w++)` writes floor(width/4) tiles per row instead of ceil(width/4), leaving every 4-line strip 1 tile (32 bytes) short when `width % 4 != 0` and shearing the entire texture; (2) `DCFlushRange(GXtexture, width * height * 2)` at line 413 flushes fewer bytes than the `ceil(width/4) * ceil(height/4) * 32` bytes written by the swizzle loop and read by GX whenever `width % 4 != 0` or `height % 4 != 0`, leaving the bottom tile row unflushed in PPC L1 data cache; (3) line 361 passes `GX_TRUE` for the `mipmap` parameter of `GX_InitTexObj` even though no mipmap chain exists.
- **Impact**: Severe diagonal screen shearing/garbling whenever display width is not a multiple of 4, and cache-incoherent/corrupted bottom scanlines whenever width or height is not a multiple of 4.
- **Suggested Fix**: Compute `int tilesX = (width + 3) >> 2; int tilesY = (height + 3) >> 2;`, iterate `w < tilesX` (adjusting `rowpitch = (pitch >> 3) * 4 - tilesX;`, ensuring Xpixels padding beyond `width` is zeroed or masked), flush `DCFlushRange(GXtexture, tilesX * tilesY * 32);`, and pass `GX_FALSE` for `mipmap` in `GX_InitTexObj`.

### BUG-130 — `[HIGH]` `[memory-safety]` Missing VRAM wrap checks after row advance in PEOPS_GPUwriteDataMem cause OOB writes and dropped pixels

- **Status**: `[ ] Open`
- **Location**: [gpu.c:1321-1344](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/gpu.c#L1321-L1344) (`PeopsSoftGPU/gpu.c`) — `PEOPS_GPUwriteDataMem`
- **Details**: When advancing VRAMWrite.ImagePtr to the next scanline via `VRAMWrite.ImagePtr += 1024 - VRAMWrite.Width;` at lines 1332 (odd-width row boundary inside a 32-bit word) and 1342 (end-of-row wrap), PEOPS_GPUwriteDataMem omits the `if (VRAMWrite.ImagePtr >= psxVuw_eom) VRAMWrite.ImagePtr -= iGPUHeight * 1024;` wrap check that PEOPS_GPUreadDataMem performs at lines 1163 and 1181. On any CPU->VRAM upload that wraps past row 511 (y + Height > 512), the immediately following PUTLE16 at line 1335 or line 1317 writes past psxVuw_eom into the psxVSecure guard region instead of row 0 of VRAM. Additionally, if VRAMWrite.Width > 1024 (possible due to unmasked primLoadImage), `1024 - VRAMWrite.Width` is negative and moves ImagePtr before psxVuw with no lower-bound wrap check.
- **Impact**: Out-of-bounds writes past psxVuw_eom (or before psxVuw when Width > 1024) and dropped/corrupted pixels on Y-wrapped VRAM uploads.
- **Suggested Fix**: Immediately after both `VRAMWrite.ImagePtr += 1024 - VRAMWrite.Width;` statements (lines 1332 and 1342), wrap `VRAMWrite.ImagePtr` back into `[psxVuw, psxVuw_eom)` (or better, track `(x, y)` coordinates modulo `(1024, iGPUHeight)` directly).

### BUG-131 — `[HIGH]` `[emulation-accuracy]` PEOPS_GPUfreeze LoadState replays zeroed ulStatusControl entries as GPU Reset, wiping drawing state and disabling display

- **Status**: `[ ] Open`
- **Location**: [gpu.c:1596-1611](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/gpu.c#L1596-L1611) (`PeopsSoftGPU/gpu.c`) — `PEOPS_GPUfreeze`
- **Details**: On LoadState (`ulGetFreezeData == 0`), PEOPS_GPUfreeze restores `lGPUstatusRet` (line 1596) and `ulStatusControl` (line 1597), then unconditionally replays `PEOPS_GPUwriteStatus(ulStatusControl[0..8])` (lines 1602-1610). First, `ulStatusControl[0]` is always `0x00000000` (GP1 0x00 = Reset GPU), so line 1602 immediately wipes `lGPUstatusRet` to `0x14802000` and zeroes all GP0 drawing state (`drawX/Y/W/H`, `DrawOffset`, `GlobalTextAddrX/Y/TP/ABR`, `sSetMask`/`bCheckMask`, `bUsingTWin`, `lGPUInfoVals`), clipping all primitives to a 1x1 box at (0,0) until the game re-sends GP0 E1-E6. Second, any `ulStatusControl[k]` never issued before saving is also `0x00000000` (opcode `0x00` = Reset GPU); if e.g. `ulStatusControl[4]` is 0, line 1610 executes a full GPU Reset last—setting `PSXDisplay.Disabled = 1` (black screen) and wiping out all display registers restored by lines 1605-1609. Third, `gpuDataC`, `gpuDataP`, `gpuCommand`, `VRAMWrite`, and `VRAMRead` are neither saved nor reset on LoadState.
- **Impact**: Loading savestates corrupts clipping/texture/mask state, discards GP0 status bits, and can leave the screen permanently black if any GP1 control register 0x01-0x08 was never written prior to saving.
- **Suggested Fix**: Do not replay `ulStatusControl[0]` (or any `ulStatusControl[k]` whose top byte `(ulStatusControl[k] >> 24)` does not equal `k`), restore `lGPUstatusRet = pF->ulStatus;` AFTER replaying valid display-control entries, reset `gpuDataC = gpuDataP = 0;` and `VRAMWrite`/`VRAMRead`, and preserve/restore GP0 drawing registers (draw area, draw offset, texture page/window, mask bits) in the freeze state or reconstruct texpage/mask bits from `pF->ulStatus`.

### BUG-132 — `[HIGH]` `[endianness]` Missing GETLE32 in primLineGEx corrupts starting color of Gouraud polylines on big-endian PPC

- **Status**: `[ ] Open`
- **Location**: [prim.c:1375-1377](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/prim.c#L1375-L1377) (`PeopsSoftGPU/prim.c`) — `primLineGEx`
- **Details**: gpuDataM words are stored in little-endian byte order via PUTLE32 (gpu.c:1374, 1381). While every other word read in primLineGEx (lines 1366, 1367, 1377, 1379, 1382, 1389, 1390) uses GETLE32, line 1375 reads `lc1 = gpuData[0] & 0xffffff;` directly without GETLE32. On big-endian PowerPC, the byte-swapped word places the GP0 command byte (0x58-0x5F) in the red channel, swaps green and blue, and drops the true red channel.
- **Impact**: Wrong starting color on the first segment of every Gouraud-shaded polyline (GP0 0x58-0x5F) on Wii/GameCube.
- **Suggested Fix**: Change line 1375 to `lc1 = GETLE32(&gpuData[0]) & 0xffffff;`.

### BUG-133 — `[HIGH]` `[memory-safety]` Unmasked Width/Height in primLoadImage, primStoreImage, and primMoveImage causes OOB transfers and breaks 0-means-max semantics

- **Status**: `[ ] Open`
- **Location**: [prim.c:580-607,653-662](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/prim.c#L580-L607) (`PeopsSoftGPU/prim.c`) — `primLoadImage / primStoreImage / primMoveImage`
- **Details**: primLoadImage (lines 582-583), primStoreImage (lines 602-603), and primMoveImage (lines 657-658) read Width/Height (imageSX/imageSY) via GETLEs16 without PS1 hardware masking (`((w - 1) & 0x3ff) + 1`, `((h - 1) & 0x1ff) + 1`). Passing 0 (which means 1024 or 512 on PS1) or any value with bit 15 set aborts the transfer with zero pixels copied. Passing a value with upper bits 10..14 set yields Width > 1024, making `1024 - Width` negative in PEOPS_GPUwriteDataMem (gpu.c:1332, 1342) and PEOPS_GPUreadDataMem (gpu.c:1162, 1180) so ImagePtr walks backwards below psxVuw without a `< psxVuw` wrap check, causing OOB reads/writes before VRAM; in primMoveImage it can also execute up to 32767x32767 iterations and hang the console.
- **Impact**: Out-of-bounds VRAM reads/writes before psxVuw, broken full-width/full-height (0 -> 1024/512) VRAM transfers, or console hangs on upper-bit-dirty GP0 A0/C0/80 packets.
- **Suggested Fix**: Mask dimensions per PS1 hardware in all three functions: `w = ((GETLE16(&sgpuData[idx]) - 1) & 0x3ff) + 1;` and `h = ((GETLE16(&sgpuData[idx+1]) - 1) & 0x1ff) + 1;`.

### BUG-134 — `[HIGH]` `[toolchain-compat]` Missing memory input operand in GETLE16/GETLE32/GETLE16D inline asm allows miscompilation under -Ofast -flto

- **Status**: `[ ] Open`
- **Location**: [swap.h:23-37](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/swap.h#L23-L37) (`PeopsSoftGPU/swap.h`) — `GETLE16 / GETLE32 / GETLE16D`
- **Details**: GETLE16, GETLE32, and GETLE16D use non-volatile inline assembly (`lhbrx`/`lwbrx`) with only an address register input (`"r" (ptr)`) and no memory input operand (`"m" (*ptr)`) or `"memory"` clobber. Because GCC treats non-volatile asm with no memory operands as a pure function of its register inputs, GCC 15 with `-Ofast -flto` can CSE, hoist, or reorder GETLE16/GETLE32 loads across memory stores—for example in primPolyGT3 (prim.c:1216-1225) and primPolyGT4 (prim.c:1288-1298), where `GETLE32(&gpuData[0])` is called before plain C stores to `gpuData[0]`/`[3]`/`[6]`/`[9]` and then read again inside drawPoly3GT/drawPoly4GT, or when reusing `gpuDataM` / local stack addresses across `PEOPS_GPUwriteData`.
- **Impact**: Stale reads, broken shade-texture color overrides, or dead-store elimination under GCC 15 `-Ofast -flto`.
- **Suggested Fix**: Add a memory input operand (`"m" (*ptr)`) to GETLE16, GETLE32, and GETLE16D (e.g. `__asm__ ("lwbrx %0, 0, %1" : "=r" (ret) : "r" (ptr), "m" (*ptr));`), or use `static inline` wrappers around `__builtin_bswap16`/`__builtin_bswap32` on `*ptr` (which GCC lowers directly to `lhbrx`/`lwbrx` with full alias/memory tracking).

### BUG-135 — `[MEDIUM]` `[memory-safety]` Non-NUL-terminated heap over-read and NULL getenv("HOME") in ReadConfigFile, plus stack overflow in WriteConfig

- **Status**: `[ ] Open`
- **Location**: [cfg.c:184,196-203,225-227,353,416](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/cfg.c#L184) (`PeopsSoftGPU/cfg.c`) — `ReadConfigFile / WriteConfig`
- **Details**: ReadConfigFile (called on every boot via PEOPS_GPUopen -> ReadConfig with pConfigFile == NULL): (1) allocates `pB = (char *)malloc(size)` (line 196) without `+ 1` for a NUL terminator and without checking for NULL, then reads `size` bytes and passes the non-NUL-terminated buffer to 14 `strstr(pB, ...)` calls (heap buffer over-read whenever a config file exists); (2) calls `sprintf(t, "%s/gpuPeopsSoftX.cfg", getenv("HOME"))` (line 184, also lines 281 and 365) where `getenv("HOME")` returns NULL on Wii/GC libogc (UB); (3) lines 226-227 mistakenly clamp `iShowFPS` again instead of `bSSSPSXLimit`. In WriteConfig, `char t1[8]` (line 353) is too small for `SetValue("CfgFixes", (int)dwCfgFixes)` (line 416, up to 12 bytes for 32-bit int), causing a stack buffer overflow, and `SetValue`/`SetFloatValue` overwrite adjacent config keys in `pB` when the new value is longer than the old one.
- **Impact**: Undefined behavior on every game startup (`getenv("HOME") == NULL`), heap buffer over-read if a Peops config file is present, and stack buffer overflow / config corruption in WriteConfig.
- **Suggested Fix**: Guard `getenv("HOME")` for NULL before `sprintf`, allocate `malloc(size + 1)` with a NULL check and set `pB[size] = '\0'`, clamp `bSSSPSXLimit` on lines 226-227, enlarge `t1` to `char t1[32]` using `snprintf`, and avoid in-place overwriting of longer values in WriteConfig.

### BUG-136 — `[MEDIUM]` `[memory-safety]` Unbounded strcpy of 512-byte szDebugText into 64-byte szDispBuf in DoBufferSwap

- **Status**: `[ ] Open`
- **Location**: [drawGX.c:127-130](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/drawGX.c#L127-L130) (`PeopsSoftGPU/drawGX.c`) — `DoBufferSwap`
- **Details**: PEOPS_GPUdisplayText (gpu.c:216-222) allows strings up to 511 bytes into `char szDebugText[512]` (gpu.c:173). DoBufferSwap copies it via `strcpy(szDispBuf, szDebugText);` (drawGX.c:129) into `char szDispBuf[64]` (gpu.c:171) with no length bound.
- **Impact**: BSS buffer overflow into adjacent GPU globals (`szMenuBuf`, `szDebugText`, `ulStatusControl`) if any debug/OSD message exceeds 63 characters.
- **Suggested Fix**: Use bounded copy: `snprintf(szDispBuf, 64, "%s", szDebugText);` (or `strncpy` with explicit NUL termination at `szDispBuf[63]`).

### BUG-137 — `[MEDIUM]` `[logic-bug]` Horizontal centering offset Range.x0 clips the right side of the frame in GX_Flip

- **Status**: `[ ] Open`
- **Location**: [drawGX.c:88,141,286,310](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/drawGX.c#L88) (`PeopsSoftGPU/drawGX.c`) — `DoBufferSwap / BlitScreenNS_GX`
- **Details**: DoBufferSwap sets `short iDX = PreviousPSXDisplay.Range.x1;` (line 88) and calls `BlitScreenNS_GX(Xpixels, x, y, iDX, iDY)`. Inside BlitScreenNS_GX, destination writes are shifted right by `PreviousPSXDisplay.Range.x0` pixels (`surf += PreviousPSXDisplay.Range.x0 << 1` at line 286; `DSTPtr = ((unsigned long *)surf) + (PreviousPSXDisplay.Range.x0 >> 1)` at line 310), placing pixels in columns `[Range.x0, Range.x0 + iDX)`. However, DoBufferSwap then calls `GX_Flip(iDX, iDY, Xpixels, iResX_Max*2)` at line 141 starting from column 0 with width `iDX`, discarding the rightmost `Range.x0` pixels.
- **Impact**: Whenever a game uses horizontal display centering (`PreviousPSXDisplay.Range.x0 > 0`), a black bar appears on the left and the right edge of the game image is clipped off.
- **Suggested Fix**: Either pass `PreviousPSXDisplay.DisplayMode.x` (or `iDX + PreviousPSXDisplay.Range.x0`, clamped to `RESX_MAX`) as the width to `GX_Flip`, or omit the `Range.x0` destination offset in `BlitScreenNS_GX` when blitting a tight `iDX x iDY` texture.

### BUG-138 — `[MEDIUM]` `[logic-bug]` TIMEBASE (100000 Hz) vs 1000 Hz unit mismatch in FrameCapSSSPSX and calcfps

- **Status**: `[ ] Open`
- **Location**: [fps.c:190-199,353-359](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/fps.c#L190-L199) (`PeopsSoftGPU/fps.c`) — `FrameCapSSSPSX / calcfps`
- **Details**: timeGetTime() (fps.c:117, 123-127) returns 10-microsecond ticks (`TIMEBASE = 100000` Hz), but two places still assume Windows/Linux 1000 Hz millisecond ticks: (1) FrameCapSSSPSX (line 190) computes `offset += 1000 / fFrameRateHz` (100x too small, ~0.166 ms/frame instead of 16.67 ms) and line 196 sleeps `(reqticks - curticks) * 500L` us; (2) calcfps (line 355) computes `fps_skip = (float)2000 / (float)fpsskip_tck` instead of `(float)(TIMEBASE * 2) / (float)fpsskip_tck`, yielding ~6.6 FPS at full 60 FPS speed and keeping `fps_skip < fFrameRateHz` permanently true in gpu.c:571.
- **Impact**: FrameCapSSSPSX fails to cap frame rate entirely, and calcfps reports 100x-too-low fps_skip causing permanent 50% frameskipping when old frameskip fix (`dwActFixes & 0xa0`) is active with frame limiting.
- **Suggested Fix**: Replace `1000` with `TIMEBASE` in FrameCapSSSPSX (and scale thresholds/sleep to 10 us ticks: e.g. `usleep((reqticks - curticks) * 5L)` with threshold `6000`), and replace `2000` with `(TIMEBASE * 2)` at fps.c:355.

### BUG-139 — `[MEDIUM]` `[undefined-behavior]` NULL pointer arithmetic UB in VRAM transfer pointer normalization loops

- **Status**: `[ ] Open`
- **Location**: [gpu.c:1141-1144,1302-1305](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/gpu.c#L1141-L1144) (`PeopsSoftGPU/gpu.c`) — `PEOPS_GPUreadDataMem / PEOPS_GPUwriteDataMem`
- **Details**: PEOPS_GPUinit (gpu.c:460-461) zeroes VRAMWrite and VRAMRead, leaving `ImagePtr == NULL`. If a game writes GP1 0x04000002 or 0x04000003 (gpu.c:882-887, setting `DataWriteMode`/`DataReadMode = DR_VRAMTRANSFER`) before issuing GP0 0xA0/0xC0, PEOPS_GPUreadDataMem (lines 1141-1144) and PEOPS_GPUwriteDataMem (lines 1302-1305) execute `while (ImagePtr < psxVuw) ImagePtr += iGPUHeight * 1024;` starting from a NULL pointer. On Wii/GC (`psxVuw` in `0x80xxxxxx`), this performs Undefined Behavior pointer arithmetic on NULL over ~2,050 loop iterations.
- **Impact**: Undefined Behavior (pointer arithmetic on NULL) and ~2,050 wasted iterations on every early GP1 0x04 DMA transfer setup before an image load/store command.
- **Suggested Fix**: Check `if (VRAMWrite.ColsRemaining <= 0 || VRAMWrite.RowsRemaining <= 0 || !VRAMWrite.ImagePtr) { FinishedVRAMWrite(); ... }` (and equivalently for `VRAMRead`) before adjusting `ImagePtr`.

### BUG-140 — `[MEDIUM]` `[memory-safety]` PEOPS_GPUdmaChain OOB read past end of psxM and incomplete bit-23 end-of-list check

- **Status**: `[ ] Open`
- **Location**: [gpu.c:1510-1525](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/gpu.c#L1510-L1525) (`PeopsSoftGPU/gpu.c`) — `PEOPS_GPUdmaChain`
- **Details**: In PEOPS_GPUdmaChain: (1) `addr` is masked to 2 MB (`addr &= 0x1FFFFC`), then `dmaMem = addr + 4` and `PEOPS_GPUwriteDataMem(&baseAddrL[dmaMem>>2], count)` is called with `count` up to 255 words (1020 bytes) without checking that `dmaMem + count * 4 <= 0x200000`, reading past the end of `psxM` if a DMA tag is near the top of RAM; (2) the loop terminates only on `addr != 0xffffff` (line 1524) rather than PS1 hardware's bit-23 end-of-list flag (`(addr & 0x800000) == 0`), so terminators like `0x800000` wrap via `addr &= 0x1FFFFC` to address `0x000000` and execute PS1 kernel memory as GPU commands until endless-loop detection trips.
- **Impact**: Out-of-bounds read past the 2 MB PS1 main RAM buffer and corrupted GPU command processing for games using non-0xffffff bit-23 DMA chain terminators.
- **Suggested Fix**: Terminate on `!(addr & 0x800000)` (or break before masking if `addr & 0x800000`), and clamp or wrap `count` so `dmaMem + count * 4` cannot read past the 2 MB `psxM` buffer.

### BUG-141 — `[MEDIUM]` `[emulation-accuracy]` Missing GP1 0x01 (Reset Command Buffer) handler and incomplete GP1 0x00 FIFO reset

- **Status**: `[ ] Open`
- **Location**: [gpu.c:849-868](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/gpu.c#L849-L868) (`PeopsSoftGPU/gpu.c`) — `PEOPS_GPUwriteStatus`
- **Details**: PEOPS_GPUwriteStatus implements GP1 commands 0x00, 0x03-0x08, and 0x10, completely omitting `case 0x01` (GP1 Reset Command Buffer / Clear FIFO). Additionally, `case 0x00` (GP1 Reset GPU) does not clear `gpuDataC`, `gpuDataP`, `gpuCommand`, `VRAMWrite`, or `VRAMRead`. If a game or BIOS (`ResetGraph`) aborts a partial multi-word GP0 command or active VRAM transfer via GP1 0x01 or 0x00, stale FIFO/transfer state persists.
- **Impact**: Desynchronized GP0 command stream or stuck VRAM transfer mode in games that issue GP1 0x01 to cancel pending GPU packets or transfers.
- **Suggested Fix**: Add `case 0x01:` to reset `gpuDataC = gpuDataP = 0; FinishedVRAMWrite(); FinishedVRAMRead();`, and perform the same FIFO/VRAM-transfer reset in `case 0x00:`.

### BUG-142 — `[MEDIUM]` `[logic-bug]` primLineGEx tests stale global lx0/lx1/ly0/ly1 instead of slx0/slx1/sly0/sly1, dropping polylines

- **Status**: `[ ] Open`
- **Location**: [prim.c:1399-1408](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/prim.c#L1399-L1408) (`PeopsSoftGPU/prim.c`) — `primLineGEx`
- **Details**: In primLineGEx, line 1399 checks `if ((lx0 != lx1) || (ly0 != ly1))` BEFORE updating `ly0=sly0; lx0=slx0; ly1=sly1; lx1=slx1;` on lines 1401-1404. Because `lx0/lx1/ly0/ly1` are globals holding coordinates from the previous primitive (and are never initialized earlier in primLineGEx), if the previous primitive left `lx0 == lx1 && ly0 == ly1` (or at startup when globals are 0), the branch is never entered, `lx0..ly1` are never updated, and every segment of the Gouraud polyline is silently dropped. Conversely, degenerate current segments (`slx0 == slx1 && sly0 == sly1`) are drawn if the previous segment was non-degenerate.
- **Impact**: Entire Gouraud-shaded polylines silently fail to render whenever the preceding primitive ended with equal endpoints or on initial frames.
- **Suggested Fix**: Test the current segment's local coordinates on line 1399: `if ((slx0 != slx1) || (sly0 != sly1))`.

### BUG-143 — `[MEDIUM]` `[emulation-accuracy]` Decimal 200 instead of hex 0x200 in UpdateGlobalTP tests wrong bits for dithering

- **Status**: `[ ] Open`
- **Location**: [prim.c:148-150](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/prim.c#L148-L150) (`PeopsSoftGPU/prim.c`) — `UpdateGlobalTP`
- **Details**: Line 149 checks `if(gdata&200) iDither=iUseDither; else iDither=0;` using decimal `200` (`0xC8`, bits 3, 6, 7: texpage X bit 3, semi-transparency ABR bit 1, and texture color depth bit 0) instead of hexadecimal `0x200` (bit 9, `GPUSTATUS_DITHER` in externals.h:76).
- **Impact**: When `iUseDither == 1`, PS1 dithering is enabled or disabled based on unrelated texpage/blending/color-depth bits instead of the hardware dither flag.
- **Suggested Fix**: Change `if(gdata&200)` to `if(gdata&0x200)`.

### BUG-144 — `[MEDIUM]` `[undefined-behavior]` Signed left-shift overflow UB in SWAP32 and SWAP16 macros

- **Status**: `[ ] Open`
- **Location**: [swap.h:4-5](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/swap.h#L4-L5) (`PeopsSoftGPU/swap.h`) — `SWAP32 / SWAP16`
- **Details**: In SWAP32(x) (line 5) and SWAP16(x) (line 4), `(x)` is shifted left by 8 and 24 BEFORE converting to an unsigned type. When invoked with signed 32-bit integer literals or variables—such as `SWAP32(0x00808080)` in prim.c:1220-1222 and 1292-1295—`(0x00808080) << 24` and `(0x00808080) << 8` overflow 32-bit signed `int`, which is Undefined Behavior in C11 (`-std=gnu11`) and triggers GCC 15 `-Wshift-overflow` warnings at swap.h:5. Both macros also evaluate `x` multiple times.
- **Impact**: Signed shift-overflow Undefined Behavior under `-Ofast` and compiler warnings on every build.
- **Suggested Fix**: Cast `x` to unsigned before shifting—e.g. `#define SWAP16(x) ((unsigned short)__builtin_bswap16((unsigned short)(x)))` and `#define SWAP32(x) ((unsigned long)__builtin_bswap32((unsigned long)(x)))` (or cast `(unsigned long)(x)` / `(unsigned short)(x)` inside the shift expressions).

### BUG-145 — `[LOW]` `[logic-bug]` Wrong byte offset optr[x+1] instead of optr[x*3+1] in drawChar24

- **Status**: `[ ] Open`
- **Location**: [DrawString.c:67-72](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/DrawString.c#L67-L72) (`PeopsSoftGPU/DrawString.c`) — `drawChar24`
- **Details**: In drawChar24, foreground green pixels are written to `optr[x*3+1] = 0xff;` (line 69), but the `else` branch for background pixels writes `optr[x+1] = 0;` (line 70) instead of `optr[x*3+1] = 0;`, clobbering earlier pixels and leaving the current pixel's green channel uncleared.
- **Impact**: Corrupted 24-bit text rendering if DrawString is used with bpp=24.
- **Suggested Fix**: Change line 70 from `else optr[x+1] = 0;` to `else optr[x*3+1] = 0;`.

### BUG-146 — `[LOW]` `[toolchain-compat]` Pointer-vs-array linkage mismatch for psxVSecure between externals.h and gpu.c

- **Status**: `[ ] Open`
- **Location**: [externals.h:253](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/externals.h#L253) (`PeopsSoftGPU/externals.h`) — `psxVSecure`
- **Details**: PeopsSoftGPU/externals.h:253 declares `extern unsigned char * psxVSecure;` (a pointer), whereas PeopsSoftGPU/gpu.c:156 defines `unsigned char psxVSecure[(iGPUHeight*2)*1024 + (1024*1024)];` (an array). This violates C11 compatible-type linkage rules across translation units under `-flto`.
- **Impact**: LTO cross-TU type mismatch warning/UB; any external TU referencing `psxVSecure` would dereference the first 4 bytes of the VRAM guard buffer as a pointer address.
- **Suggested Fix**: Change externals.h:253 to `extern unsigned char psxVSecure[];` (and remove the unused mismatched `extern char * Xpixels;` declaration at gpu.c:1876).

### BUG-147 — `[LOW]` `[endianness]` Endianness and bitmask bugs in GPUmakeSnapshot

- **Status**: `[ ] Open`
- **Location**: [gpu.c:381,398-401](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/gpu.c#L381) (`PeopsSoftGPU/gpu.c`) — `GPUmakeSnapshot`
- **Details**: GPUmakeSnapshot reads `color = psxVuw[i*1024+j];` directly without `GETLE16(...)`, even though psxVuw stores 16-bit pixels in little-endian byte order on big-endian PowerPC. In addition, lines 399-401 mask the 5-bit channels with `& 0xf1` instead of `& 0xf8` (dropping bit 3 and leaking bit 0 from the neighboring channel), and line 381 passes `getenv("HOME")` (NULL on Wii/GC) to `sprintf`.
- **Impact**: Corrupted colors in BMP VRAM snapshots and NULL `%s` UB if GPUmakeSnapshot is invoked.
- **Suggested Fix**: Use `color = GETLE16(&psxVuw[i*1024+j]);`, mask RGB components with `& 0xf8`, and check `getenv("HOME")` for NULL.

### BUG-148 — `[LOW]` `[logic-bug]` BuildDispMenu writes OSD indicator characters past szMenuBuf NUL terminator

- **Status**: `[ ] Open`
- **Location**: [menu.c:103-123](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/menu.c#L103-L123) (`PeopsSoftGPU/menu.c`) — `BuildDispMenu`
- **Details**: BuildDispMenu initializes `szMenuBuf` via `strcpy(szMenuBuf, "        ");` (putting a NUL terminator at index 8), then writes controller mode and slot indicators at `szMenuBuf[23]` and `szMenuBuf[24]` (lines 105-122), which are past the NUL terminator and ignored by `strcat(szDispBuf, szMenuBuf)` in drawGX.c:134.
- **Impact**: Core flag indicators (A/M/G/D and slot number) are never displayed in the OSD string.
- **Suggested Fix**: Initialize `szMenuBuf` with at least 25 spaces (plus NUL at index 25) or build the string sequentially with `snprintf`.

### BUG-149 — `[LOW]` `[logic-bug]` Polyline handlers read stale gpuDataM[254..255] entries past gpuDataC when unterminated

- **Status**: `[ ] Open`
- **Location**: [prim.c:1340-1352,1362-1411,1452-1462,1475-1509](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/prim.c#L1340-L1352) (`PeopsSoftGPU/prim.c`) — `primLineGEx / primLineGSkip / primLineFEx / primLineFSkip`
- **Details**: PEOPS_GPUwriteDataMem dispatches flat polylines (`primTableCX == 254`) after filling `gpuDataM[0..253]` and Gouraud polylines (`primTableCX == 255`) after filling `gpuDataM[0..254]`. However, primLineFEx/primLineFSkip/primLineGEx/primLineGSkip all use `iMax = 255`: when no `0x50005000` terminator was present in the packet, primLineFEx/primLineFSkip read unwritten/stale `gpuDataM[254]` and `gpuDataM[255]`, and primLineGEx/primLineGSkip read `gpuDataM[254]` then `i++` and read unwritten/stale `gpuDataM[255]` as the last coordinate.
- **Impact**: Spurious trailing line segment drawn from stale buffer contents if a polyline reaches the 254/255-word buffer limit without a terminator.
- **Suggested Fix**: Set `iMax = 253` in primLineFEx/primLineFSkip and `iMax = 253` (checking `i + 1 <= 254` before reading `gpuData[i+1]`) in primLineGEx/primLineGSkip.

### BUG-150 — `[LOW]` `[emulation-accuracy]` primSprtSRest applies 11-bit sign extension after adding texture-wrap offset s

- **Status**: `[ ] Open`
- **Location**: [prim.c:936-1000](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/prim.c#L936-L1000) (`PeopsSoftGPU/prim.c`) — `primSprtSRest`
- **Details**: When splitting a sprite that wraps across a 256-pixel texture page boundary, primSprtSRest adds the offset `s` (`256 - tX`, `512 - tX`, etc.) to `sX`/`sY` (lines 945-989) before calling `AdjustCoord1()` at line 999. Because `AdjustCoord1()` sign-extends 11-bit coordinates (`<< 21 >> 21`), any wrapped sub-sprite whose adjusted coordinate crosses 1024 (e.g., `sX = 1000, s = 56 -> 1056`, visible when `DrawOffset.x` is negative) wraps around to `-992` instead of remaining at `1056`.
- **Impact**: Wrapped parts of large sprites crossing X=1024 or Y=1024 with negative draw offsets are misplaced off-screen.
- **Suggested Fix**: Sign-extend `sX`/`sY` via `AdjustCoord1()` BEFORE adding the texture-wrap offset `s` in primSprtSRest.

### BUG-151 — `[LOW]` `[endianness]` GETLEs32 casts to wrong pointer type and truncates to 16-bit short; broken #else fallbacks

- **Status**: `[ ] Open`
- **Location**: [swap.h:19,46-50](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/swap.h#L19) (`PeopsSoftGPU/swap.h`) — `GETLEs32`
- **Details**: Line 19 defines `#define GETLEs32(X) ((short)GETLE32((unsigned short *)X))`, passing an incompatible `(unsigned short *)` pointer to `GETLE32(unsigned long *)` and truncating the 32-bit return value to 16-bit `(short)`. Additionally, the `#else` (non-`_BIG_ENDIAN`) fallback macros on lines 46-50 omit pointer dereferences, miss semicolons, and assign `X` to `X` instead of `Y` in `PUTLE16`/`PUTLE32`.
- **Impact**: Any future caller of GETLEs32 gets truncated 16-bit results and pointer-type warnings; non-big-endian builds fail to compile.
- **Suggested Fix**: Fix line 19 to `#define GETLEs32(X) ((long)GETLE32((unsigned long *)(X)))` and fix the `#else` fallback macros to properly dereference `(X)` and assign `(Y)`.

---

## 7. Software GPU Rasterizer (soft.c) & Hardware GX GPU (PeopsGXGPU)

**Files reviewed (13)** · **Bugs: 19** (Critical: 3, High: 7, Medium: 6, Low: 3)

### BUG-152 — `[CRITICAL]` `[memory-safety]` Guaranteed NULL function-pointer dereference crash on first GP0 command in PeopsGXGPU

- **Status**: `[ ] Open`
- **Location**: [gpu.c:1049-1105](file:///Users/kbld/WiiSXRX/PeopsGXGPU/gpu.c#L1049-L1105) (`PeopsGXGPU/gpu.c`) — `PEOPS_GPUwriteDataMem, primTableJ, primTableSkip`
- **Details**: In PeopsGXGPU, there is no prim.c implementation; PeopsGXGPU/stubs.c:48-49 defines void (*primTableJ[256])(unsigned char *); and void (*primTableSkip[256])(unsigned char *); as uninitialized global arrays (zero-filled to NULL in BSS). PEOPS_GPUwriteDataMem (PeopsGXGPU/gpu.c:1049-1053, 1104) selects primFunc = bSkipNextFrame ? primTableSkip : primTableJ and unconditionally calls primFunc[gpuCommand]((unsigned char *)gpuDataM); with no NULL check as soon as any GP0 command with non-zero primTableCX[command] is received.
- **Impact**: Guaranteed immediate NULL function-pointer jump crash (ISI exception at 0x00000000 on Wii/GC) on the first GP0 command when building with make GPU=GX.
- **Suggested Fix**: Implement the GP0 primitive dispatch tables (primTableJ and primTableSkip) for the GX backend, and guard indirect calls with if (primFunc[gpuCommand]) primFunc[gpuCommand]((unsigned char *)gpuDataM);.

### BUG-153 — `[CRITICAL]` `[logic-bug]` PEOPS_GPUopen always fails (-1) and GX rendering/display functions are unimplemented stubs

- **Status**: `[ ] Open`
- **Location**: [gpu.c:334-360, 394-430, 491-509](file:///Users/kbld/WiiSXRX/PeopsGXGPU/gpu.c#L334-L360) (`PeopsGXGPU/gpu.c`) — `PEOPS_GPUopen, PEOPS_GPUupdateLace, updateDisplay`
- **Details**: The PeopsGXGPU backend cannot initialize or render any video output: PEOPS_GPUopen (lines 334-360) comments out display/GX initialization, hardcodes d = 0; at line 352, and always returns -1 (failure). Furthermore, PEOPS_GPUupdateLace (lines 507-509), updateDisplay (lines 394-430), ChangeDispOffsetsY (lines 491-493), and updateDisplayIfChanged (lines 499-501) are unimplemented stubs that never perform GX rendering, buffer swaps, or display updates.
- **Impact**: Building WiiSXRX with make GPU=GX fails at plugin open (PEOPS_GPUopen always returns -1) and has no working GX display or rendering path.
- **Suggested Fix**: Implement GX/VI display initialization in PEOPS_GPUopen (returning 0 on success) and implement frame presentation, display offset updates, and buffer swapping in updateDisplay, PEOPS_GPUupdateLace, ChangeDispOffsetsY, and updateDisplayIfChanged.

### BUG-154 — `[CRITICAL]` `[memory-safety]` Out-of-bounds VRAM write and LineOffset underflow in FillSoftwareArea

- **Status**: `[ ] Open`
- **Location**: [soft.c:1225-1269](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/soft.c#L1225-L1269) (`PeopsSoftGPU/soft.c`) — `FillSoftwareArea`
- **Details**: FillSoftwareArea validates only the upper bounds (y0 >= iGPUHeight, x0 > 1023, and clamps x1/y1) and checks y0 > y1 / x0 > x1, but never validates negative x0, y0, x1, or y1. Its caller primBlkFill (PeopsSoftGPU/prim.c:623-638) passes unmasked signed 16-bit coordinates via GETLEs16(&sgpuData[2]) and GETLEs16(&sgpuData[3]). When y0 < -256 (for example, if bit 15 is set in a GP0(02h) Y coordinate, which real PS1 hardware ignores via 10-bit/9-bit masking), DSTPtr = psxVuw + (1024 * y0) + x0 points before the 512 KB front guard of psxVSecure into unrelated BSS memory. Additionally, when x0 < 0 such that dx = x1 - x0 > 1024, unsigned short LineOffset = 1024 - dx (or 512 - dx in the even-width path) underflows to ~65535, advancing DSTPtr by ~128 KB per scanline and writing past the end of psxVSecure.
- **Impact**: Arbitrary out-of-bounds memory corruption in BSS/MEM1 before or after psxVSecure when a game issues GP0(02h) Quick Rectangle Fill with negative or unmasked coordinates, causing crashes or corrupted emulator state.
- **Suggested Fix**: Mask or clamp coordinates to valid PS1 VRAM bounds before computing DSTPtr and dx/dy: in primBlkFill mask x0 to & 0x3f0 and y0 to & 0x1ff per PS1 hardware (and wrap VRAM if x1 > 1024 / y1 > 512), and in FillSoftwareArea reject x1 <= 0 || y1 <= 0 and clamp x0 < 0 to 0 and y0 < 0 to 0 before computing dx = x1 - x0 and dy = y1 - y0.

### BUG-155 — `[HIGH]` `[memory-safety]` Unchecked getenv("HOME") NULL passed to sprintf and overlapping-buffer sprintf UB in cfg.c/gpu.c

- **Status**: `[ ] Open`
- **Location**: [cfg.c:110, 181-204, 275](file:///Users/kbld/WiiSXRX/PeopsGXGPU/cfg.c#L110) (`PeopsGXGPU/cfg.c`) — `ReadConfigFile, ExecCfg, WriteConfig, DoTextSnapShot, GPUmakeSnapshot`
- **Details**: ReadConfigFile (PeopsGXGPU/cfg.c:110), ExecCfg (cfg.c:197), WriteConfig (cfg.c:275), DoTextSnapShot (PeopsGXGPU/gpu.c:189), and GPUmakeSnapshot (gpu.c:246) pass getenv("HOME") directly to sprintf(..., "%s/...", getenv("HOME")) without checking for NULL. On Wii/GameCube (libogc), HOME is not set so getenv("HOME") returns NULL, invoking undefined behavior (formatting "(null)/..." or crashing depending on libc). Additionally, ExecCfg (cfg.c:187, 193, 199) executes sprintf(cfg, "%s %s", cfg, arg) where source and destination buffers overlap (undefined behavior in C11) and calls system(cfg), which is unsupported on Wii/GameCube.
- **Impact**: Undefined behavior, corrupted paths, or crashes whenever config fallback paths, ExecCfg, or snapshots are executed on Wii/GameCube.
- **Suggested Fix**: Check const char *home = getenv("HOME"); and fall back to a valid Wii/GC path (e.g., SD/USB app directory) or abort if NULL. In ExecCfg, use a separate destination buffer or strcat/snprintf instead of overlapping sprintf, and remove/guard POSIX system() calls on Wii/GC.

### BUG-156 — `[HIGH]` `[memory-safety]` Heap over-read, stack overflow, in-place overwrite, and memory leak in PeopsGXGPU/cfg.c

- **Status**: `[ ] Open`
- **Location**: [cfg.c:60-88, 122-127, 263, 321-330](file:///Users/kbld/WiiSXRX/PeopsGXGPU/cfg.c#L60-L88) (`PeopsGXGPU/cfg.c`) — `ReadConfigFile, WriteConfig, SetValue, SetFloatValue`
- **Details**: PeopsGXGPU/cfg.c has multiple memory safety bugs in config file parsing and writing: (1) ReadConfigFile (lines 122-127) allocates malloc(size) without +1 for a NUL terminator and without checking for NULL, then reads size bytes via fread; subsequent strstr(pB, ...) calls in GetValue/GetFloatValue scan past the end of the heap buffer. (2) WriteConfig (line 263) allocates an 8-byte stack buffer char t1[8], into which SetValue/SetFloatValue (lines 66, 81) format arbitrary 32-bit integers like dwCfgFixes ("%d", up to 11 chars + NUL) and floats like fFrameRate ("%.1f"), causing a stack buffer overflow; SetValue/SetFloatValue also write directly over p in-place via strncpy(p, t1, len), overwriting the following newline or next config key whenever the new value has more digits than the previous one. (3) WriteConfig (line 325) returns without calling free(pB) if fopen(t, "wb") fails.
- **Impact**: Heap buffer over-read in ReadConfigFile, stack buffer overflow and config file corruption in WriteConfig, and heap memory leak when opening the config file for writing fails.
- **Suggested Fix**: In ReadConfigFile, allocate malloc(size + 1), check for NULL, and NUL-terminate pB[nread] = '\0'. In WriteConfig, enlarge t1 (e.g., char t1[32]), use snprintf, free(pB) before returning when fopen fails, and rebuild the line or shift the tail when updating a value whose length changed.

### BUG-157 — `[HIGH]` `[undefined-behavior]` Array-vs-pointer extern type mismatch for psxVSecure between externals.h and gpu.c

- **Status**: `[ ] Open`
- **Location**: [externals.h:224-224](file:///Users/kbld/WiiSXRX/PeopsGXGPU/externals.h#L224-L224) (`PeopsGXGPU/externals.h`) — `psxVSecure`
- **Details**: PeopsGXGPU/gpu.c:56 defines psxVSecure as an array: unsigned char psxVSecure[(iGPUHeight * 2) * 1024 + (1024 * 1024)];, whereas PeopsGXGPU/externals.h:224 declares it as a pointer: extern unsigned char * psxVSecure;. Under C linkage, accessing an array definition through an extern pointer declaration reads the first 4 bytes of the array as a memory address rather than taking the array's address, and triggers an ODR/type mismatch under LTO (-flto).
- **Impact**: Guaranteed crash/corruption if any translation unit including externals.h dereferences psxVSecure, and undefined behavior / LTO type-mismatch diagnostics when compiling PeopsGXGPU with GCC 15 -flto.
- **Suggested Fix**: Change PeopsGXGPU/externals.h:224 from extern unsigned char * psxVSecure; to extern unsigned char psxVSecure[];.

### BUG-158 — `[HIGH]` `[memory-safety]` Missing VRAM wrap check causes OOB writes in PEOPS_GPUwriteDataMem and NULL ImagePtr wrap loop

- **Status**: `[ ] Open`
- **Location**: [gpu.c:825-828, 991-1039](file:///Users/kbld/WiiSXRX/PeopsGXGPU/gpu.c#L825-L828) (`PeopsGXGPU/gpu.c`) — `PEOPS_GPUwriteDataMem, PEOPS_GPUreadDataMem`
- **Details**: In PEOPS_GPUwriteDataMem, when advancing to the next scanline of a VRAM upload (lines 1025 and 1037: VRAMWrite.ImagePtr += 1024 - VRAMWrite.Width;), there is no wraparound check against psxVuw_eom (unlike PEOPS_GPUreadDataMem at lines 845-846 and 867-868). Consequently, when a VRAM transfer wraps past scanline 511, the next PUTLE16(VRAMWrite.ImagePtr, ...) at line 1028 (for odd-width rows) or line 1007 (for even-width rows) writes out-of-bounds past psxVuw_eom into the guard buffer instead of wrapping to scanline 0. Additionally, if GP1(04h) switches DataWriteMode or DataReadMode to DR_VRAMTRANSFER (lines 596-599) before a GP0(A0h)/(C0h) initializes VRAMWrite.ImagePtr / VRAMRead.ImagePtr (which PEOPS_GPUinit zeroes to NULL), lines 993-994 and 827-828 execute while (ImagePtr < psxVuw) ImagePtr += iGPUHeight * 1024;, performing repeated undefined pointer arithmetic from NULL across ~2 GB of address space until landing at an arbitrary VRAM offset.
- **Impact**: Out-of-bounds VRAM writes and corrupted scanline wrapping on bottom-edge VRAM uploads, plus undefined NULL pointer arithmetic and bogus VRAM offsets if DMA direction is set before a transfer command.
- **Suggested Fix**: Add if (VRAMWrite.ImagePtr >= psxVuw_eom) VRAMWrite.ImagePtr -= iGPUHeight * 1024; immediately after lines 1025 and 1037 (matching PEOPS_GPUreadDataMem). Also check if (!VRAMWrite.ImagePtr) / if (!VRAMRead.ImagePtr) before entering the pointer-wrap loops and either abort the transfer or reset to FinishedVRAMWrite()/FinishedVRAMRead().

### BUG-159 — `[HIGH]` `[toolchain-compat]` Broken GETLEs32 macro, missing memory dependency in PPC asm loads, and broken fallback macros in swap.h

- **Status**: `[ ] Open`
- **Location**: [swap.h:19-50](file:///Users/kbld/WiiSXRX/PeopsGXGPU/swap.h#L19-L50) (`PeopsGXGPU/swap.h`) — `GETLEs32, GETLE16, GETLE32, GETLE16D, PUTLE16, PUTLE32`
- **Details**: PeopsGXGPU/swap.h has three defects: (1) Line 19 defines #define GETLEs32(X) ((short)GETLE32((unsigned short *)X)), which truncates the 32-bit return value to a 16-bit short and passes an incompatible unsigned short * to GETLE32(unsigned long *) (a compilation error in GCC 15 -std=gnu11). (2) Lines 23-37 define GETLE16, GETLE32, and GETLE16D using non-volatile inline asm (lhbrx/lwbrx) with only "r"(ptr) as input and neither a "m"(*ptr) memory input operand nor a "memory" clobber; under GCC 15 -Ofast -flto, GCC treats these asm blocks as pure functions of the pointer value and may reorder or CSE loads across writes to *ptr (e.g., PUTLE32(&gdata, gdata) followed by inlined GETLE32(pMem) in PEOPS_GPUwriteData/PEOPS_GPUwriteDataMem). (3) Lines 46-50 (#else //!_BIG_ENDIAN) are broken: GETLE16/GETLE32 return pointers without dereferencing, GETLE16D lacks a semicolon in the statement expression, and PUTLE16/PUTLE32 assign to cast rvalues using X instead of Y.
- **Impact**: Compilation failure or silent 16-bit truncation on any use of GETLEs32, potential miscompilation/stale loads under GCC 15 -Ofast -flto for GETLE16/GETLE32/GETLE16D, and broken non-big-endian fallback macros.
- **Suggested Fix**: Fix GETLEs32 to ((long)GETLE32((unsigned long *)(X))) (or int32_t); add "m"(*ptr) to the input constraints of GETLE16/GETLE32/GETLE16D (or use __builtin_bswap16/__builtin_bswap32 on dereferenced pointers); and fix the #else fallback macros to properly dereference *(unsigned short *)(X) and assign *(unsigned short *)(X) = (Y).

### BUG-160 — `[HIGH]` `[logic-bug]` Misplaced parenthesis adds TWin.Position.y0 to X instead of Y in 15-bit FASTSOLID texture-window quads

- **Status**: `[ ] Open`
- **Location**: [soft.c:4507-4508, 4619-4620](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/soft.c#L4507-L4508) (`PeopsSoftGPU/soft.c`) — `drawPoly4TD_TW, drawPoly4TD_TW_S`
- **Details**: In both drawPoly4TD_TW (lines 4507-4508) and drawPoly4TD_TW_S (lines 4619-4620), inside the active #ifdef FASTSOLID path (FASTSOLID is defined at line 106), the first pixel of each pair computes its VRAM texel index as ((((posY>>16) & (TWin.Position.y1-1))+GlobalTextAddrY)<<10)+TWin.Position.y0+((posX>>16) & (TWin.Position.x1-1))+GlobalTextAddrX+TWin.Position.x0. Because +TWin.Position.y0 is placed outside the <<10 shift, the texture window Y offset is added to the X coordinate instead of the Y coordinate. The paired second pixel (j+1), the trailing pixel (j==xmax), and the non-FASTSOLID loops all place +TWin.Position.y0 inside <<10.
- **Impact**: Every opaque, non-masked 15-bit textured quad or sprite drawn with a non-zero texture window Y offset (TWin.Position.y0 != 0) renders with alternating-column texture corruption (wrong row and horizontally shifted texels on every even column of each span).
- **Suggested Fix**: Move +TWin.Position.y0 inside the <<10 parentheses in both functions: ((((posY>>16) & (TWin.Position.y1-1))+GlobalTextAddrY+TWin.Position.y0)<<10)+((posX>>16) & (TWin.Position.x1-1))+GlobalTextAddrX+TWin.Position.x0.

### BUG-161 — `[HIGH]` `[memory-safety]` Out-of-bounds read, inverted clip offset, and swapped 4-bit nibbles in DrawSoftwareSpriteMirror

- **Status**: `[ ] Open`
- **Location**: [soft.c:6574-6634](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/soft.c#L6574-L6634) (`PeopsSoftGPU/soft.c`) — `DrawSoftwareSpriteMirror`
- **Details**: DrawSoftwareSpriteMirror has three concrete bugs: (1) Texture addresses textY0 + (sprCY * lYDir) and textX0 + (sprCX * lXDir) are never wrapped modulo 256 (& 0xff). With Y-mirroring (lYDir == -1), sprtH can be up to 511 (sH & 0x1ff in prim.c), so when textY0 == 0 (GlobalTextAddrY == 0, ty == 0), (textY0 + sprCY * lYDir) << 11 reaches -1,044,480 bytes from psxVub, reading ~520 KB before the start of psxVSecure (exceeding its 512 KB front guard). (2) When clipping sprtY < drawY (line 6578) or sprtX < drawX (line 6586), textY0 and textX0 are unconditionally incremented by (drawY - sprtY) / (drawX - sprtX), moving the texture start in the wrong direction when lYDir == -1 or lXDir == -1. (3) In 4-bit mode (case 0, lines 6600 and 6609-6610), odd widths are truncated by sprtW = sprtW / 2 and the high nibble ((tC >> 4) & 0xf) is unconditionally drawn before the low nibble (tC & 0xf) even when only Y-mirror (0x2000, lXDir == 1) is active, horizontally swapping every pair of pixels.
- **Impact**: Out-of-bounds memory read before psxVSecure on tall Y-mirrored sprites, corrupted texture coordinates on clipped mirrored sprites, and horizontally scrambled pixel pairs on Y-only mirrored 4-bit sprites.
- **Suggested Fix**: Determine lXDir and lYDir before clipping and adjust textY0 += (drawY - sprtY) * lYDir and textX0 += (drawX - sprtX) * lXDir; wrap U/V coordinates with & 0xff inside the texture page (GlobalTextAddrY + ((ty + sprCY * lYDir) & 0xff)) in all three cases; and in case 0 handle odd widths and select nibble order based on lXDir (low-then-high when lXDir == 1, high-then-low when lXDir == -1).

### BUG-162 — `[MEDIUM]` `[logic-bug]` Copy-paste typo clamps iShowFPS instead of bSSSPSXLimit in ReadConfigFile

- **Status**: `[ ] Open`
- **Location**: [cfg.c:147-149](file:///Users/kbld/WiiSXRX/PeopsGXGPU/cfg.c#L147-L149) (`PeopsGXGPU/cfg.c`) — `ReadConfigFile`
- **Details**: In ReadConfigFile (PeopsGXGPU/cfg.c:147-149), immediately after GetValue("SSSPSXLimit", bSSSPSXLimit);, lines 148-149 erroneously clamp iShowFPS (if(iShowFPS<0) iShowFPS=0; if(iShowFPS>1) iShowFPS=1; — copied from lines 144-145) instead of clamping bSSSPSXLimit.
- **Impact**: Out-of-range values for SSSPSXLimit in the config file are never normalized to 0/1.
- **Suggested Fix**: Clamp bSSSPSXLimit instead of iShowFPS on lines 148-149.

### BUG-163 — `[MEDIUM]` `[logic-bug]` TIMEBASE unit mismatch (100x error) in FrameCapSSSPSX/calcfps and stale dwFrameRateTicks in SetAutoFrameCap

- **Status**: `[ ] Open`
- **Location**: [fps.c:191-200, 351, 432-455](file:///Users/kbld/WiiSXRX/PeopsGXGPU/fps.c#L191-L200) (`PeopsGXGPU/fps.c`) — `FrameCapSSSPSX, calcfps, SetAutoFrameCap`
- **Details**: PeopsGXGPU/fps.c defines TIMEBASE as 100000 (10-microsecond ticks, since timeGetTime() returns diff_usec(0, nowTick) / 10), yet two functions hardcode 1000 Hz millisecond constants: (1) FrameCapSSSPSX (lines 191-197) increments offset += 1000 / fFrameRateHz (100x too small for TIMEBASE=100000) and calls usleep((reqticks - curticks) * 500L) (50x wrong multiplier for 10 us ticks, and note usleep sleeps 500x ms-halves instead of 10 us units). (2) calcfps (line 351) computes fps_skip = (float)2000 / (float)fpsskip_tck; instead of (float)(TIMEBASE * 2) / (float)fpsskip_tck, producing values 100x too small. (3) SetAutoFrameCap (lines 432-455) only updates dwFrameRateTicks inside the else branch (line 454), leaving dwFrameRateTicks stale whenever dwActFixes & 32 is set.
- **Impact**: SSSPSX frame limiting does not limit at the target framerate, frameskip FPS estimation under-reports by 100x (triggering constant unnecessary frame skipping when UseFrameSkip && UseFrameLimit), and dwFrameRateTicks becomes stale under fix bit 32.
- **Suggested Fix**: Use (float)TIMEBASE / fFrameRateHz in FrameCapSSSPSX (and scale the usleep argument consistently with TIMEBASE, i.e., * (1000000 / TIMEBASE) / 2 = * 5), replace 2000 with (float)(TIMEBASE * 2) in calcfps line 351, and update dwFrameRateTicks = (unsigned long)(TIMEBASE / fFrameRateHz); after the if (dwActFixes & 32) / else block in SetAutoFrameCap.

### BUG-164 — `[MEDIUM]` `[logic-bug]` GPUmakeSnapshot writes truncated 56-byte corrupt BMP files with no pixel data

- **Status**: `[ ] Open`
- **Location**: [gpu.c:204-273](file:///Users/kbld/WiiSXRX/PeopsGXGPU/gpu.c#L204-L273) (`PeopsGXGPU/gpu.c`) — `GPUmakeSnapshot`
- **Details**: GPUmakeSnapshot (PeopsGXGPU/gpu.c:204-273) constructs and writes a 54-byte BMP header whose file-size field claims height * 1024 * 3 + 0x38 bytes (1,572,920 bytes for 1024x512 24-bit BMP), but the pixel-writing loop (lines 260-268) is commented out, so it writes only 2 trailing zero bytes (56 bytes total). It also probes filenames with an unbounded do { snapshotnr++; ... } while (TRUE); loop using unchecked getenv("HOME") (line 246).
- **Impact**: Any call to GPUmakeSnapshot writes a truncated, unreadable 56-byte corrupt BMP file (and fails on Wii/GC due to NULL HOME).
- **Suggested Fix**: Restore the pixel conversion loop using GETLE16(&psxVuw[i * 1024 + j]) with correct 5-to-8-bit channel masks (0xf8 instead of 0xf1), fix the base directory path instead of getenv("HOME"), and cap snapshotnr iterations.

### BUG-165 — `[MEDIUM]` `[emulation-accuracy]` GetTextureTransColGX32_S truncates packed 32-bit Gouraud multipliers to 16-bit short

- **Status**: `[ ] Open`
- **Location**: [soft.c:1107-1128](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/soft.c#L1107-L1128) (`PeopsSoftGPU/soft.c`) — `GetTextureTransColGX32_S`
- **Details**: All nine opaque 2-pixel Gouraud-textured quad rasterizers (drawPoly4TGEx4_S, drawPoly4TGEx4_TW_S, drawPoly4TGEx8_S, drawPoly4TGEx8_TW_S, drawPoly4TGD_S, drawPoly4TGD_TW_S, and FASTSOLID loops of drawPoly4TGEx4/Ex8/TGD at lines 4892-4897, 5040-5045, 5224-5229, 5391-5396, 5531-5536, 5701-5706, 5851-5856, 5975-5982, 6126-6131) pack two adjacent pixels' Gouraud color factors into 32-bit integers like (cB1>>16)|((cB1+difB)&0xff0000) and pass them to GetTextureTransColGX32_S. However, GetTextureTransColGX32_S declares short m1, short m2, short m3, silently truncating the upper 16 bits (pixel 2's shade) before multiplying both pixels in color by the single 16-bit factor m1/m2/m3. Furthermore, even with 32-bit parameters, a single scalar multiplication X32COL1(color) * m1 cannot multiply two packed 16-bit lanes independently without cross-lane carry.
- **Impact**: All opaque Gouraud-shaded textured quads lose horizontal shading resolution by half (every pixel pair uses the left pixel's Gouraud shade, causing 2-pixel banding on gradients).
- **Suggested Fix**: Either pass the two pixels' multipliers separately (m1_lo, m1_hi, etc.) or unpack the low and high 16-bit lanes inside GetTextureTransColGX32_S (taking unsigned long m1, m2, m3) and multiply the two 16-bit pixels' channels independently before packing the result.

### BUG-166 — `[MEDIUM]` `[logic-bug]` Zero- or negative-width 4-bit sprites write spurious pixels in DrawSoftwareSprite

- **Status**: `[ ] Open`
- **Location**: [soft.c:6680-6776](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/soft.c#L6680-L6776) (`PeopsSoftGPU/soft.c`) — `DrawSoftwareSprite`
- **Details**: DrawSoftwareSprite checks if ((sprtY+sprtH)<drawY) return; and if ((sprtX+sprtW)<drawX) return; using strict < instead of <=, and never checks sprtW <= 0 || sprtH <= 0 (nor drawX > drawW / drawY > drawH). When a 4-bit sprite ends up with sprtW == 0 (for example, a zero-width primSprtS or a sprite clipped exactly at sprtX + sprtW == drawX) and textX0 is odd, line 6708 sets bWS = TRUE and decrements sprtW to -1, and line 6709 evaluates (-1 & 1) as true and also sets bWT = TRUE. The loops then write 2 garbage pixels per scanline (sprA and sprA+1), which can also write past drawW or out of an empty clipping rectangle when drawX > drawW (where line 6698 produces negative sprtW).
- **Impact**: Spurious and potentially out-of-clip-area pixel writes on zero-width, edge-clipped, or empty-draw-area 4-bit sprites.
- **Suggested Fix**: Change lines 6682 and 6690 to <= (if ((sprtY + sprtH) <= drawY) return; and if ((sprtX + sprtW) <= drawX) return;), and add if (sprtW <= 0 || sprtH <= 0) return; immediately after lines 6697-6698.

### BUG-167 — `[MEDIUM]` `[emulation-accuracy]` Broken endpoint color swap in DrawSoftwareLineShade flattens right-to-left shaded lines

- **Status**: `[ ] Open`
- **Location**: [soft.c:7422-7433](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/soft.c#L7422-L7433) (`PeopsSoftGPU/soft.c`) — `DrawSoftwareLineShade`
- **Details**: In DrawSoftwareLineShade, when swapping endpoints for right-to-left diagonal lines (dx < 0), line 7426 has //rgbt = rgb0; commented out, and lines 7429 and 7432 execute rgb0 = rgb1; ... rgb1 = rgb0;. Because rgb0 was already overwritten with rgb1, both endpoints end up with rgb1 and the original rgb0 is lost.
- **Impact**: All right-to-left diagonal Gouraud-shaded lines render in a flat solid color (rgb1) instead of shading smoothly from rgb0 to rgb1.
- **Suggested Fix**: Uncomment unsigned long rgbt = rgb0; (declaring rgbt) before rgb0 = rgb1; and assign rgb1 = rgbt; at line 7432.

### BUG-168 — `[LOW]` `[toolchain-compat]` Tentative definition of incomplete array ptCursorPoint[] allocates only 1 element

- **Status**: `[ ] Open`
- **Location**: [stubs.c:38-38](file:///Users/kbld/WiiSXRX/PeopsGXGPU/stubs.c#L38-L38) (`PeopsGXGPU/stubs.c`) — `ptCursorPoint`
- **Details**: PeopsGXGPU/stubs.c:38 declares PSXPoint_t ptCursorPoint[]; as a tentative definition of an array of unknown bound. In C, a tentative definition with incomplete array type defaults to a 1-element array (PSXPoint_t ptCursorPoint[1]) at the end of the translation unit, whereas Peops GPU code expects 8 cursor entries (ptCursorPoint[8]).
- **Impact**: Any indexing of ptCursorPoint[1..7] will read/write out-of-bounds in BSS, and strict compilers warn about tentative definitions of incomplete arrays.
- **Suggested Fix**: Specify the explicit array size: PSXPoint_t ptCursorPoint[8];.

### BUG-169 — `[LOW]` `[emulation-accuracy]` Wrong V coordinate (posY+difY) on trailing odd pixel in drawPoly4TEx8_TW and drawPoly4TEx8_TW_S

- **Status**: `[ ] Open`
- **Location**: [soft.c:3940-3945, 3988-3993, 4065-4070, 4113-4118](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/soft.c#L3940-L3945) (`PeopsSoftGPU/soft.c`) — `drawPoly4TEx8_TW, drawPoly4TEx8_TW_S`
- **Details**: In both drawPoly4TEx8_TW (lines 3942 and 3990) and drawPoly4TEx8_TW_S (lines 4067 and 4115), the trailing odd-pixel handler (if (j == xmax)) in both the FASTSOLID and non-FASTSOLID loops indexes the texture V coordinate using ((posY+difY)>>16) instead of (posY>>16), while using (posX>>16) for U. All other 8-bit/4-bit/15-bit quad functions use (posY>>16) at j == xmax.
- **Impact**: The rightmost pixel of every odd-width span in 8-bit texture-windowed flat quads/sprites samples one texel step ahead vertically, causing subtle seam artifacts on rotated or vertically scaled 8-bit textured quads.
- **Suggested Fix**: Replace ((posY+difY)>>16) with (posY>>16) in all four if (j == xmax) blocks.

### BUG-170 — `[LOW]` `[emulation-accuracy]` Missing dithering call in drawPoly4TGD when iDither is enabled

- **Status**: `[ ] Open`
- **Location**: [soft.c:6178-6185](file:///Users/kbld/WiiSXRX/PeopsSoftGPU/soft.c#L6178-L6185) (`PeopsSoftGPU/soft.c`) — `drawPoly4TGD`
- **Details**: In the non-FASTSOLID loop of drawPoly4TGD (lines 6178-6185), both branches of if (iDither) call GetTextureTransColGX(...) identically instead of calling GetTextureTransColGX_Dither(...) when iDither is non-zero (unlike drawPoly4TGD_S and the other Gouraud-textured functions).
- **Impact**: Dithering is silently disabled for semi-transparent or masked 15-bit Gouraud-shaded textured quads even when dithering is enabled.
- **Suggested Fix**: Call GetTextureTransColGX_Dither(&psxVuw[(i<<10)+j], ..., j, i) in the if (iDither) branch.

---

## 8. Wii/GC Main Loop, MEM2, Plugins & Controller Input

**Files reviewed (26)** · **Bugs: 25** (Critical: 2, High: 10, Medium: 10, Low: 3)

### BUG-171 — `[CRITICAL]` `[memory-safety]` Unbounded NUL-less scans and OOB zero-writes in config/argv parser

- **Status**: `[ ] Open`
- **Location**: [GamecubeMain.cpp:449-450, 614-618, 634-643](file:///Users/kbld/WiiSXRX/Gamecube/GamecubeMain.cpp#L449-L450) (`Gamecube/GamecubeMain.cpp`) — `handleConfigPair / setOption / main`
- **Details**: In handleConfigPair(), the loop `while(*vs != ' ' && *vs != '\t' && *vs != ':' && *vs != '=') ++vs;` never checks for NUL (`*vs != '\0'`) and then unconditionally executes `*(vs++) = 0;`. Similarly, setOption() executes `while(*++p != '"'); *p = 0;` without checking for NUL if a quoted string is unterminated or truncated at 255 bytes by `fgets(line, 256, f)` in readConfig(). On Wii, main() calls loadSettings(argc, argv) which passes every argv[1..argc-1] (including Autoboot ROM path/filename arguments with no spaces/colons/equals) directly to handleConfigPair(), deterministically walking past argv strings and zeroing arbitrary memory. Additionally, main() lines 449-450 use `strncpy(AutobootPath, argv[1], sizeof(AutobootPath))` and `strncpy(AutobootROM, argv[2], sizeof(AutobootROM))` without guaranteeing NUL termination.
- **Impact**: Guaranteed out-of-bounds read and 1-byte NUL write corruption on every Autoboot launch with a delimiter-free filename, and stack buffer overflow/corruption on any blank line, delimiter-less line, or unterminated/long quoted string in settingsRX.cfg.
- **Suggested Fix**: Check `*vs != '\0'` in both loops of handleConfigPair() and return early if no delimiter is found before NUL; check `*p != '\0'` in setOption() and reject unterminated quotes; explicitly set `AutobootPath[sizeof(AutobootPath) - 1] = '\0'` and `AutobootROM[sizeof(AutobootROM) - 1] = '\0'` after strncpy (or use snprintf), and skip Autoboot positional arguments when parsing config pairs from argv.

### BUG-172 — `[CRITICAL]` `[memory-safety]` NULL function pointer dereference when rumbling an unassigned/disconnected pad

- **Status**: `[ ] Open`
- **Location**: [PadSSSPSX.c:158-168](file:///Users/kbld/WiiSXRX/Gamecube/PadSSSPSX.c#L158-L168) (`Gamecube/PadSSSPSX.c`) — `UpdateState`
- **Details**: In UpdateState(), lines 161 and 167 invoke `DO_CONTROL(pad, rumble, global.padVibF[pad][0])` and `DO_CONTROL(pad, rumble, global.padVibF[pad][1])` without verifying `virtualControllers[pad].inUse` or `virtualControllers[pad].control != NULL` (unlike line 130 which guards `DO_CONTROL(Control, GetKeys, ...)`). When a port is unassigned or disconnected, unassign_controller() sets `virtualControllers[pad].control = NULL` and `number = -1`. Additionally, because both PS1 motors map to one physical rumble motor via separate edge-triggered branches, turning off one motor (e.g. small motor transitions 1->0) while the other motor is still active calls `rumble(pad, 0)` and prematurely stops vibration.
- **Impact**: Immediate NULL function pointer dereference crash (DSI exception) on Wii/GC whenever a DualShock-enabled game sends rumble commands to an unassigned port (such as Port 2 in single-player or a disconnected controller), plus cut-off rumble effects in games using both motors simultaneously.
- **Suggested Fix**: Guard rumble calls with `if (virtualControllers[pad].inUse && virtualControllers[pad].control != NULL)` and combine both motors into a single rumble state `int active = (vib0 || vib1);` updating the physical motor only when `active` changes.

### BUG-173 — `[HIGH]` `[memory-safety]` Out-of-bounds .bss write (+5900 bytes) in DEBUG_print() NUL termination

- **Status**: `[ ] Open`
- **Location**: [DEBUG.c:101-106](file:///Users/kbld/WiiSXRX/Gamecube/DEBUG.c#L101-L106) (`Gamecube/DEBUG.c`) — `DEBUG_print`
- **Details**: In `DEBUG_print()` at line 104, `memset(text[DEBUG_TEXT_WIDTH-1], 0, 1);` indexes the 2D array `char text[DEBUG_TEXT_HEIGHT][DEBUG_TEXT_WIDTH]` (`text[40][100]`) with row index `99` (`DEBUG_TEXT_WIDTH - 1`) instead of `text[pos][DEBUG_TEXT_WIDTH - 1] = '\0';`. Because each row is 100 bytes, `text[99]` points 5,900 bytes past the end of `text` in `.bss`, and `text[pos]` is left unterminated when `strlen(string) >= DEBUG_TEXT_WIDTH`.
- **Impact**: Whenever `SHOW_DEBUG` is enabled, every `DEBUG_print()` call corrupts a byte 5,900 bytes past `text` in `.bss` (overwriting unrelated global state) and leaves long debug strings without a NUL terminator.
- **Suggested Fix**: Replace `memset(text[DEBUG_TEXT_WIDTH-1],0,1);` with `text[pos][DEBUG_TEXT_WIDTH - 1] = '\0';` and bounds-check `pos >= 0 && pos < DEBUG_TEXT_HEIGHT`.

### BUG-174 — `[HIGH]` `[logic-bug]` control_info_init() and Autoboot run before PAD/WPAD/WUPC/WiiDRC initialization and settings load

- **Status**: `[ ] Open`
- **Location**: [GamecubeMain.cpp:472-504](file:///Users/kbld/WiiSXRX/Gamecube/GamecubeMain.cpp#L472-L504) (`Gamecube/GamecubeMain.cpp`) — `main`
- **Details**: In `main()`, `control_info_init()` is called at line 472 BEFORE `PAD_Init()`, `WUPC_Init()`, `WiiDRC_Init()`, or `WPAD_Init()` have ever been called (those are lazily initialized inside `menu::Input::Input()` when `Gui::draw()` runs during `menu->isRunning()`). Immediately afterward, `loadSettings(argc, argv)` at line 474 overwrites `padType[]` and `padAssign[]` from defaults/config anyway. When `Autoboot` is true, `menu->Autoboot()` at line 500 also starts emulation before `menu->isRunning()` has initialized the input subsystems.
- **Impact**: Startup controller auto-detection polls uninitialized libogc/WUPC/WiiDRC input subsystems and its results are immediately discarded by `loadSettings()`; Autoboot launches games before WPAD/WUPC/WiiDRC/PAD are initialized.
- **Suggested Fix**: Initialize PAD/WPAD/WUPC/WiiDRC explicitly in `main()` before `loadSettings()` and `control_info_init()`, and run `control_info_init()` after `loadSettings()` so configured controller types/assignments are respected.

### BUG-175 — `[HIGH]` `[emulation-accuracy]` Mid-game disc swap calls LoadCdrom(), corrupting CPU state instead of signaling lid open/close

- **Status**: `[ ] Open`
- **Location**: [GamecubeMain.cpp:515-530](file:///Users/kbld/WiiSXRX/Gamecube/GamecubeMain.cpp#L515-L530) (`Gamecube/GamecubeMain.cpp`) — `loadISOSwap`
- **Details**: `loadISOSwap()` overwrites `isoFile` before verifying `CDR_open()` succeeded, never triggers a PS1 CD lid-open/close event (`cdOpenCase` / CDROM status change), and calls `LoadCdrom()` (line 528) mid-game. Under HLE, `LoadCdrom()` overwrites guest RAM with the new disc's boot executable and resets `psxRegs.pc`; under BIOS (`!LoadCdBios`), it corrupts `psxRegs.pc = psxRegs.GPR.n.ra`.
- **Impact**: Multi-disc swapping crashes or resets running games instead of seamlessly presenting the new disc to the running game's disc-swap prompt, and a failed `CDR_open()` leaves `isoFile` pointing to the unreadable disc.
- **Suggested Fix**: Close the previous CD image (`CDR_close()`), swap `isoFile` (restoring the previous descriptor if `CDR_open()` fails), do not call `LoadCdrom()` during a mid-game swap, and instead trigger the CD-ROM lid-open/lid-close state transition (`cdOpenCase`) so the running game detects the disc change naturally.

### BUG-176 — `[HIGH]` `[memory-safety]` Unreserved hardcoded MEM2 layout overlaps libogc Arena 2 while MALLOC_MEM2=0 starves MEM1 heap

- **Status**: `[ ] Open`
- **Location**: [MEM2.h:12-35](file:///Users/kbld/WiiSXRX/Gamecube/MEM2.h#L12-L35) (`Gamecube/MEM2.h`) — `MEM2_LO / MCD1_LO / MCD2_LO / FONT_LO / MALLOC_MEM2`
- **Details**: MEM2.h hardcodes raw MEM2 pointers starting at `MEM2_LO = 0x90080000` (`MCD1_LO` 0x90080000..0x9009FFFF, `MCD2_LO` 0x900A0000..0x900BFFFF, `FONT_LO` 0x900C0000..0x900FFFFF, `FONTWORK_LO` 0x90100000..0x9011FFFF) used directly by sio.c (`Mcd1Data`/`Mcd2Data`) and IPLFont.cpp (`fontFont`), yet WiiSXRX never calls `SYS_SetArena2Lo()` (nor reserves the range via `__myArena2Lo`) to exclude `0x90080000..0x90120000` from libogc's Arena 2 (`__Arena2Lo = 0x90002000` in WiiSXRX.elf.map). Meanwhile, GamecubeMain.cpp:57 overrides libogc's weak `MALLOC_MEM2` to `0`, confining all malloc/new allocations to MEM1 Arena 1 where only ~3.59 MB (`0x817feff0 - 0x81468a20`) remains before allocating two XFBs (~1.2-1.35 MB), 256 KB GX FIFO, GUI, SPU buffers, libfat, zlib, and cdrmooby28.
- **Impact**: Any libogc/loader/driver allocation from Arena 2 Lo (or a loader providing a higher Arena2Lo) directly overlaps and corrupts PS1 memory cards and the UI font texture. Conversely, `MALLOC_MEM2 = 0` leaves <2 MB of MEM1 heap, causing OOM crashes under heavy games/CD images, and enabling `MALLOC_MEM2 = 1` without reserving Arena2Lo immediately causes `_sbrk_r` to allocate through `0x90080000` and corrupt memory cards.
- **Suggested Fix**: Replace hardcoded MEM2 addresses with `SYS_AllocArena2MemLo()` allocations (or call `SYS_SetArena2Lo(FONTWORK_HI)` at early startup after checking `SYS_GetArena2Lo() <= MEM2_LO`) so libogc's Arena 2 allocator cannot collide with memory card/font buffers, and then allow `MALLOC_MEM2 = 1` (or dedicated MEM2 heap) to avoid MEM1 exhaustion.

### BUG-177 — `[HIGH]` `[memory-safety]` Out-of-bounds indexing of padType[2] using physical port number (-1..3)

- **Status**: `[ ] Open`
- **Location**: [PadSSSPSX.c:110-124](file:///Users/kbld/WiiSXRX/Gamecube/PadSSSPSX.c#L110-L124) (`Gamecube/PadSSSPSX.c`) — `UpdateState / PAD__readPort1 / PAD__readPort2`
- **Details**: `padType` is declared as `char padType[2]` (indexed by virtual PS1 port `0..1`), NOT physical controller port (`-1` when unassigned, `0..3` when assigned). UpdateState() line 110 checks `if (padType[virtualControllers[Control].number] == PADTYPE_WII)` instead of `padType[Control]`. The exact same bug exists in PadWiiSX.c at lines 70 and 113 (`PAD__readPort1` and `PAD__readPort2`). When a virtual port is unassigned (e.g. Port 2 in single-player), `number == -1` reads `padType[-1]` (`padAutoAssign`); when physical controller 3 or 4 (`number` 2 or 3) is assigned, it reads `padType[2]` / `padType[3]` (`padAssign[0..1]`). If that stale byte equals `PADTYPE_WII` (2), it also indexes `controller_*.available[number]` with `-1`.
- **Impact**: Out-of-bounds global array reads on virtually every single-player frame (`padType[-1]`) and whenever physical Wiimote/GC ports 3 or 4 are used (`padType[2..3]`), causing broken Classic/Nunchuk hot-swap detection or spurious controller reassignments.
- **Suggested Fix**: First check `if (virtualControllers[Control].inUse && virtualControllers[Control].number >= 0 && virtualControllers[Control].number < 4)` and index `padType` by the virtual port `padType[Control]` (in both PadSSSPSX.c:110 and PadWiiSX.c:70,113).

### BUG-178 — `[HIGH]` `[emulation-accuracy]` DualShock mode reset overwrites cmd 0x44/rumble state and unvalidated mode causes OOB read in padID[]

- **Status**: `[ ] Open`
- **Location**: [PadSSSPSX.c:90-98, 127-128, 347-352](file:///Users/kbld/WiiSXRX/Gamecube/PadSSSPSX.c#L90-L98) (`Gamecube/PadSSSPSX.c`) — `PADsetMode / UpdateState / SSS_PADpoll`
- **Details**: In UpdateState() lines 127-128, `if (global.padMode1[pad] != controllerType) PADsetMode(pad, controllerType == CONTROLLERTYPE_ANALOG ? 1 : 0);` runs on every 0x42 poll. Whenever a game switches controller mode via DualShock command 0x44 (line 349), UpdateState immediately reverts it on the next poll and calls PADsetMode(), which zeroes `padVib0`, `padVib1`, and `padVibF` (killing rumble mapping). Furthermore, if `controllerType == CONTROLLERTYPE_LIGHTGUN` (2), `padMode1` (0 or 1) is never equal to 2, so PADsetMode() fires on every poll. Separately, in SSS_PADpoll() cmd 0x44 line 349, `PADsetMode(pad, value)` passes the raw PS1 byte `value` directly into `padID[global.padMode2[pad] * 2 + mode]` (line 97) where `padID` has only 4 elements; any `value > 1` causes an OOB read of `padID[]` and if the read byte has low nibble > 9, line 277 sets `cmdLen = 2 + 2*(padID & 0x0f)` > 20, reading past `buf.b8[20]`.
- **Impact**: Breaks game-controlled Digital/Analog switching and wipes DualShock vibration mappings in games that issue cmd 0x44, and allows out-of-bounds reads of `padID[4]` (and potentially `buf.b8[20]`) if a game sends a non-boolean mode byte in cmd 0x44.
- **Suggested Fix**: Only force-reset pad mode from `controllerType` when the user actually changes the menu setting (track `lastControllerType` instead of comparing against `global.padMode1[pad]`), clamp `mode = value ? 1 : 0` inside `PADsetMode()`, and bound `global.cmdLen` to `sizeof(buf.b8)`.

### BUG-179 — `[HIGH]` `[logic-bug]` WUPC right-stick digital X-axis reads xAxisL instead of xAxisR

- **Status**: `[ ] Open`
- **Location**: [controller-WUPC.c:116-124](file:///Users/kbld/WiiSXRX/Gamecube/gc_input/controller-WUPC.c#L116-L124) (`Gamecube/gc_input/controller-WUPC.c`) — `getButtons`
- **Details**: In `controller-WUPC.c` lines 121-122, `getButtons()` tests `data->xAxisL < -256` and `data->xAxisL > 256` instead of `data->xAxisR` when setting the `R_STICK_L` and `R_STICK_R` virtual button bits.
- **Impact**: On Wii U Pro Controller, any digital PS1 button mapped to `RS-Left` or `RS-Right` is triggered by moving the left analog stick horizontally, while moving the right stick horizontally does nothing.
- **Suggested Fix**: Change lines 121-122 from `data->xAxisL` to `data->xAxisR`.

### BUG-180 — `[HIGH]` `[logic-bug]` Shared wpadNeedScan flag starves Player 2 when mixing Wii input backends

- **Status**: `[ ] Open`
- **Location**: [controller-WUPC.c:136-139](file:///Users/kbld/WiiSXRX/Gamecube/gc_input/controller-WUPC.c#L136-L139) (`Gamecube/gc_input/controller-WUPC.c`) — `_GetKeys`
- **Details**: All four Wii input drivers (`controller-WUPC.c:138`, `controller-WiiDRC.c:145`, `controller-Classic.c:159`, and `controller-WiimoteNunchuk.c:106`) share the single global `wpadNeedScan` flag (set once per VBlank in `ScanPADSandReset()`), but each driver scans ONLY its own backend (`WUPC_UpdateButtonStats()`, `WiiDRC_ScanPads()`, or `WPAD_ScanPads()`) and immediately clears `wpadNeedScan = 0`.
- **Impact**: In 2-player games using mixed Wii controller backends (e.g. Wii U GamePad or WUPC on Port 1 with a Classic Controller or Wiimote+Nunchuk on Port 2, or vice versa), Port 1 clears `wpadNeedScan` every frame before Port 2 is polled, so Port 2's backend is never scanned and Player 2 is completely unresponsive.
- **Suggested Fix**: Use separate scan flags (`wpadNeedScan`, `wupcNeedScan`, `wiidrcNeedScan`) set in `ScanPADSandReset()`, or call all three scan functions (`WPAD_ScanPads()`, `WUPC_UpdateButtonStats()`, `WiiDRC_ScanPads()`) together in one shared helper when `wpadNeedScan` is set.

### BUG-181 — `[HIGH]` `[undefined-behavior]` Negative float-to-unsigned UB and broken sign in WUPC/WiiDRC analog stick conversion

- **Status**: `[ ] Open`
- **Location**: [controller-WUPC.c:9-27, 177-181](file:///Users/kbld/WiiSXRX/Gamecube/gc_input/controller-WUPC.c#L9-L27) (`Gamecube/gc_input/controller-WUPC.c`) — `convertToPSRange / _GetKeys`
- **Details**: In both `controller-WUPC.c:9-27` and `controller-WiiDRC.c:10-35`, `convertToPSRange()` computes `result = (converted * 128.0f) - 128.0f` when `converted < 0.0f` (instead of `+ 128.0f`), producing negative floats in `[-256.0f, -128.0f)`, and returns `result` as `unsigned int`. Converting a negative floating-point value to an unsigned integer is undefined behavior in C (C11 §6.3.1.4p1), and under GCC 15 `-Ofast` on PPC it either saturates to `0` (`fctiwz` clamps negative floats to 0 or wraps unpredictably depending on codegen) rather than mapping `[-1, 0)` to `[0, 128)`. In addition, the positive branch `(converted * 127.0f) + 127.0f` centers neutral at `127` instead of `128` and caps max at `254` instead of `255`. Both drivers (`controller-WUPC.c:177-181`, `controller-WiiDRC.c:184-188`) also ignore `config->analogL`, `config->analogR`, `config->invertedYL`, and `config->invertedYR`.
- **Impact**: All left/up (negative) analog stick deflections on Wii U Pro Controller and Wii U GamePad invoke float-to-unsigned UB and produce broken/clamped PS1 stick coordinates, neutral drifts at 127, and user analog stick swap/Y-invert settings have no effect.
- **Suggested Fix**: Compute `int result = (int)roundf(converted * 127.5f + 127.5f);` (or `converted < 0.0f ? (int)(converted * 128.0f + 128.0f) : (int)(converted * 127.0f + 128.0f)`), clamp to `[0, 255]`, and return `(unsigned int)result`. Honor `config->analogL`, `config->analogR`, `config->invertedYL`, and `config->invertedYR` in both `controller-WUPC.c` and `controller-WiiDRC.c`.

### BUG-182 — `[HIGH]` `[logic-bug]` Unbraced multi-statement CheckErr macro in LoadSym and slot-0 NULL collision in SysLoadLibrary

- **Status**: `[ ] Open`
- **Location**: [plugins.c:26-32](file:///Users/kbld/WiiSXRX/Gamecube/plugins.c#L26-L32) (`Gamecube/plugins.c`) — `CheckErr / LoadSym / SysLoadLibrary`
- **Details**: The `CheckErr(func)` macro at `Gamecube/plugins.c:26-28` expands to two statements without `do { ... } while (0)`: `err = SysLibError(); if (err != NULL) { ... return -1; }`. In `LoadSym()` (line 31), `if (checkerr == 1) CheckErr(name);` only guards `err = SysLibError();`, leaving `if (err != NULL) { ... return -1; }` to execute unconditionally for `checkerr == 0` and `checkerr == 2` using stale `err` (triggering GCC `-Wmisleading-indentation`). Furthermore, `CheckErr` relies solely on `SysLibError()` (which always returns `NULL` at `GamecubeMain.cpp:774`) rather than checking `dest == NULL`, so missing required symbols silently leave NULL function pointers. In addition, `SysLoadLibrary()` (`GamecubeMain.cpp:743-750`) returns `(void*)i`, so any plugin placed in slot 0 returns `NULL` and is treated as load failure.
- **Impact**: Misleading control flow in every `LoadSym` expansion, silent acceptance of unresolved required plugin symbols (causing NULL-call crashes when invoked), and broken plugin loading if `PLUGIN_SLOT_0` is ever populated.
- **Suggested Fix**: Wrap `CheckErr(func)` in `do { ... } while (0)`, check `if (dest == NULL)` in `LoadSym` when `checkerr == 1`, and return `&plugins[i]` (or `(void*)(uintptr_t)(i + 1)`) from `SysLoadLibrary()` with matching decoding in `SysLoadSym()`.

### BUG-183 — `[MEDIUM]` `[concurrency]` Non-volatile ISR-shared control flags and MMIO read under -Ofast -flto

- **Status**: `[ ] Open`
- **Location**: [GamecubeMain.cpp:106-108, 131, 329-343](file:///Users/kbld/WiiSXRX/Gamecube/GamecubeMain.cpp#L106-L108) (`Gamecube/GamecubeMain.cpp`) — `ScanPADSandReset / ShutdownWii`
- **Details**: `padNeedScan`, `wpadNeedScan`, `shutdown`, and `stop` (`GamecubeMain.cpp:106-108, 131`) are plain non-`volatile` globals written from interrupt/callback context (`ScanPADSandReset()` registered via `VIDEO_SetPostRetraceCallback`, and `ShutdownWii()` registered via `SYS_SetPowerCallback`/`WPAD_SetPowerButtonCallback`) and polled in loops such as `while(!stop)` across translation units compiled with `-Ofast -flto`. Additionally, `ScanPADSandReset()` line 333 reads hardware register `0xCC003000` through a non-`volatile` pointer `*(u32*)0xCC003000`.
- **Impact**: Under GCC 15 `-Ofast -flto`, the compiler is permitted to hoist or cache reads of `stop`, `shutdown`, `padNeedScan`, and `wpadNeedScan` in registers, causing missed VBlank controller rescans, ignored Reset/Power button presses, or infinite loops.
- **Suggested Fix**: Declare `padNeedScan`, `wpadNeedScan`, `shutdown`, and `stop` as `volatile` (both definitions and `extern` declarations) and read the PI_INTSR register via `*(volatile u32*)0xCC003000`.

### BUG-184 — `[MEDIUM]` `[logic-bug]` autoSaveLoaded initialized to NATIVESAVEDEVICE_SD (0) instead of NATIVESAVEDEVICE_NONE (-1)

- **Status**: `[ ] Open`
- **Location**: [GamecubeMain.cpp:112, 561-605](file:///Users/kbld/WiiSXRX/Gamecube/GamecubeMain.cpp#L112) (`Gamecube/GamecubeMain.cpp`) — `autoSaveLoaded / loadISO`
- **Details**: `autoSaveLoaded` is declared at `Gamecube/GamecubeMain.cpp:112` as `signed char autoSaveLoaded = 0;`, which equals `NATIVESAVEDEVICE_SD` (`0`) rather than `NATIVESAVEDEVICE_NONE` (`-1`). In `loadISO()` lines 561-605, `autoSaveLoaded` is never reset to `NATIVESAVEDEVICE_NONE` before attempting to load memory cards and is only overwritten if `autoSave == AUTOSAVE_ENABLE` and `result != 0`.
- **Impact**: When AutoSave is disabled or when no memory card save exists on SD/USB/Card, the UI (`FileBrowserFrame.cpp:510-516`) falsely reports that a save was found and loaded from the SD card (or from a previously loaded ISO's device).
- **Suggested Fix**: Initialize `signed char autoSaveLoaded = NATIVESAVEDEVICE_NONE;` and reset `autoSaveLoaded = NATIVESAVEDEVICE_NONE;` at the start of `loadISO()`.

### BUG-185 — `[MEDIUM]` `[resource-leak]` Plugin/BIOS/log resource leaks and wrong close ordering in SysInit/SysClose/loadISO/ClosePlugins

- **Status**: `[ ] Open`
- **Location**: [GamecubeMain.cpp:536-548, 670-722](file:///Users/kbld/WiiSXRX/Gamecube/GamecubeMain.cpp#L536-L548) (`Gamecube/GamecubeMain.cpp`) — `loadISO / SysInit / SysClose / ClosePlugins`
- **Details**: Multiple plugin/system lifecycle error-handling and cleanup bugs across `GamecubeMain.cpp` and `Plugin.c`: (1) `SysInit()` (lines 676-679) ignores return values of `psxInit()` and `LoadPlugins()` and, when `OpenPlugins() < 0`, returns `-1` without closing already-opened plugins, calling `ReleasePlugins()`, `psxShutdown()`, or closing `emuLog`; (2) `SysInit()` (line 691) does not check `memalign` for NULL and `SysClose()` (lines 713-722) never frees `biosFile` and does not set `emuLog = NULL` after `fclose(emuLog)` (causing double-close or use-after-close); (3) `loadISO()` (lines 537-545) zeroes/overwrites `isoFile`/`cddaFile`/`subFile` BEFORE calling `SysClose()`; (4) `ClosePlugins()` (`Gamecube/Plugin.c:258-275`) returns immediately on the first plugin close failure without closing the remaining open plugins.
- **Impact**: Resource/memory leaks (leaked `biosFile`, open plugin handles, and `emuLog` FILE*), use-after-close if `SysPrintf` runs after `SysClose()`, and partial shutdown if a game fails to open or switch ISOs.
- **Suggested Fix**: Call `SysClose()` before modifying `isoFile` in `loadISO()`, check `psxInit()`/`LoadPlugins()`/`memalign()` in `SysInit()` with full unwind on error, free and NULL `biosFile` and NULL `emuLog` in `SysClose()`, and in `Plugin.c:ClosePlugins()` log errors but continue closing all remaining plugins.

### BUG-186 — `[MEDIUM]` `[emulation-accuracy]` pad_initialized never set in SSS_PADopen and unknown commands fall through to stale response buffer

- **Status**: `[ ] Open`
- **Location**: [PadSSSPSX.c:171-192, 260-331, 398-400](file:///Users/kbld/WiiSXRX/Gamecube/PadSSSPSX.c#L171-L192) (`Gamecube/PadSSSPSX.c`) — `SSS_PADopen / SSS_PADpoll`
- **Details**: In `PadSSSPSX.c`, `SSS_PADopen()` (lines 171-184) checks `if (!pad_initialized)` and initializes `global`, `lastport1`, and `lastport2`, but never sets `pad_initialized = 1`, so every `SSS_PADopen` call (including PAD2_open right after PAD1_open) re-zeroes all state—leaving `lastport1`/`lastport2` analog axes at `0` instead of neutral `128` until the first 0x42 poll. Additionally, in `SSS_PADpoll()` (lines 260-331, 398-400), if an unrecognized command byte arrives at `cur == 0`, execution falls through `switch (value)` without updating `global.cmdLen` or `buf`, and line 400 returns stale `buf.b8[1]` from the previous command while advancing `global.curByte` to `2`.
- **Impact**: Opening PAD2 resets PAD1's initialization state, initial `0x43` queries before `0x42` report `(0,0)` analog sticks instead of centered `(128,128)`, and games probing unsupported DualShock command bytes receive stale response bytes instead of `0xFF`/idle.
- **Suggested Fix**: Set `pad_initialized = 1;` at the end of `SSS_PADopen()` initialization, initialize `lastport1`/`lastport2` joystick fields to `128` and `buttonStatus` to `0xFFFF`, and add a `default:` case in `SSS_PADpoll()` at `cur == 0` that sets `global.cmdLen = 0` and returns `0xFF`.

### BUG-187 — `[MEDIUM]` `[memory-safety]` Buffer overflow, double-free, CUE parse corruption, and unsigned-char bugs in PlugCD

- **Status**: `[ ] Open`
- **Location**: [PlugCD.c:59-65, 203, 280-283, 318-321, 363-366](file:///Users/kbld/WiiSXRX/Gamecube/PlugCD.c#L59-L65) (`Gamecube/PlugCD.c`) — `openCue / readit / CDR__close / getTN / sub / normalizeTime`
- **Details**: The compiled-in alternate CDR plugin (`Gamecube/PlugCD.c` / `Gamecube/PlugCD.h`) has multiple bugs: (1) `openCue()` line 203 writes `track_start[2] = track_start[4] = 0;` instead of `track_start[5] = 0;` on `"mm:ss:ff"`, truncating the second digit of seconds and breaking CUE track times; (2) `readit()` lines 318-319 check `if (CD.sector + BUFFER_SIZE > isoFile.size)` and read `isoFile.size - CD.sector` bytes into `CD.buffer` without checking `CD.sector >= isoFile.size`, causing unsigned underflow and massive buffer overflow on seeks past EOF; (3) `CDR__close()` lines 364-365 `free(CD.tl)` without setting `CD.tl = NULL` (double-free on second close); (4) on PowerPC where `char` is unsigned, `PlugCD.h:74,80` `(char)a[2] < 0` / `(char)a[1] < 0` and `PlugCD.c:59-62,280` `char getNumTracks()` compared against `-1` are always false (and line 60 dereferences `CD.tl[0]` before the check); (5) `PlugCD.h:89,94` `normalizeTime` uses `> 75` / `> 60` instead of `>= 75` / `>= 60`.
- **Impact**: Although `MOOBY28_CDR_PLUGIN` is currently the active slot in `GamecubePlugins.h`, `PlugCD.c` is still compiled and linked; enabling `CDR_PLUGIN` causes corrupted CUE track offsets, double-free on close, broken MSF subtraction on PPC, and heap/BSS overflow on reads past EOF.
- **Suggested Fix**: Fix `track_start[5] = 0`, guard `CD.sector >= isoFile.size` before reading, set `CD.tl = NULL` after `free(CD.tl)`, use `signed char` in `PlugCD.h:sub` and `int` for `getNumTracks()`, and change `normalizeTime` comparisons to `>= 75` and `>= 60`.

### BUG-188 — `[MEDIUM]` `[memory-safety]` Unchecked fread and signed modulo produce negative OOB button pointers in load_configurations()

- **Status**: `[ ] Open`
- **Location**: [PlugPAD.c:166-183](file:///Users/kbld/WiiSXRX/Gamecube/PlugPAD.c#L166-L183) (`Gamecube/PlugPAD.c`) — `load_configurations`
- **Details**: In `load_configurations()`, `fread(actual, 1, 4, f)` (line 172) and `fread(&index, 4, 1, f)` (line 178) ignore return values, and `index` is an uninitialized signed `int`. In `getPointer()`, `list + (index % size)` computes a negative offset before `list[0]` whenever `index < 0` (from a corrupted/hand-edited `.cfg` file or a truncated read leaving negative stack garbage in `index`).
- **Impact**: A truncated or corrupted controller config file stores out-of-bounds `button_tp` pointers in `controller->config_slot[]`, causing out-of-bounds memory reads (and potential crashes) on every controller poll.
- **Suggested Fix**: Check `fread(...) == 4` / `fread(...) == 1` (aborting with `return 0` on short read) and use `unsigned int index = 0;` so `index % (unsigned int)size` is guaranteed in `[0, size - 1]`.

### BUG-189 — `[MEDIUM]` `[logic-bug]` Classic Controller '+ & -' menu combo uses Wiimote masks instead of CLASSIC_CTRL_BUTTON_*

- **Status**: `[ ] Open`
- **Location**: [controller-Classic.c:99-104](file:///Users/kbld/WiiSXRX/Gamecube/gc_input/controller-Classic.c#L99-L104) (`Gamecube/gc_input/controller-Classic.c`) — `menu_combos`
- **Details**: In `controller-Classic.c` line 103, the 4th menu exit combo is defined as `{ 3, WPAD_BUTTON_PLUS|WPAD_BUTTON_MINUS, "+ & -" }`. However, `getButtons()` reads `classic_ctrl_t::btns`, which uses `CLASSIC_CTRL_BUTTON_*` masks. `WPAD_BUTTON_PLUS` (`0x1000`) happens to equal `CLASSIC_CTRL_BUTTON_MINUS`, while `WPAD_BUTTON_MINUS` (`0x0010`) equals `CLASSIC_CTRL_BUTTON_A` (`CLASSIC_CTRL_BUTTON_PLUS` is `0x0400`).
- **Impact**: When the user selects `"+ & -"` as the menu exit combo on Classic Controller, pressing `+` and `-` never opens the menu; instead, pressing `-` and `A` accidentally exits gameplay to the menu.
- **Suggested Fix**: Replace `WPAD_BUTTON_PLUS|WPAD_BUTTON_MINUS` with `CLASSIC_CTRL_BUTTON_PLUS|CLASSIC_CTRL_BUTTON_MINUS`.

### BUG-190 — `[MEDIUM]` `[logic-bug]` Unclamped s8 wraparound and off-by-one +127 offset in Wiimote/Nunchuk analog conversion

- **Status**: `[ ] Open`
- **Location**: [controller-WiimoteNunchuk.c:144-191](file:///Users/kbld/WiiSXRX/Gamecube/gc_input/controller-WiimoteNunchuk.c#L144-L191) (`Gamecube/gc_input/controller-WiimoteNunchuk.c`) — `_GetKeys`
- **Details**: In `controller-WiimoteNunchuk.c:144-191`, `stickX` and `stickY` are `s8` (`-128..127`), but `TILT_AS_ANALOG` assigns `-wpad->orient.pitch` / `wpad->orient.roll` (range ±180°) and `WHEEL_AS_ANALOG` assigns `512 - wpad->accel.y` / `wpad->accel.z - 512` (range ±512) directly into `s8` without scaling or clamping, causing modulo-256 wraparound. Furthermore, lines 164-166 and 188-190 convert `s8` to PS1 `0..255` using `(u8)(stickX + 127)` instead of `+ 128`: when `stickX == -128` (reachable e.g. from `IR_AS_ANALOG` when `sx == 0`), `-128 + 127 = -1` wraps to `(u8)255` (far right instead of far left), and center `0` produces `127` instead of `128`.
- **Impact**: Wiimote Tilt and Wheel analog emulation wrap wildly when tilted/turned past ±127 raw units, IR pointer at the left/top screen edge snaps to the opposite extreme (`255`), and neutral stick rests off-center at `127`.
- **Suggested Fix**: Compute `stickX` and `stickY` as `int`, scale Tilt/Wheel inputs appropriately, clamp to `[-128, 127]`, and add `128` (`(u8)(stickX + 128)`) after clamping `-stickY` as well (since `-(-128)` overflows `s8`).

### BUG-191 — `[MEDIUM]` `[toolchain-compat]` WPAD_DATA_* bitflags passed to WPAD_SetDataFormat() instead of WPAD_FMT_* enum

- **Status**: `[ ] Open`
- **Location**: [controller-WiimoteNunchuk.c:272-281](file:///Users/kbld/WiiSXRX/Gamecube/gc_input/controller-WiimoteNunchuk.c#L272-L281) (`Gamecube/gc_input/controller-WiimoteNunchuk.c`) — `configure / refreshAvailable`
- **Details**: Both `controller-Classic.c:293` (`WPAD_SetDataFormat(i, WPAD_DATA_EXPANSION)`) and `controller-WiimoteNunchuk.c:272-281` (`WPAD_SetDataFormat(Control, analog_fmts[...] | analog_fmts[...])` using `WPAD_DATA_EXPANSION`, `WPAD_DATA_IR`, `WPAD_DATA_ACCEL`, `WPAD_DATA_BUTTONS`) pass `WPAD_DATA_*` data-present bitflags (`1, 2, 4, 8` and OR'd combinations like `12` or `3`) to `WPAD_SetDataFormat()`, which in libogc expects the `WPAD_FMT_*` enum (`WPAD_FMT_BTNS = 0`, `WPAD_FMT_BTNS_ACC = 1`, `WPAD_FMT_BTNS_ACC_IR = 2`).
- **Impact**: `WPAD_SetDataFormat()` receives invalid format numbers (such as `4`, `8`, `12`, `3`), causing libogc to reject or misconfigure Wiimote IR/accelerometer/expansion data reporting in both `controller-WiimoteNunchuk.c` and `controller-Classic.c`.
- **Suggested Fix**: Map required features to the valid `WPAD_FMT_*` enum: use `WPAD_FMT_BTNS_ACC_IR` when IR is selected, `WPAD_FMT_BTNS_ACC` when Tilt/Wheel is selected, and `WPAD_FMT_BTNS` (or `WPAD_FMT_BTNS_ACC_IR`) for Classic/buttons-only in both `controller-WiimoteNunchuk.c:272-281` and `controller-Classic.c:293`.

### BUG-192 — `[MEDIUM]` `[emulation-accuracy]` L3 and R3 bitfields are swapped in _BUTTONS on big-endian PowerPC

- **Status**: `[ ] Open`
- **Location**: [controller.h:56-59](file:///Users/kbld/WiiSXRX/Gamecube/gc_input/controller.h#L56-L59) (`Gamecube/gc_input/controller.h`) — `_BUTTONS`
- **Details**: On big-endian PowerPC, bitfields in `_BUTTONS` (`Gamecube/gc_input/controller.h:41-61`) are laid out MSB-to-LSB: `START_BUTTON` = bit 3 (`0x08`), `L3_BUTTON` = bit 2 (`0x04`), `R3_BUTTON` = bit 1 (`0x02`), `SELECT_BUTTON` = bit 0 (`0x01`). Per the PS1 DualShock hardware specification (Nocash PSX-SPX), bit 1 (`0x02`) is L3 and bit 2 (`0x04`) is R3. Note that `PadSSSPSX.c:142` only byte-swaps the two bytes of `All`, preserving bit positions within the low byte.
- **Impact**: L3 and R3 are inverted for all controllers in every PS1 game that reads DualShock stick-click buttons.
- **Suggested Fix**: Swap the order of `L3_BUTTON` and `R3_BUTTON` in `_BUTTONS` (place `R3_BUTTON` at bit 2 and `L3_BUTTON` at bit 1, right above `SELECT_BUTTON`).

### BUG-193 — `[LOW]` `[logic-bug]` Format-specifier ABI mismatch, undeclared SDPRINT variable, and dead average-clear branch in DEBUG.c

- **Status**: `[ ] Open`
- **Location**: [DEBUG.c:34, 75, 96-98, 127-131](file:///Users/kbld/WiiSXRX/Gamecube/DEBUG.c#L34) (`Gamecube/DEBUG.c`) — `check_heap_space / DEBUG_print / DEBUG_stats`
- **Details**: Several bugs exist in conditional debug/logging code in `Gamecube/DEBUG.c`: (1) line 34 passes `u32` return value of `AESND_GetDSPProcessUsage()` to `sprintf(..., "%f%%", ...)`, mismatching GPR vs FPR varargs ABI on PowerPC (undefined behavior / garbage output); (2) lines 75, 96, and 98 reference undeclared identifier `f` instead of `fdebug` (compile error when `SHOW_DEBUG` and `SDPRINT` are enabled); (3) in `DEBUG_stats()` lines 127-131, `case STAT_TYPE_CLEAR:` (`2`) checks `if (stats_type & STAT_TYPE_AVGE)` (`2 & 1 == 0`), which is always false so `avge_counter[stats_id]` is never reset on clear.
- **Impact**: Garbled DSP usage readout and broken rolling average resets when `SHOW_DEBUG` is enabled, and build failure when `SDPRINT` is enabled.
- **Suggested Fix**: Use `%u%%` (or cast to `double`) in `sprintf` at line 34, replace `f` with `fdebug` at lines 75, 96, and 98, and unconditionally reset `avge_counter[stats_id] = 0;` inside `case STAT_TYPE_CLEAR:`.

### BUG-194 — `[LOW]` `[memory-safety]` Unbounded vsprintf and unchecked emuLog dereference in SysPrintf()

- **Status**: `[ ] Open`
- **Location**: [GamecubeMain.cpp:724-741](file:///Users/kbld/WiiSXRX/Gamecube/GamecubeMain.cpp#L724-L741) (`Gamecube/GamecubeMain.cpp`) — `SysPrintf`
- **Details**: In `SysPrintf()` (`Gamecube/GamecubeMain.cpp:724-741`), when `PRINTGECKO` is enabled, `vsprintf(msg, fmt, list)` formats into a fixed 512-byte stack buffer with no length check, and when any `*_LOG` macro is also enabled, line 738 calls `fprintf(emuLog, "%s", msg)` without checking `emuLog != NULL` (despite `SysPrintf` being callable before `SysInit()` or after `SysClose()`, which also fails to NULL `emuLog`).
- **Impact**: Stack buffer overflow on formatted log messages >= 512 bytes and NULL/dangling `FILE*` dereference crash in debug/logging builds.
- **Suggested Fix**: Use `vsnprintf(msg, sizeof(msg), fmt, list);` and guard line 738 with `if (emuLog != NULL) fprintf(emuLog, "%s", msg);` while setting `emuLog = NULL` after `fclose(emuLog)` in `SysClose()`.

### BUG-195 — `[LOW]` `[toolchain-compat]` SPU plugin function signature mismatches under LTO and missing <stdio.h> in profile.c

- **Status**: `[ ] Open`
- **Location**: [GamecubePlugins.h:106, 383-384, 424-429](file:///Users/kbld/WiiSXRX/Gamecube/GamecubePlugins.h#L106) (`Gamecube/GamecubePlugins.h`) — `FRAN_SPU_test / SPU_PEOPS_PLUGIN / FRANSPU_PLUGIN / refresh_stat`
- **Details**: In `Gamecube/GamecubePlugins.h:106`, `FRAN_SPU_test` is prototyped as `void FRAN_SPU_test();` while `franspu/franspu.c` defines it returning `long`, and in `SPU_PEOPS_PLUGIN` (lines 383-384) and `FRANSPU_PLUGIN` (lines 424-425) the `SPUconfigure` symbol (invoked as `long (*)(void)`) is mapped via `(void*)` cast to `PEOPS_SPUsetConfigFile(char*)` / `FRAN_SPU_setConfigFile(char*)` (`void(*)(char*)`). Separately, `Gamecube/profile.c` calls `sprintf()` at lines 60-82 without `#include <stdio.h>`, which is a hard error in GCC 15 `-std=gnu11` (`-Wimplicit-function-declaration`) when `-DPROFILE` is enabled.
- **Impact**: LTO ODR/type mismatch warnings and UB if `SPUconfigure` or `SPUtest` is invoked via the plugin table, and build failure if `-DPROFILE` is enabled under devkitPPC GCC 15.
- **Suggested Fix**: Fix `long FRAN_SPU_test(void);`, map `SPUconfigure` to a `long (*)(void)` configure function (or omit it so `SPU__configure` fallback is used), and add `#include <stdio.h>` to `Gamecube/profile.c`.

---

## 9. File Browsers, DVD Driver & Wii Utils

**Files reviewed (16)** · **Bugs: 26** (Critical: 3, High: 12, Medium: 7, Low: 4)

### BUG-196 — `[CRITICAL]` `[memory-safety]` Wrong CARD_Open error check uses uninitialized CardFile and unchecked buffer bounds in fileBrowser_CARD_readFile()

- **Status**: `[ ] Open`
- **Location**: [fileBrowser-CARD.c:81-106](file:///Users/kbld/WiiSXRX/Gamecube/fileBrowser/fileBrowser-CARD.c#L81-L106) (`Gamecube/fileBrowser/fileBrowser-CARD.c`) — `fileBrowser_CARD_readFile`
- **Details**: Line 87 checks `if (CARD_Open(slot, (const char*)file->name, &CardFile) != CARD_ERROR_NOFILE)` instead of `== CARD_ERROR_READY`. On any other error (such as `CARD_ERROR_NOCARD` when no GameCube memory card is inserted, `CARD_ERROR_WRONGDEVICE`, `CARD_ERROR_BROKEN`, or `CARD_ERROR_BUSY`), execution enters the branch with an uninitialized `card_file CardFile` on the stack, passing uninitialized `CardFile.len` to `memalign(32, CardFile.len)` (line 89) and `CARD_Read()` (line 91). Furthermore, `tbuffer` is not checked for NULL before `CARD_Read`/`memcpy`, `CardFile.len` is not verified to be `>= 0x40 + sizeof(CARDIcon) + length` before `memcpy(buffer, tbuffer + 0x40 + sizeof(CARDIcon), length)` (line 93), and `file->offset` is ignored when copying.
- **Impact**: Immediate crash, wild allocation, or out-of-bounds memory read/corruption whenever reading a save from a missing, unmounted, or corrupted GameCube memory card slot, or from a file smaller than expected.
- **Suggested Fix**: Check `if (CARD_Open(slot, (const char*)file->name, &CardFile) == CARD_ERROR_READY)`. Verify `CardFile.len >= 0x40 + sizeof(CARDIcon) + file->offset + length` and `tbuffer != NULL`, copy from `tbuffer + 0x40 + sizeof(CARDIcon) + file->offset`, and call `CARD_Close(&CardFile)` on all exit paths.

### BUG-197 — `[CRITICAL]` `[memory-safety]` Negative memcpy length and unaligned loop in gc_dvd read_safe()

- **Status**: `[ ] Open`
- **Location**: [gc_dvd.c:276-306](file:///Users/kbld/WiiSXRX/Gamecube/gc_dvd.c#L276-L306) (`Gamecube/gc_dvd.c`) — `read_safe`
- **Details**: In read_safe(), when offset is not 2048-byte aligned, line 284 computes `int amount_to_copy = len > 2048-alignment ? 2048-alignment : len-alignment;` instead of using `len` in the false branch. Whenever an unaligned read has `len < alignment` (which occurs routinely for PS1 2352-byte sectors, 96-byte subchannel reads, and small 4-16 byte reads), `amount_to_copy` becomes negative and is passed as `size_t` (~4 GiB) to `memcpy(dst, sector_buffer + alignment, amount_to_copy)` at line 286. Whenever `alignment <= len <= 2048 - alignment`, it copies `alignment` too few bytes, leaving `offset` unaligned for the subsequent `while (len)` loop which then passes an unaligned offset to `DVD_LowRead64()`. Additionally, `sector_buffer = memalign(32, 2048)` at line 279 is not checked for NULL, and line 295 uses `while (len)` instead of `while (len > 0)`.
- **Impact**: Immediate catastrophic heap/RAM corruption and crash (DSI exception) on any small unaligned DVD read, and silently corrupted sector reads on medium unaligned DVD reads.
- **Suggested Fix**: Check `if (!sector_buffer) return -1;` and `if (len <= 0) return 0;`. Change line 284 to `int amount_to_copy = len > (2048 - alignment) ? (2048 - alignment) : len;` and change line 295 to `while (len > 0)`.

### BUG-198 — `[CRITICAL]` `[concurrency]` Missing LWP_MutexUnlock in USB2Storage_Open() causes guaranteed deadlock

- **Status**: `[ ] Open`
- **Location**: [usb2storage.c:152-189](file:///Users/kbld/WiiSXRX/Gamecube/utils/usb2storage.c#L152-L189) (`Gamecube/utils/usb2storage.c`) — `USB2Storage_Open`
- **Details**: USB2Storage_Open() acquires the non-recursive mutex `usb2_mutex` (initialized with `LWP_MutexInit(&usb2_mutex, false)` at line 117) via `LWP_MutexLock(usb2_mutex)` at line 152, but only unlocks it if `iosAlloc()` returns NULL (line 159). Both the `if (__usb2fd <= 0) return -1;` early return at lines 168-169 and the normal `return ret;` at line 188 return while still holding `usb2_mutex`.
- **Impact**: 100% guaranteed deadlock on the very next call to `__usb2storage_IsInserted()`, `__usb2storage_ReadSectors()`, or `__usb2storage_WriteSectors()` whenever USB2 storage is used.
- **Suggested Fix**: Call `LWP_MutexUnlock(usb2_mutex);` on every exit path after line 152 (before returning at line 169 and before returning at line 188).

### BUG-199 — `[HIGH]` `[memory-safety]` Uninitialized SectorSize division-by-zero, unchecked memalign, and comment overflow in fileBrowser_CARD_writeFile()

- **Status**: `[ ] Open`
- **Location**: [fileBrowser-CARD.c:115-148](file:///Users/kbld/WiiSXRX/Gamecube/fileBrowser/fileBrowser-CARD.c#L115-L148) (`Gamecube/fileBrowser/fileBrowser-CARD.c`) — `fileBrowser_CARD_writeFile`
- **Details**: In `fileBrowser_CARD_writeFile()`, `SectorSize` is declared uninitialized at line 115 and `CARD_GetSectorSize(slot, &SectorSize)` at line 119 has its return value ignored. If the card is absent, unmounted, or errors out, `SectorSize` remains uninitialized, causing undefined behavior / division by zero at lines 122-123 (`newLength % SectorSize` and `newLength / SectorSize`) or an arbitrarily huge `newLength`. Additionally, `tmpBuffer = memalign(32, newLength)` at line 143 is never checked for NULL before `strcpy(tmpBuffer, ctime(&gc_time))` at line 145, and `strcpy(tmpBuffer + 0x20, file->name)` at line 146 overflows the 32-byte GC card comment field (`0x20..0x3F`) if `strlen(file->name) >= 32` (leaving it unterminated once `CARDIcon` is copied to `0x40`).
- **Impact**: Division-by-zero exception, wild memory allocation, or NULL pointer dereference crash when saving to an absent/unmounted GC memory card or under low memory, plus comment-field truncation/missing NUL terminator for long names.
- **Suggested Fix**: Initialize `SectorSize = 0;` and verify `CARD_GetSectorSize(slot, &SectorSize) == CARD_ERROR_READY && SectorSize > 0` before dividing. Check `if (!tmpBuffer)` after `memalign()` (closing `CardFile` on failure), zero-initialize the 0x40-byte header, and use `strncpy`/`snprintf` bounded to 32 bytes for the comment fields.

### BUG-200 — `[HIGH]` `[logic-bug]` dvd_get_error() called before !dvd_init / AHBPROT check in fileBrowser_DVD_readDir()

- **Status**: `[ ] Open`
- **Location**: [fileBrowser-DVD.c:51-57](file:///Users/kbld/WiiSXRX/Gamecube/fileBrowser/fileBrowser-DVD.c#L51-L57) (`Gamecube/fileBrowser/fileBrowser-DVD.c`) — `fileBrowser_DVD_readDir`
- **Details**: Line 51 checks `if (dvd_get_error() || !dvd_init)` with `dvd_get_error()` on the left side of `||`. On the initial call (`dvd_init == 0`), `dvd_get_error()` executes *before* `init_dvd()` can check `have_hw_access()` (AHBPROT) at `gc_dvd.c:88`, directly reading/writing Hollywood DI registers at `0xCD806000` and spinning on `while (dvd[7] & 1)`.
- **Impact**: On a Wii without AHBPROT hardware access, browsing DVD bypasses the `have_hw_access()` guard and performs unauthorized direct DI register MMIO, which can hang indefinitely in `while (dvd[7] & 1)` or return bogus state instead of `NO_HW_ACCESS`.
- **Suggested Fix**: Reverse the condition to `if (!dvd_init || dvd_get_error())` so `init_dvd()` checks `have_hw_access()` before `dvd_get_error()` ever touches `0xCD806000`.

### BUG-201 — `[HIGH]` `[memory-safety]` Heap buffer underflow on empty ".." entry name in fileBrowser_DVD_readDir()

- **Status**: `[ ] Open`
- **Location**: [fileBrowser-DVD.c:66-82](file:///Users/kbld/WiiSXRX/Gamecube/fileBrowser/fileBrowser-DVD.c#L66-L82) (`Gamecube/fileBrowser/fileBrowser-DVD.c`) — `fileBrowser_DVD_readDir`
- **Details**: In `fileBrowser_DVD_readDir()`, lines 76-77 execute `if ((*dir)[i].name[strlen((*dir)[i].name) - 1] == '/') (*dir)[i].name[strlen((*dir)[i].name) - 1] = 0;` without checking that `strlen((*dir)[i].name) > 0`. For every subdirectory on a DVD, `gc_dvd.c:351` sets `DVDToc.file[0].name[0] = 0` (the `".."` entry, only replaced with `".."` later at line 81), so `strlen((*dir)[0].name)` is always `0`. Subtracting `1` underflows `size_t` to `(size_t)-1`, reading `(*dir)[0].name[-1]` (malloc heap metadata immediately before `*dir`) and writing `0` into the heap header if that byte happens to be `'/'` (`0x2F`). Line 66 also fails to check if `malloc()` returned NULL.
- **Impact**: Guaranteed heap out-of-bounds read on every DVD subdirectory entry and potential heap metadata corruption/crash if the byte preceding `*dir` is `0x2F`.
- **Suggested Fix**: Check `if (!*dir) return FILE_BROWSER_ERROR;` after `malloc()`. Compute `size_t len = strlen((*dir)[i].name);` and guard the slash strip with `if (len > 0 && (*dir)[i].name[len - 1] == '/') (*dir)[i].name[len - 1] = '\0';`.

### BUG-202 — `[HIGH]` `[memory-safety]` Returns uninitialized entries for directories with <2 items and unchecked malloc/realloc in fileBrowser_libfat_readDir()

- **Status**: `[ ] Open`
- **Location**: [fileBrowser-libfat.c:211-230](file:///Users/kbld/WiiSXRX/Gamecube/fileBrowser/fileBrowser-libfat.c#L211-L230) (`Gamecube/fileBrowser/fileBrowser-libfat.c`) — `fileBrowser_libfat_readDir`
- **Details**: In `fileBrowser_libfat_readDir()`, `num_entries` is initialized to `2` (line 211) and `*dir` is allocated with `malloc(2 * sizeof(fileBrowser_file))` (line 212), without checking `malloc`/`realloc` for NULL and without zero-initializing the entries. At line 230, the function returns `num_entries` instead of the actual entry count `i`. When a directory has 0 or 1 entries (e.g., an empty FAT root/folder or SMB share), `fileBrowser_libfat_readDir()` returns `2` with uninitialized heap memory in `(*dir)[0]` and/or `(*dir)[1]`, which `FileBrowserFrame.cpp` immediately passes to `qsort()`/`strcasecmp()` and displays. Also `(*dir)[i].discoffset` is never initialized for any entry.
- **Impact**: Uninitialized memory read, garbage/corrupted browser entries, and potential crash in `strcasecmp()`/`filenameFromAbsPath()` on empty or single-entry directories; NULL dereference (and leak of previous buffer on `realloc`) under OOM.
- **Suggested Fix**: Initialize `num_entries = 2, i = 0;`, check `malloc()` and `realloc()` return values (saving the old pointer before `realloc`), zero each entry (including `discoffset = 0`), and `return i;` instead of `return num_entries;`.

### BUG-203 — `[HIGH]` `[memory-safety]` Unbounded sprintf heap buffer overflow in fileBrowser_libfat_readDir()

- **Status**: `[ ] Open`
- **Location**: [fileBrowser-libfat.c:214-226](file:///Users/kbld/WiiSXRX/Gamecube/fileBrowser/fileBrowser-libfat.c#L214-L226) (`Gamecube/fileBrowser/fileBrowser-libfat.c`) — `fileBrowser_libfat_readDir`
- **Details**: `sprintf((*dir)[i].name, "%s/%s", file->name, temp->d_name)` writes into `(*dir)[i].name`, which is only `FILE_BROWSER_MAX_PATH_LEN` (128) bytes. Because `file->name` grows with subdirectory depth (starting at e.g. `"sd:/wiisxrx/isos"`) and FAT32 LFN / SMB `d_name` entries can be up to 255 bytes, any full path >= 127 characters overflows `name[]` into `discoffset`, `offset`, `size`, `attr`, and adjacent heap memory. This affects both FAT (SD/USB) and SMB (`fileBrowser_SMB_readDir` delegates directly here).
- **Impact**: Heap buffer overflow corrupting `fileBrowser_file` fields (including `attr`) and heap metadata, leading to crashes when browsing folders with moderately long filenames or nested subdirectories.
- **Suggested Fix**: Use `snprintf((*dir)[i].name, FILE_BROWSER_MAX_PATH_LEN, "%s/%s", file->name, temp->d_name)` (or increase `FILE_BROWSER_MAX_PATH_LEN` and skip/truncate entries whose formatted length >= `FILE_BROWSER_MAX_PATH_LEN`).

### BUG-204 — `[HIGH]` `[memory-safety]` Unchecked fopen() NULL dereference and unbounded fd[file->attr] index in fileBrowser_libfatROM_readFile/deinit()

- **Status**: `[ ] Open`
- **Location**: [fileBrowser-libfat.c:382-408](file:///Users/kbld/WiiSXRX/Gamecube/fileBrowser/fileBrowser-libfat.c#L382-L408) (`Gamecube/fileBrowser/fileBrowser-libfat.c`) — `fileBrowser_libfatROM_readFile`
- **Details**: In `fileBrowser_libfatROM_readFile()`, line 397 opens `fd[file->attr] = fopen(file->name, "rb")` without checking whether `fopen()` returned NULL, then lines 399-400 immediately pass `fd[file->attr]` to `fseek()` and `fread()`. Additionally, neither `fileBrowser_libfatROM_readFile()` nor `fileBrowser_libfatROM_deinit()` bounds-checks `file->attr < FILE_BROWSER_MAX_FILE_PTRS` (3) before indexing `static FILE* fd[3]`. Note also that line 395-397 has misleading indentation (`if(stop)` followed by equally-indented `pauseRemovalThread()` and `if(!fd[file->attr])...`, where only `pauseRemovalThread()` should be guarded by `if(stop)`).
- **Impact**: Guaranteed NULL pointer dereference crash (DSI exception) if opening an ISO, CDDA, or SUB file fails (missing file, removed SD/USB, dropped SMB share), and static OOB read/write if `file->attr >= 3` (e.g., `FILE_BROWSER_ATTR_DIR == 0x10`).
- **Suggested Fix**: Validate `if (!file || file->attr >= FILE_BROWSER_MAX_FILE_PTRS) return FILE_BROWSER_ERROR;` in both functions. In `fileBrowser_libfatROM_readFile()`, brace `if (stop) { pauseRemovalThread(); }`, check `if (!fd[file->attr]) { if (stop) continueRemovalThread(); return FILE_BROWSER_ERROR; }` after `fopen()`, and check `fseek()` errors.

### BUG-205 — `[HIGH]` `[cache-coherency]` Cache invalidation after DMA start and conditional dvd[0] status clear in DVD_LowRead64()

- **Status**: `[ ] Open`
- **Location**: [gc_dvd.c:166-180](file:///Users/kbld/WiiSXRX/Gamecube/gc_dvd.c#L166-L180) (`Gamecube/gc_dvd.c`) — `DVD_LowRead64`
- **Details**: In `DVD_LowRead64()`, `DCInvalidateRange(dst, len)` is executed at line 175 *after* DMA has already been started by `dvd[7] = 3` at line 174, instead of before starting DMA. Simultaneously, lines 166-167 mistakenly place `dvd[0] = 0x2E;` (which clears DI interrupt/error status bits) inside `if ((((int)dst) & 0xC0000000) == 0x80000000)` instead of guarding `DCInvalidateRange`. As a result: (1) dirty cache lines in cached `dst` can evict over incoming DMA data or race with `dcbi` during active DMA, and (2) for uncached `dst` (`0xC0000000`–`0xDFFFFFFF`), `dvd[0] = 0x2E` is skipped, leaving stale `DEINT` error bit (`0x4`) set so line 178 falsely returns error `1`.
- **Impact**: DMA/cache coherency corruption on DVD reads into cached buffers, and false read failures on DVD reads into uncached buffers.
- **Suggested Fix**: Invalidate cached buffers *before* starting DMA: `if ((((u32)dst) & 0xC0000000) == 0x80000000) DCInvalidateRange(dst, len);`, then unconditionally execute `dvd[0] = 0x2E;` before writing `dvd[1]..dvd[7]`.

### BUG-206 — `[HIGH]` `[logic-bug]` 32-bit offset overflow in gc_dvd read_sector() breaks DVDs >4 GiB

- **Status**: `[ ] Open`
- **Location**: [gc_dvd.c:271-274](file:///Users/kbld/WiiSXRX/Gamecube/gc_dvd.c#L271-L274) (`Gamecube/gc_dvd.c`) — `read_sector`
- **Details**: `read_sector()` computes `sector * 2048` where `sector` is `uint32_t` and `2048` is `int`, evaluating the multiplication in 32-bit unsigned arithmetic before implicitly converting to `uint64_t` for `DVD_LowRead64()`. For any sector >= `0x200000` (4 GiB), which is well within a standard 4.7 GB DVD-R or 8.5 GB dual-layer DVD, the byte offset wraps modulo 4 GiB.
- **Impact**: Directory listings and ISO 9660 metadata located past the 4 GiB mark on DVD-R / DVD-R DL discs read completely wrong sectors, breaking browsing of games stored on the outer portion of the disc.
- **Suggested Fix**: Cast to 64-bit before multiplying: `return DVD_LowRead64(buffer, 2048, (uint64_t)sector * 2048ULL);`.

### BUG-207 — `[HIGH]` `[memory-safety]` Unbounded DVDToc array, filename buffer overflow, and underflow in read_direntry()

- **Status**: `[ ] Open`
- **Location**: [gc_dvd.c:341-398](file:///Users/kbld/WiiSXRX/Gamecube/gc_dvd.c#L341-L398) (`Gamecube/gc_dvd.c`) — `read_direntry`
- **Details**: `read_direntry()` has three distinct out-of-bounds memory corruption bugs when parsing ISO 9660 directory records: (1) it never checks `files < MAXIMUM_ENTRIES_PER_DIR` (512) before writing `DVDToc.file[files]`, overflowing the global `DVDToc` array into BSS on directories with > 512 entries; (2) it never bounds-checks the 1-byte ISO 9660 name length `nl` (up to 255) against `sizeof(DVDToc.file[0].name)` (128 bytes) before `memcpy(name, direntry, nl); name[nl] = 0;` (lines 371-372) or appending `'/'` and `'\0'` at lines 392-394 (overflowing at `nl >= 127`, including Joliet `nl == 254`); (3) line 377-378 evaluates `if (name[nl - 2] == ';') name[nl - 2] = 0;` without checking `nl >= 2`, reading/writing `name[-1]` or `name[-2]` for 0- or 1-character filenames.
- **Impact**: Global BSS buffer overflow corrupting adjacent `DVDToc` entries and program globals on DVDs with >512 files per directory or long filenames, plus underflow read/write on 1-character filenames.
- **Suggested Fix**: Return `nrb` early if `files >= MAXIMUM_ENTRIES_PER_DIR`. Clamp copied filename length to at most `sizeof(DVDToc.file[0].name) - 2` (leaving room for trailing `'/'` and `'\0'`). Guard line 377 with `if (nl >= 2 && name[nl - 2] == ';')`.

### BUG-208 — `[HIGH]` `[logic-bug]` Ignored USB2Storage_Open() failure and unsigned capacity check leave sector_size==0 in usb2storage.c

- **Status**: `[ ] Open`
- **Location**: [usb2storage.c:144,173-189,225-236,254-270,287-293,329-336](file:///Users/kbld/WiiSXRX/Gamecube/utils/usb2storage.c#L144) (`Gamecube/utils/usb2storage.c`) — `__usb2storage_Startup`
- **Details**: In `USB2Storage_Open()`, `IOS_IoctlvFormat(..., USB_IOCTL_UMS_GET_CAPACITY, ":i", &sector_size)` is stored into unsigned `u32 size` (line 144, 179), so a negative IOS error code becomes a large positive `u32`, causing `if (size == 0)` to be false and falsely reporting success with `sector_size == 0`. Furthermore, even when `USB_IOCTL_UMS_INIT` fails or `size == 0`, `USB2Storage_Open()` leaves `__usb2fd` open, and `__usb2storage_Startup()` (lines 230-236) ignores `USB2Storage_Open()`'s return value and returns `true` solely because `__usb2fd > 0`. Subsequent `ReadSectors`/`WriteSectors` then execute with `sector_size == 0` (or unvalidated `sector_size > USB2_BUFFER`), risking 0-length transfers, division by zero, or an infinite loop (`sectors == 0`). Also, `__usb2storage_IsInserted()` (lines 254-270) falls back to USB1 without closing `__usb2fd` or switching `currentMode = 1`.
- **Impact**: Failed USB2 drive initialization is treated as success, leading to broken I/O, division by zero, or infinite loops on subsequent sector reads/writes.
- **Suggested Fix**: Use signed `s32 size`, close `__usb2fd` on init or capacity failure (`size <= 0 || sector_size == 0 || sector_size > USB2_BUFFER`), check `USB2Storage_Open(0) > 0` in `__usb2storage_Startup()`, and validate `sector_size` before dividing. In `__usb2storage_IsInserted()`, set `currentMode = 1` and close `__usb2fd` if falling back to USB1.

### BUG-209 — `[HIGH]` `[cache-coherency]` Unaligned MEM2 DMA buffers corrupt adjacent cache lines in usb2storage ReadSectors/WriteSectors()

- **Status**: `[ ] Open`
- **Location**: [usb2storage.c:200-204,294-305,338-348](file:///Users/kbld/WiiSXRX/Gamecube/utils/usb2storage.c#L200-L204) (`Gamecube/utils/usb2storage.c`) — `__usb2storage_ReadSectors`
- **Details**: In `usb2storage.c`, `is_MEM2_buffer(dest)` only checks whether the top byte of `dest` is `0x90` or `0xD0` (missing both the remaining 48 MB of MEM2 at `0x91..0x93`/`0xD1..0xD3` and crucially **not** checking 32-byte alignment `((u32)dest & 31) == 0`). When an unaligned MEM2 buffer is passed to `__usb2storage_ReadSectors()` (line 301) or `__usb2storage_WriteSectors()` (line 346), it is handed directly to `IOS_IoctlvFormat(..., "ii:d", ..., dest, ...)` as an `io` vector. Libogc performs `DCInvalidateRange()` across full 32-byte cache lines on `:d` vectors after IPC, and EHCI DMA requires 32-byte alignment. Additionally, `__usb2storage_ReadSectors()` copies `fixed_buffer` into `dest` at line 298 *before* checking `if (ret < 1) break;` at line 305.
- **Impact**: DMA/cache-line invalidation on unaligned MEM2 buffers silently discards dirty neighboring stack/heap data (corrupting unrelated memory on both reads and writes), and failed reads overwrite the caller's buffer with stale data.
- **Suggested Fix**: Fix `is_MEM2_buffer()` to cover `0x90..0x93` and `0xD0..0xD3`, and require `is_MEM2_buffer(dest) && (((u32)dest & 31) == 0)` to bypass `fixed_buffer`. In `__usb2storage_ReadSectors()`, only call `memcpy(dest, fixed_buffer, ...)` when `ret >= 1`.

### BUG-210 — `[HIGH]` `[undefined-behavior]` Writing into const DISC_INTERFACE __io_usbstorage via memcpy in USB2Enable()

- **Status**: `[ ] Open`
- **Location**: [usb2storage.c:206-223](file:///Users/kbld/WiiSXRX/Gamecube/utils/usb2storage.c#L206-L223) (`Gamecube/utils/usb2storage.c`) — `USB2Enable`
- **Details**: `USB2Enable()` overwrites `__io_usbstorage` via `memcpy(&__io_usbstorage, ..., sizeof(DISC_INTERFACE))` at lines 216 and 221. In modern `libogc 2.11.0`, `__io_usbstorage` is declared `extern const DISC_INTERFACE __io_usbstorage;` and placed in `.rodata`. Mutating a `const` global object via `memcpy` is undefined behavior in C and incompatible with read-only `.rodata` / GCC 15 LTO constant propagation.
- **Impact**: Undefined behavior, compiler warnings/errors, potential write-protection fault, or LTO miscompilation where callers continue using the original USB1 function pointers.
- **Suggested Fix**: Do not mutate `const __io_usbstorage`; instead pass `&__io_usb2storage` directly to `fatMountSimple("usb", ...)` or route through a mutable `const DISC_INTERFACE*` pointer.

### BUG-211 — `[MEDIUM]` `[resource-leak]` Missing CARD_Close() leaks card_file handles in fileBrowser-CARD.c

- **Status**: `[ ] Open`
- **Location**: [fileBrowser-CARD.c:87-105,125-167](file:///Users/kbld/WiiSXRX/Gamecube/fileBrowser/fileBrowser-CARD.c#L87-L105) (`Gamecube/fileBrowser/fileBrowser-CARD.c`) — `fileBrowser_CARD_readFile`
- **Details**: In `fileBrowser_CARD_readFile()`, `CARD_Close(&CardFile)` is called on the error path (line 99), but omitted on the success path (lines 102-104). Similarly, in `fileBrowser_CARD_writeFile()`, `CARD_Close(&CardFile)` is called when `CARD_Write()` succeeds (line 159), but omitted when `CARD_SetStatus()` (line 153) or `CARD_Write()` (line 157) fails after `CARD_Open`/`CARD_Create` succeeded.
- **Impact**: Leaks open GameCube memory card file handles on every successful read and on write/status failures.
- **Suggested Fix**: Call `CARD_Close(&CardFile);` before returning on the success path of `fileBrowser_CARD_readFile()` and on all failure paths after `CARD_Open`/`CARD_Create` succeeds in `fileBrowser_CARD_writeFile()`.

### BUG-212 — `[MEDIUM]` `[concurrency]` Non-volatile cross-thread flags and TOCTOU pause races in fileBrowser-SMB.c and fileBrowser-libfat.c

- **Status**: `[ ] Open`
- **Location**: [fileBrowser-SMB.c:37-42,64-76,86-116](file:///Users/kbld/WiiSXRX/Gamecube/fileBrowser/fileBrowser-SMB.c#L37-L42) (`Gamecube/fileBrowser/fileBrowser-SMB.c`) — `pause_netinit_thread`
- **Details**: Shared thread-control flags (`rThreadRun`, `sdMounted`, `sdNeedsUnmount`, `usbMounted`, `usbNeedsUnmount` in `fileBrowser-libfat.c`; `net_initialized`, `netInitHalted`, `netInitPending` in `fileBrowser-SMB.c`) are plain non-`volatile`, non-atomic globals accessed concurrently by background LWP threads and the main thread without synchronization. In `fileBrowser-libfat.c`, `InitRemovalThread()` ignores `LWP_CreateThread()` failure and `continueRemovalThread()` does not check `removalThread != LWP_THREAD_NULL`, so calling `continueRemovalThread()` before thread creation sets `rThreadRun = 1` and causes the next `pauseRemovalThread()` to spin forever in `while (!LWP_ThreadIsSuspended(LWP_THREAD_NULL))`. In `fileBrowser-SMB.c`, `pause_netinit_thread()` has a TOCTOU race on `netInitPending`: `init_network()` can begin `if_config()` right after `if (netInitPending)` is checked, or `pause_netinit_thread()` returns while `if_config()` is still running concurrently with emulation.
- **Impact**: Data races / potential compiler hoisting under `-Ofast -flto`, possible hang in `pauseRemovalThread()` if thread creation fails or order is inverted, and network init running concurrently with emulation during `pause_netinit_thread()`.
- **Suggested Fix**: Mark cross-thread state `volatile` or `_Atomic` (or protect with `mutex_t`/condition variables), check `LWP_CreateThread()` return value and `removalThread != LWP_THREAD_NULL` in `fileBrowser-libfat.c`, and synchronize `pause_netinit_thread()` with `init_network()` using a mutex.

### BUG-213 — `[MEDIUM]` `[concurrency]` Unbalanced pauseRemovalThread/continueRemovalThread on error paths and in fileBrowser_libfatROM_deinit()

- **Status**: `[ ] Open`
- **Location**: [fileBrowser-libfat.c:203-206,253-255,267-269,382-392](file:///Users/kbld/WiiSXRX/Gamecube/fileBrowser/fileBrowser-libfat.c#L203-L206) (`Gamecube/fileBrowser/fileBrowser-libfat.c`) — `fileBrowser_libfat_readFile`
- **Details**: `fileBrowser_libfat_readDir()` (lines 203-206), `fileBrowser_libfat_readFile()` (lines 253-255), and `fileBrowser_libfat_writeFile()` (lines 267-269) all call `pauseRemovalThread()` before `opendir()`/`fopen()`, but return `FILE_BROWSER_ERROR` on failure without calling `continueRemovalThread()`. For example, `LoadMcd()` in `sio.c:343` probes whether a `.mcd` file exists by calling `saveFile_readFile()`, which fails on first boot of any game and leaves `removalThread` permanently suspended. Conversely, `fileBrowser_libfatROM_deinit()` (lines 383, 390) unconditionally calls `continueRemovalThread()` without checking `if (stop)`, prematurely resuming `removalThread` during active emulation whenever `isoFile_deinit(&cddaFile)` is called on CDDA track changes.
- **Impact**: SD/USB hot-unplug detection silently breaks after any failed file/directory open, and the removal thread is inadvertently resumed during gameplay on CDDA track changes.
- **Suggested Fix**: Call `continueRemovalThread()` before returning `FILE_BROWSER_ERROR` on `opendir`/`fopen` failures, and guard `pauseRemovalThread()`/`continueRemovalThread()` in `fileBrowser_libfatROM_deinit()` with `if (stop)` (or reference-count pause depth).

### BUG-214 — `[MEDIUM]` `[resource-leak]` Missing closedir(dp) leaks directory handles in fileBrowser_libfat_readDir()

- **Status**: `[ ] Open`
- **Location**: [fileBrowser-libfat.c:205-231](file:///Users/kbld/WiiSXRX/Gamecube/fileBrowser/fileBrowser-libfat.c#L205-L231) (`Gamecube/fileBrowser/fileBrowser-libfat.c`) — `fileBrowser_libfat_readDir`
- **Details**: `fileBrowser_libfat_readDir()` opens a directory handle with `DIR* dp = opendir(file->name)` at line 205, iterates it with `readdir(dp)`, and returns at line 230 without ever calling `closedir(dp)`. This affects both FAT (SD/USB) and SMB (`fileBrowser_SMB_readDir` calls `fileBrowser_libfat_readDir`).
- **Impact**: Memory and directory handle leak on every single directory open/navigation in SD, USB, and SMB browsers, eventually exhausting heap memory or SMB/libfat directory handles.
- **Suggested Fix**: Call `closedir(dp);` after the `readdir()` loop finishes (and on any error exit after `opendir()` succeeds).

### BUG-215 — `[MEDIUM]` `[logic-bug]` Signed 32-bit fseek() breaks >=2 GiB offsets and "wb" truncates on offset writes in fileBrowser-libfat.c

- **Status**: `[ ] Open`
- **Location**: [fileBrowser-libfat.c:257-260,268-274,399-403](file:///Users/kbld/WiiSXRX/Gamecube/fileBrowser/fileBrowser-libfat.c#L257-L260) (`Gamecube/fileBrowser/fileBrowser-libfat.c`) — `fileBrowser_libfat_readFile`
- **Details**: In `fileBrowser_libfat_readFile()` (line 257), `fileBrowser_libfat_writeFile()` (line 271), and `fileBrowser_libfatROM_readFile()` (line 399), `unsigned int file->offset` is passed directly to `fseek(f, file->offset, SEEK_SET)`, which accepts a signed 32-bit `long` on 32-bit PowerPC. For any file offset >= 2 GiB (`0x80000000`), `file->offset` converts to a negative `long`, causing `fseek()` to fail with `EINVAL`; because the return value of `fseek()` is never checked, `fread()`/`fwrite()` proceeds at the wrong file position. Additionally, `fileBrowser_libfat_writeFile()` opens files with `"wb"` (truncating the file to 0 bytes) before seeking to `file->offset`, destroying previously written data if called sequentially with `offset > 0`.
- **Impact**: Seeks past 2 GiB silently fail and read/write wrong offsets; multi-chunk writes with `fileBrowser_libfat_writeFile()` truncate prior data.
- **Suggested Fix**: Use `fseeko()` with 64-bit `off_t` (or check `fseek()` return value and return `FILE_BROWSER_ERROR` on failure). In `fileBrowser_libfat_writeFile()`, open with `"r+b"` (falling back to `"wb"` if the file does not exist) when `file->offset > 0`.

### BUG-216 — `[MEDIUM]` `[memory-safety]` Ignored read_sector errors, missing sector bounds check, and extra read in read_directory()

- **Status**: `[ ] Open`
- **Location**: [gc_dvd.c:404-431](file:///Users/kbld/WiiSXRX/Gamecube/gc_dvd.c#L404-L431) (`Gamecube/gc_dvd.c`) — `read_directory`
- **Details**: In `read_directory()`: (1) `sector_buffer = memalign(32, 2048)` at line 407 is not checked for NULL; (2) `read_sector()` return values at lines 408 and 419 are ignored, so read errors cause `read_direntry()` to parse uninitialized heap memory or stale sector data; (3) line 414 calls `read_direntry(sector_buffer + ptr)` before checking `!sector_buffer[ptr]` or verifying at least 34 bytes remain in the 2048-byte sector (producing bogus entries from zero-padded sectors or reading past `sector_buffer`); (4) on the final sector (`len <= 2048`), lines 417-419 decrement `len -= 2048` and still unconditionally call `read_sector(sector_buffer, sector)` on the next sector past the end of the directory. Also `dvd_read_directoryentries()` at line 428 does not check `bufferDVD` for NULL.
- **Impact**: Out-of-bounds reads, bogus directory entries on zero-padded or unreadable sectors, spurious read errors at the end of a disc, and NULL dereference under OOM.
- **Suggested Fix**: Check `sector_buffer` and `bufferDVD` for NULL. Check `read_sector()` return values and abort on error. Before calling `read_direntry()`, check `if (ptr + 34 > 2048 || !sector_buffer[ptr])` to advance to the next sector, and only call `read_sector()` when `len > 0` after subtracting 2048.

### BUG-217 — `[MEDIUM]` `[logic-bug]` Valid IOS fd 0 rejected/leaked and unchecked fixed_buffer allocation in usb2storage.c

- **Status**: `[ ] Open`
- **Location**: [usb2storage.c:134-138,146,154,168-169,193,227,232,254,282,325](file:///Users/kbld/WiiSXRX/Gamecube/utils/usb2storage.c#L134-L138) (`Gamecube/utils/usb2storage.c`) — `USB2Storage_Open`
- **Details**: `usb2storage.c` checks `__usb2fd > 0` / `__usb2fd <= 0` / `__usb2fd < 1` throughout (lines 146, 154, 168, 193, 227, 232, 254, 282, 325) instead of `>= 0` / `< 0`. On Wii IOS, `IOS_Open()` returns a non-negative file descriptor where `0` is a valid descriptor. Additionally, `USB2Storage_Initialize()` (lines 134-138) does not check whether `__lwp_heap_allocate(&usb2_heap, USB2_BUFFER)` returned NULL before setting `inited = true` and returning `0`.
- **Impact**: If IOS assigns fd 0 to `/dev/usb2`, `USB2Storage_Open()` treats it as an error, leaks fd 0, and fails to enable USB2; if `fixed_buffer` allocation fails, subsequent non-MEM2 reads/writes dereference NULL.
- **Suggested Fix**: Replace all `__usb2fd > 0` checks with `__usb2fd >= 0` and all `__usb2fd <= 0` / `__usb2fd < 1` checks with `__usb2fd < 0`. In `USB2Storage_Initialize()`, return `IPC_ENOMEM` if `fixed_buffer == NULL`.

### BUG-218 — `[LOW]` `[logic-bug]` Missing break on success in mount_card() retry loop and unchecked SysArea allocation

- **Status**: `[ ] Open`
- **Location**: [fileBrowser-CARD.c:57-66](file:///Users/kbld/WiiSXRX/Gamecube/fileBrowser/fileBrowser-CARD.c#L57-L66) (`Gamecube/fileBrowser/fileBrowser-CARD.c`) — `mount_card`
- **Details**: In `mount_card()`, `SysArea = memalign(32, CARD_WORKAREA_SIZE)` at line 57 is not checked for NULL, and the retry loop at lines 63-64 (`for (i = 0; i < 50; i++) Slot_error = CARD_Mount(slot, SysArea, card_removed_cb);`) never breaks when `Slot_error >= 0`, redundantly calling `CARD_Mount()` all 50 times even if an early retry succeeds.
- **Impact**: Unnecessary repeated synchronous `CARD_Mount()` calls (up to 50x) on slow-mounting memory cards and potential NULL dereference if `memalign()` fails.
- **Suggested Fix**: Check `if (!SysArea) return CARD_ERROR_FATAL_ERROR;` and add `if (Slot_error >= 0) break;` inside the retry loop.

### BUG-219 — `[LOW]` `[logic-bug]` Exact equality check on ISO 9660 directory flags bitmask in fileBrowser_DVD_readDir()

- **Status**: `[ ] Open`
- **Location**: [fileBrowser-DVD.c:74-75](file:///Users/kbld/WiiSXRX/Gamecube/fileBrowser/fileBrowser-DVD.c#L74-L75) (`Gamecube/fileBrowser/fileBrowser-DVD.c`) — `fileBrowser_DVD_readDir`
- **Details**: Line 74 checks `if (DVDToc.file[i].flags == 2)` instead of `if (DVDToc.file[i].flags & 2)` (contrast `gc_dvd.c:375` which correctly uses `flags & 2`). In ISO 9660, the File Flags byte is a bitmask where bit 1 (`0x02`) indicates a directory and other bits (e.g., `0x01` hidden/existence, `0x10` protection) may also be set.
- **Impact**: Directories on ISO 9660 DVDs that have any additional flag bit set (such as hidden directories with `flags == 3`) are misclassified as regular files and cannot be entered in the file browser.
- **Suggested Fix**: Change line 74 to `if (DVDToc.file[i].flags & 2)`.

### BUG-220 — `[LOW]` `[logic-bug]` else-if prevents Slot B SD fallback on GameCube in fileBrowser_libfat_init()

- **Status**: `[ ] Open`
- **Location**: [fileBrowser-libfat.c:350-359](file:///Users/kbld/WiiSXRX/Gamecube/fileBrowser/fileBrowser-libfat.c#L350-L359) (`Gamecube/fileBrowser/fileBrowser-libfat.c`) — `fileBrowser_libfat_init`
- **Details**: In the GameCube (`#else` / `HW_DOL`) branch of `fileBrowser_libfat_init()`, lines 350-359 use `if (carda->startup()) { ... } else if (cardb->startup() && !res) { ... }`. Because the second branch is `else if`, if `carda->startup()` returns true but `fatMountSimple("sd", carda)` fails (`res == 0`), Slot B is never attempted despite the explicit `&& !res` condition.
- **Impact**: On GameCube, if Slot A's SD adapter starts up without a valid FAT filesystem, the emulator fails to fall back to an SD card inserted in Slot B.
- **Suggested Fix**: Change `else if (cardb->startup() && !res)` at line 355 to `if (!res && cardb->startup())`.

### BUG-221 — `[LOW]` `[memory-safety]` Note bounds issue, unaligned/zero-size IOS_Write in mload_elf(), and missing <stdbool.h> in utils headers

- **Status**: `[ ] Open`
- **Location**: [mload.c:171-172,199-228](file:///Users/kbld/WiiSXRX/Gamecube/utils/mload.c#L171-L172) (`Gamecube/utils/mload.c`) — `mload_elf`
- **Details**: In `mload_elf()`: (1) line 199 loops `for (m = 4; m < entries->memsz; m += 8)` and reads `getbe32(m+4)` without ensuring `m + 8 <= entries->memsz`, which reads past the note segment if `(entries->memsz - 4)` is not a multiple of 8; (2) line 226 passes `(void*)(elf + entries->offset)` directly to `mload_write()` -> `IOS_Write()` without checking 32-byte IOS IPC alignment (only 4-byte alignment of `elf` is checked at line 171) and without checking `entries->filesz > 0` for `.bss`-only `PT_LOAD` segments. Additionally, `mload.h:26` and `usb2storage.h:17` use `bool` without including `<stdbool.h>`.
- **Impact**: Potential out-of-bounds read on malformed note segments, unaligned/zero-length `IOS_Write` calls when loading Starlet ELF modules, and header compilation failure when `mload.h` or `usb2storage.h` is included standalone from C.
- **Suggested Fix**: Guard the note loop with `m + 8 <= entries->memsz`, skip `mload_write()` when `entries->filesz == 0`, copy segment data through a 32-byte-aligned IPC buffer (from `hid`) when `(elf + entries->offset) & 31` is nonzero, and add `#include <stdbool.h>` to `mload.h` and `usb2storage.h`.

---

## 10. Wii/GC libgui Framework & Menu System

**Files reviewed (49)** · **Bugs: 25** (Critical: 2, High: 7, Medium: 10, Low: 6)

### BUG-222 — `[CRITICAL]` `[memory-safety]` NULL dereference, negative-count qsort, and divide-by-zero in FileBrowserFrame::drawChildren during error modal

- **Status**: `[ ] Open`
- **Location**: [FileBrowserFrame.cpp:161-279](file:///Users/kbld/WiiSXRX/Gamecube/menu/FileBrowserFrame.cpp#L161-L279) (`Gamecube/menu/FileBrowserFrame.cpp`) — `FileBrowserFrame::drawChildren`
- **Details**: When LoadRomFrame switches to FRAME_FILEBROWSER before calling fileBrowserFrame_OpenDirectory() (LoadRomFrame.cpp:147-148, 167-168, 194-195, 218-219), FileBrowserFrame becomes visible before the directory read. If isoFile_readDir() fails (num_entries <= 0), fileBrowserFrame_OpenDirectory() frees dir_entries (setting it to NULL) and calls fileBrowserFrame_Error(), which runs a modal MessageBox loop calling Gui::draw(). Gui::draw() invokes FileBrowserFrame::drawChildren(), which polls raw GC/Wii buttons without checking MessageBox activity, dir_entries != NULL, num_entries > 0, or max_page > 0. Pressing Z/ZR/1 calls qsort(dir_entries, num_entries, ...) with dir_entries == NULL and a negative num_entries converted to huge size_t; pressing L/R/Plus/Minus computes % max_page (divide-by-zero if max_page == 0) and calls fileBrowserFrame_FillPage(), which dereferences NULL dir_entries. Furthermore, previousButtonsGC[4] and previousButtonsWii[4] are never initialized in FileBrowserFrame::FileBrowserFrame(), causing UB on the first draw.
- **Impact**: Immediate crash (NULL pointer dereference, division by zero, or out-of-bounds qsort) if the user presses L, R, Z, Plus, Minus, 1, or ZR while a directory-open error MessageBox is shown, or if uninitialized previousButtons* triggers on entry.
- **Suggested Fix**: Zero-initialize previousButtonsGC and previousButtonsWii in FileBrowserFrame::FileBrowserFrame(). In FileBrowserFrame::drawChildren(), skip raw button handling when MessageBox::getInstance().getActive() is true, or when dir_entries == NULL, num_entries <= 0, or max_page <= 0. Also reset max_page = 0 and num_entries = 0 when isoFile_readDir() fails.

### BUG-223 — `[CRITICAL]` `[memory-safety]` NULL dereference and wrong-file load in fileBrowserFrame_AutoBootFile

- **Status**: `[ ] Open`
- **Location**: [FileBrowserFrame.cpp:578-585](file:///Users/kbld/WiiSXRX/Gamecube/menu/FileBrowserFrame.cpp#L578-L585) (`Gamecube/menu/FileBrowserFrame.cpp`) — `fileBrowserFrame_AutoBootFile`
- **Details**: MenuContext::Autoboot() (MenuContext.cpp:167-175) calls Func_LoadFromSD()/Func_LoadFromUSB() and then unconditionally calls fileBrowserFrame_AutoBootFile(). Inside fileBrowserFrame_AutoBootFile(): (1) if fileBrowserFrame_OpenDirectory() failed (num_entries <= 0 and dir_entries == NULL), the loop 'for(i = 0; i < num_entries - 1; i++)' does not run, leaving i == 0, and fileBrowserFrame_LoadFile(0) immediately dereferences dir_entries[0] (NULL); (2) if AutobootROM is not found, the loop ends with i == num_entries - 1 and unconditionally loads the last directory entry (an unrelated file or directory); (3) the loop bound 'i < num_entries - 1' never checks the final entry for a match.
- **Impact**: Guaranteed NULL-pointer crash on autoboot when the directory fails to open or is empty, and silently boots the wrong ISO/directory whenever AutobootROM does not match any entry.
- **Suggested Fix**: Check 'if (!dir_entries || num_entries <= 0) return;' before the loop, iterate 'for (int i = 0; i < num_entries; i++)', and only call fileBrowserFrame_LoadFile(i) if strcasestr() actually matched an entry; otherwise show an error message and return to FRAME_MAIN.

### BUG-224 — `[HIGH]` `[logic-bug]` Wii U Pro Controller and GamePad use held buttons instead of rising-edge presses in Focus::updateFocus

- **Status**: `[ ] Open`
- **Location**: [FocusManager.cpp:181-240](file:///Users/kbld/WiiSXRX/Gamecube/libgui/FocusManager.cpp#L181-L240) (`Gamecube/libgui/FocusManager.cpp`) — `Focus::updateFocus`
- **Details**: In Focus::updateFocus(), the GameCube (line 98) and Wiimote/Classic (line 130) branches compute rising-edge button presses using '(current ^ previous) & current'. By contrast, the Wii U Pro Controller (lines 181-210) and Wii U GamePad (lines 211-240) branches test raw held button bitmasks ('currentButtonsWiiUPro' and 'currentButtonsWiiUGamepad') directly in their switch and A/B checks. Consequently, pressing or releasing any other button while A, B, or a D-pad direction is held re-triggers the held button's action or navigation.
- **Impact**: Menu navigation on Wii U Pro Controller and Wii U GamePad suffers from spurious repeated A/B activations and D-pad jumps whenever multiple buttons overlap or are released.
- **Suggested Fix**: Compute rising-edge masks 'u32 currentButtonsDownWiiUPro = (currentButtonsWiiUPro ^ previousButtonsWiiUPro[i]) & currentButtonsWiiUPro;' and 'u16 currentButtonsDownWiiUGamepad = (currentButtonsWiiUGamepad ^ previousButtonsWiiUGamepad[i]) & currentButtonsWiiUGamepad;' and use them in the switch and A/B checks.

### BUG-225 — `[HIGH]` `[logic-bug]` Assignment instead of equality (numTokens = 0) in IplFont::drawStringWrap truncates wrapped text

- **Status**: `[ ] Open`
- **Location**: [IPLFont.cpp:361-386](file:///Users/kbld/WiiSXRX/Gamecube/libgui/IPLFont.cpp#L361-L386) (`Gamecube/libgui/IPLFont.cpp`) — `IplFont::drawStringWrap`
- **Details**: Line 363 uses an assignment '=' instead of equality '==' in 'if((stringWidth + tokenWidth <= maxWidth) || (numTokens = 0))'. Because (numTokens = 0) always evaluates to false, whenever the final (or only) word on a line has no preceding spaces (numTokens == 0) and is wider than maxWidth, execution erroneously enters the else branch (lines 372-385) where lineStop == lineStart. It allocates and draws an empty string, increments numLines, then sets 'lineStart = lineStop + 1', dropping the first character of the word (or stepping past NUL if empty) and drawing the truncated text on a second line. PS1 CdromLabel strings drawn via drawStringWrap in InputStatusBar commonly contain no spaces and exceed maxWidth, triggering this bug directly.
- **Impact**: Long single words (such as PS1 CD-ROM labels in the main menu status bar) render with a blank line above them and their first character truncated, and risk reading past the terminating NUL if reached with an empty remainder.
- **Suggested Fix**: Change '(numTokens = 0)' to '(numTokens == 0)' on line 363. Also check malloc() return values at lines 374 and 402 before dereferencing stringDraw.

### BUG-226 — `[HIGH]` `[memory-safety]` Out-of-bounds array read on configureInputFrameButtons during construction

- **Status**: `[ ] Open`
- **Location**: [ConfigureInputFrame.cpp:90-91, 121-126](file:///Users/kbld/WiiSXRX/Gamecube/menu/ConfigureInputFrame.cpp#L90-L91) (`Gamecube/menu/ConfigureInputFrame.cpp`) — `ConfigureInputFrame::ConfigureInputFrame`
- **Details**: NUM_FRAME_BUTTONS is 6 (valid indices 0..5), but FRAME_BUTTONS[1] ("Manual") specifies focusUp = 9 and focusDown = 6 (leftover from Wii64's 4-player layout). During ConfigureInputFrame::ConfigureInputFrame() (lines 123-124), the initialization loop accesses FRAME_BUTTONS[FRAME_BUTTONS[i].focusUp].button and FRAME_BUTTONS[FRAME_BUTTONS[i].focusDown].button without bounds checking, reading FRAME_BUTTONS[9].button and FRAME_BUTTONS[6].button past the end of the 6-element global array. Although activateSubmenu(SUBMENU_REINIT) at line 147 subsequently overwrites button 1's up/down focus, the out-of-bounds reads execute unconditionally at every startup (UB under -Ofast -flto).
- **Impact**: Unconditional out-of-bounds global array read and undefined behavior during menu initialization on every launch.
- **Suggested Fix**: Update FRAME_BUTTONS[1]'s focusUp and focusDown initializers from 9 and 6 to valid indices 5 and 4 (and FRAME_BUTTONS[0]'s focusUp from 5 to 3 to match activateSubmenu), and guard focus table lookups against NUM_FRAME_BUTTONS.

### BUG-227 — `[HIGH]` `[logic-bug]` Memory card save verification masks single-slot write failure and clears dirty flag (data loss)

- **Status**: `[ ] Open`
- **Location**: [CurrentRomFrame.cpp:294-319](file:///Users/kbld/WiiSXRX/Gamecube/menu/CurrentRomFrame.cpp#L294-L319) (`Gamecube/menu/CurrentRomFrame.cpp`) — `Func_SaveGame`
- **Details**: In both CurrentRomFrame::Func_SaveGame() (CurrentRomFrame.cpp:294-319) and MainFrame::Func_PlayGame() autosave (MainFrame.cpp:315-341), amountSaves is computed as 'mcd1Written + mcd2Written', yet both SaveMcd(1, saveFile_dir) and SaveMcd(2, saveFile_dir) are called unconditionally (each returning 1 on success, 0 on failure) and success is checked via 'if (result >= amountSaves)'. If only one memory card was written (e.g., mcd1Written == 1, mcd2Written == 0, so amountSaves == 1) and SaveMcd(1) fails (returns 0) while SaveMcd(2) succeeds (returns 1), 'result >= amountSaves' (1 >= 1) evaluates to true: the UI reports a successful save and clears mcd1Written = mcd2Written = 0, silently losing the failed memory card save.
- **Impact**: Silent memory card save data loss when a dirty memory card fails to write while the other (clean) memory card succeeds, affecting both manual Save MemCards and automatic save on return to menu (duplicated in Gamecube/menu/MainFrame.cpp:315-341).
- **Suggested Fix**: Only call SaveMcd(1, saveFile_dir) if mcd1Written is set and SaveMcd(2, saveFile_dir) if mcd2Written is set (clearing each dirty flag individually only when its own SaveMcd() returns non-zero), or require both SaveMcd calls to succeed. Apply the same fix in Gamecube/menu/MainFrame.cpp:315-341.

### BUG-228 — `[HIGH]` `[memory-safety]` Out-of-bounds heap read on dir_entries in fileBrowserFrame_FillPage

- **Status**: `[ ] Open`
- **Location**: [FileBrowserFrame.cpp:444-448](file:///Users/kbld/WiiSXRX/Gamecube/menu/FileBrowserFrame.cpp#L444-L448) (`Gamecube/menu/FileBrowserFrame.cpp`) — `fileBrowserFrame_FillPage`
- **Details**: The default-focus loop skips '.' and '..' entries by indexing dir_entries[default_index + (current_page * NUM_FILE_SLOTS)], but checks 'num_entries > default_index + 1' instead of 'num_entries > default_index + (current_page * NUM_FILE_SLOTS) + 1' and does not cap default_index < NUM_FILE_SLOTS - 1. When current_page > 0 (e.g., when fileSortMode is FILESORT_DIRS_MIXED or filenames starting with ASCII < '.' push '.'/'..' onto a later page) and '.' or '..' is the final entry in dir_entries, num_entries > default_index + 1 remains true, advancing default_index past the end of the page and reading dir_entries[num_entries] out of bounds on the heap while setting defaultFocus to an inactive empty slot button.
- **Impact**: Out-of-bounds heap read past dir_entries and invalid default focus on multi-page directories where '.' or '..' appears on a non-zero page.
- **Suggested Fix**: Change the loop condition to check both '(default_index + current_page * NUM_FILE_SLOTS + 1) < num_entries' and '(default_index + 1) < NUM_FILE_SLOTS' before dereferencing dir_entries.

### BUG-229 — `[HIGH]` `[logic-bug]` Shared previousButtonsWii across WPAD/WUPC/WiiDRC causes rapid tab oscillation, plus inverted ZL/ZR and modal bleed-through

- **Status**: `[ ] Open`
- **Location**: [SettingsFrame.cpp:537-688](file:///Users/kbld/WiiSXRX/Gamecube/menu/SettingsFrame.cpp#L537-L688) (`Gamecube/menu/SettingsFrame.cpp`) — `SettingsFrame::drawChildren`
- **Details**: SettingsFrame::drawChildren() shares a single previousButtonsWii[4] array across three independent input sources: WPAD (line 573), WUPC (line 624), and WiiDRC (line 651). When L/R is held on a Wii U Pro Controller or ZL/ZR on a Wii U GamePad while WPAD slot i has btns_h == 0, frame N sets previousButtonsWii[i] to the held button and switches tabs; frame N+1 hits the WPAD branch (0 ^ previousButtonsWii[i] != 0) and resets previousButtonsWii[i] to 0; frame N+2 triggers the tab switch again, oscillating tabs at ~30 Hz while held. In addition: (1) WiiDRC ZL moves right (activeSubmenu + 1) and ZR moves left (activeSubmenu - 1), inverted relative to GC/Classic L/R; (2) previousButtonsGC[4] and previousButtonsWii[4] are uninitialized in SettingsFrame::SettingsFrame(); (3) raw button polling is not suppressed while a modal MessageBox is active, allowing tab switches underneath a MessageBox and calling Focus::clearPrimaryFocus() which breaks MessageBox focus.
- **Impact**: Holding L/R on Wii U Pro Controller or ZL/ZR on Wii U GamePad rapidly cycles through all Settings tabs uncontrollably, ZL/ZR navigate backwards, and pressing L/R during a Settings MessageBox corrupts focus.
- **Suggested Fix**: Maintain separate previousButtonsWiiUPro[4] and previousButtonsWiiUGamepad[4] arrays, zero-initialize all previousButtons* arrays in SettingsFrame::SettingsFrame(), swap WIIDRC_BUTTON_ZL (previous tab) and WIIDRC_BUTTON_ZR (next tab), and skip polling when MessageBox::getInstance().getActive() is true.

### BUG-230 — `[HIGH]` `[logic-bug]` stat() called before fileBrowser_libfat_init() prevents saving settings to unmounted SD/USB devices

- **Status**: `[ ] Open`
- **Location**: [SettingsFrame.cpp:903-945](file:///Users/kbld/WiiSXRX/Gamecube/menu/SettingsFrame.cpp#L903-L945) (`Gamecube/menu/SettingsFrame.cpp`) — `Func_SaveSettingsSD / Func_SaveSettingsUSB`
- **Details**: Both Func_SaveSettingsSD() (lines 909-913) and Func_SaveSettingsUSB() (lines 931-935) call stat("sd:/wiisxrx/", &s) / stat("usb:/wiisxrx/", &s) BEFORE calling configFile_init(configFile_file) (fileBrowser_libfat_init, which mounts the SD or USB FAT filesystem). If the target device has not yet been mounted (e.g., running from SD and saving settings to USB, or running from USB/DVD and saving to SD), stat() fails and returns an error dialog before libfat ever mounts the device.
- **Impact**: Saving settings to an unmounted SD or USB device always fails with "Error opening directory sd:/wiisxrx" or "usb:/wiisxrx" even when the device and directory exist.
- **Suggested Fix**: Call configFile_init(configFile_file) before calling stat("sd:/wiisxrx/", &s) or stat("usb:/wiisxrx/", &s), matching the order used in Func_SaveButtonsSD() and Func_SaveButtonsUSB().

### BUG-231 — `[MEDIUM]` `[logic-bug]` Unbounded recursion on inactive button focus cycles and focus stranded on deactivated Prev/Next buttons

- **Status**: `[ ] Open`
- **Location**: [Button.cpp:303-337](file:///Users/kbld/WiiSXRX/Gamecube/libgui/Button.cpp#L303-L337) (`Gamecube/libgui/Button.cpp`) — `Button::updateFocus`
- **Details**: Button::updateFocus() has two focus-traversal bugs: (1) If a focused button navigates in 'direction' into a cycle of inactive buttons that wraps back to itself, 'this' still has getFocus() == true, so it enters the 'else' branch (line 319) again and recurses infinitely until stack overflow. (2) When a currently focused button is deactivated (which occurs in FileBrowserFrame.cpp:281-291 because Func_PrevPage() and Func_NextPage() disable the Prev/Next button via fileBrowserFrame_FillPage() without calling Focus::clearPrimaryFocus()), Button::updateFocus() enters the 'else' branch (line 319) without checking 'active', leaving focus stranded on the disabled button and still dispatching doClicked().
- **Impact**: Stack overflow crash on any focus cycle containing only one active (focused) button, and disabled Prev/Next buttons in FileBrowserFrame remain highlighted and clickable after reaching page 0 or the last page.
- **Suggested Fix**: Prevent cyclic recursion in Button::updateFocus() (e.g., pass the originating Component* or traverse iteratively with a stop condition when returning to the starting button), and in FileBrowserFrame.cpp call menu::Focus::getInstance().clearPrimaryFocus() in Func_PrevPage() and Func_NextPage() (or clear focus when Button::setActive(false) is called).

### BUG-232 — `[MEDIUM]` `[memory-safety]` Unchecked NULL dereference of currentFrame in Focus::updateFocus

- **Status**: `[ ] Open`
- **Location**: [FocusManager.cpp:122-123, 176-177, 206-207, 236-237](file:///Users/kbld/WiiSXRX/Gamecube/libgui/FocusManager.cpp#L122-L123) (`Gamecube/libgui/FocusManager.cpp`) — `Focus::updateFocus`
- **Details**: Focus::updateFocus() checks 'if (currentFrame)' at line 63 when initializing primaryFocusOwner (explicitly handling NULL currentFrame, which occurs during LoadingBar::showBar() at LoadingBar.cpp:67 and during Autoboot before a frame is activated). However, at lines 122-123, 176-177, 206-207, and 236-237, it unconditionally executes 'else primaryFocusOwner = currentFrame->updateFocus(focusDirection, buttonsDown);' without checking whether currentFrame is non-NULL. If currentFrame is NULL and any input state changes (e.g., async Bluetooth update to WUPC between lines 75 and 88 during LoadingBar::showBar(), or any button press while currentFrame is NULL), this dereferences NULL. Additionally, Focus::Focus() does not initialize currentFrame, previousButtonsPressed, previousButtonsWiiUPro, or previousButtonsWiiUGamepad.
- **Impact**: NULL pointer dereference crash if Focus::updateFocus() receives a button state change while currentFrame is NULL (such as during LoadingBar::showBar()).
- **Suggested Fix**: Guard all four fallbacks with 'else if (currentFrame) primaryFocusOwner = currentFrame->updateFocus(focusDirection, buttonsDown);', and initialize currentFrame and all previousButtons* arrays in Focus::Focus().

### BUG-233 — `[MEDIUM]` `[logic-bug]` Virtual method hiding: Frame::drawChildren fails to override Component::drawChildren const

- **Status**: `[ ] Open`
- **Location**: [Frame.h:39](file:///Users/kbld/WiiSXRX/Gamecube/libgui/Frame.h#L39) (`Gamecube/libgui/Frame.h`) — `Frame::drawChildren`
- **Details**: Component::drawChildren() is declared as 'virtual void drawChildren(Graphics& gfx) const;' in Component.h:45, whereas Frame::drawChildren() is declared as 'virtual void drawChildren(Graphics& gfx);' (missing const) in Frame.h:39 (and likewise in ConfigureButtonsFrame, FileBrowserFrame, and SettingsFrame). Because the cv-qualification differs, Frame::drawChildren does not override Component::drawChildren; it hides it. Calling drawChildren through a Component* or const Component& invokes the empty base stub instead of Frame::drawChildren.
- **Impact**: Polymorphic calls to Component::drawChildren() fail to dispatch to Frame or its subclasses and trigger -Woverloaded-virtual compiler warnings.
- **Suggested Fix**: Remove 'const' from Component::drawChildren(Graphics& gfx) in Component.h:45 and Component.cpp:108 (since FileBrowserFrame::drawChildren and SettingsFrame::drawChildren mutate member state), so Frame::drawChildren properly overrides it.

### BUG-234 — `[MEDIUM]` `[logic-bug]` popDepth() and popTransparency() pop before reading top(), discarding saved state and risking empty-stack UB

- **Status**: `[ ] Open`
- **Location**: [GraphicsGX.cpp:405-422, 458-475](file:///Users/kbld/WiiSXRX/Gamecube/libgui/GraphicsGX.cpp#L405-L422) (`Gamecube/libgui/GraphicsGX.cpp`) — `Graphics::popDepth / Graphics::popTransparency`
- **Details**: Graphics::popDepth() calls depthStack.pop() BEFORE reading depthStack.top() (and without checking !depthStack.empty()). Since pushDepth(d) pushes the previous depth onto depthStack, popDepth() immediately discards the saved depth and restores an older entry (or 1.0f if only one push occurred). Graphics::popTransparency() (lines 464-475) has the exact same bug, and both exhibit undefined behavior on an empty stack.
- **Impact**: Any caller of pushDepth()/popDepth() or pushTransparency()/popTransparency() gets the wrong depth/transparency restored (and UB if popped when empty).
- **Suggested Fix**: In both popDepth() and popTransparency(), check 'if (!stack.empty()) { set*(stack.top()); stack.pop(); } else { set*(1.0f); }'.

### BUG-235 — `[MEDIUM]` `[memory-safety]` NULL pointer dereference of statusIcon in InputStatusBar::drawComponent on GameCube for PADTYPE_WII

- **Status**: `[ ] Open`
- **Location**: [InputStatusBar.cpp:89, 126-235](file:///Users/kbld/WiiSXRX/Gamecube/libgui/InputStatusBar.cpp#L89) (`Gamecube/libgui/InputStatusBar.cpp`) — `InputStatusBar::drawComponent`
- **Details**: In InputStatusBar::drawComponent(), statusIcon is initialized to NULL outside the controller loop (line 89). On GameCube builds (!HW_RVL), the switch on padType[i] only handles PADTYPE_GAMECUBE and PADTYPE_NONE (PADTYPE_WII is compiled out under #ifdef HW_RVL), while GamecubeMain.cpp:157-158 still accepts PADTYPE_WII (2) from settingsRX.cfg without #ifdef HW_RVL. If padType[0] is PADTYPE_WII (or any unexpected value) on GameCube, statusIcon remains NULL and line 234 dereferences NULL via statusIcon->activateImage(GX_TEXMAP0).
- **Impact**: Crash (NULL pointer dereference) on the main menu on GameCube if settingsRX.cfg specifies PADTYPE_WII or an out-of-range padType.
- **Suggested Fix**: Add a default case in the padType[i] switch (or check 'if (statusIcon)' before calling activateImage) that falls back to IMAGE_CONTROLLER_EMPTY.

### BUG-236 — `[MEDIUM]` `[logic-bug]` Fading modal MessageBox exits without calling deactivate(), stranding Focus and Cursor

- **Status**: `[ ] Open`
- **Location**: [MessageBox.cpp:124-158, 243-251](file:///Users/kbld/WiiSXRX/Gamecube/libgui/MessageBox.cpp#L124-L158) (`Gamecube/libgui/MessageBox.cpp`) — `MessageBox::drawMessageBox`
- **Details**: In MessageBox::setMessage(), when string contains "Autobooting" (lines 124-135), it saves currentCursorFrame/currentFocusFrame, redirects Cursor and Focus to the MessageBox, sets messageFade = 1.0f, and loops in Gui::draw(). When the fade completes in drawMessageBox() (line 250), it executes 'if (!(messageFade > 0.0f)) messageBoxActive = false;' directly WITHOUT calling deactivate(). As a result, currentCursorFrame and currentFocusFrame are never restored and Focus/Cursor remain attached to the inactive MessageBox.
- **Impact**: Cursor and Focus remain stuck on the invisible MessageBox after an Autobooting message fades out, breaking menu input unless a caller explicitly calls setActiveFrame() afterward.
- **Suggested Fix**: Call deactivate() instead of setting 'messageBoxActive = false' directly at line 250 when currentCursorFrame or currentFocusFrame was saved (or call deactivate() unconditionally when fading ends, since deactivate() already checks 'if (currentCursorFrame)' and 'if (currentFocusFrame)' and handles fadeMessage safely when both are NULL).

### BUG-237 — `[MEDIUM]` `[logic-bug]` Func_LoadSave clears dirty flags on failed load and displays wrong slot name for Slot B

- **Status**: `[ ] Open`
- **Location**: [CurrentRomFrame.cpp:257-262](file:///Users/kbld/WiiSXRX/Gamecube/menu/CurrentRomFrame.cpp#L257-L262) (`Gamecube/menu/CurrentRomFrame.cpp`) — `Func_LoadSave`
- **Details**: In CurrentRomFrame::Func_LoadSave(), line 262 unconditionally sets 'mcd1Written = mcd2Written = false;' even when result == 0 (no memory card saves found on the selected device). If a user has unsaved progress in memory card RAM and clicks 'Load MemCards' when no save file exists on the selected device, the dirty flags are cleared without loading anything, causing subsequent 'Save MemCards' attempts to report 'Nothing to save'. Additionally, line 258 has a copy-paste typo displaying 'slot A' instead of 'slot B' for NATIVESAVEDEVICE_CARDB.
- **Impact**: Unsaved memory card progress cannot be saved afterward if a user attempts to load from a device with no existing saves; wrong slot name displayed for Slot B.
- **Suggested Fix**: Only clear mcd1Written/mcd2Written when LoadMcd() succeeds (individually per card, or inside 'if (result)'), and fix the NATIVESAVEDEVICE_CARDB message at line 258 to say 'slot B'.

### BUG-238 — `[MEDIUM]` `[logic-bug]` Always-true array check 'else if (dir->name)' makes fallback dead code and lacks NULL/empty check

- **Status**: `[ ] Open`
- **Location**: [FileBrowserFrame.cpp:392-395](file:///Users/kbld/WiiSXRX/Gamecube/menu/FileBrowserFrame.cpp#L392-L395) (`Gamecube/menu/FileBrowserFrame.cpp`) — `fileBrowserFrame_Error`
- **Details**: In fileBrowserFrame_Error(), line 392 checks 'else if(dir->name)'. Because dir->name is a fixed-size char[128] array member of fileBrowser_file, its address is always non-NULL (producing a -Waddress compiler warning), making the fallback 'else strcpy(feedback_string, "An error occured")' dead code. If dir itself is NULL it crashes on dereference, and if dir->name is an empty string it prints 'Error opening directory ""'.
- **Impact**: Unreachable fallback error path, potential NULL dereference if dir is NULL, and broken error string if dir->name is empty.
- **Suggested Fix**: Change line 392 to 'else if (dir && dir->name[0] != '\0')'.

### BUG-239 — `[MEDIUM]` `[memory-safety]` Missing NUL-termination after strncpy of AutobootPath into fileBrowser_file::name

- **Status**: `[ ] Open`
- **Location**: [LoadRomFrame.cpp:140-144, 187-191](file:///Users/kbld/WiiSXRX/Gamecube/menu/LoadRomFrame.cpp#L140-L144) (`Gamecube/menu/LoadRomFrame.cpp`) — `Func_LoadFromSD / Func_LoadFromUSB`
- **Details**: Func_LoadFromSD() (line 142) and Func_LoadFromUSB() (line 189) copy AutobootPath (char[1024]) into isoFile_topLevel->name (char[128]) using 'strncpy(isoFile_topLevel->name, AutobootPath, sizeof(isoFile_topLevel->name));' without explicitly setting the last byte to '\0'. If AutobootPath is 128 bytes or longer, isoFile_topLevel->name is left unterminated, causing subsequent opendir()/sprintf()/strlen() calls to read past the end of the buffer. Additionally, this overwrites the static topLevel_libfat_Default.name / topLevel_libfat_USB.name buffer for the remainder of the session.
- **Impact**: Out-of-bounds read on isoFile_topLevel->name when an autoboot path is >= 128 characters, and permanently alters the default ISO directory path after autoboot.
- **Suggested Fix**: Explicitly NUL-terminate 'isoFile_topLevel->name[sizeof(isoFile_topLevel->name) - 1] = '\0';' (or copy into a local fileBrowser_file struct rather than mutating the static top-level struct).

### BUG-240 — `[MEDIUM]` `[logic-bug]` Func_ExecuteBios leaves hasLoadedISO true after SysClose() when SysInit() fails

- **Status**: `[ ] Open`
- **Location**: [SettingsFrame.cpp:878-887](file:///Users/kbld/WiiSXRX/Gamecube/menu/SettingsFrame.cpp#L878-L887) (`Gamecube/menu/SettingsFrame.cpp`) — `Func_ExecuteBios`
- **Details**: In SettingsFrame::Func_ExecuteBios(), if hasLoadedISO is true, line 880 calls SysClose() to tear down the running emulator state. If SysInit() then fails (< 0) at line 884, the function displays an error message and returns early without resetting hasLoadedISO to FALSE (or reinitializing the system). The menu continues treating an ISO as loaded even though the PSX core/plugins have been shut down.
- **Impact**: Subsequent 'Play Game' or 'Current CD' actions operate on a closed/uninitialized emulator state after a failed Execute BIOS attempt.
- **Suggested Fix**: Set hasLoadedISO = FALSE when SysClose() is called (or on SysInit() failure), and call Func_SetPlayGame() so the main menu reflects that no game is currently initialized.

### BUG-241 — `[LOW]` `[logic-bug]` Graphics::drawRect draws only 3 of 4 edges due to 4-vertex GX_LINESTRIP

- **Status**: `[ ] Open`
- **Location**: [GraphicsGX.cpp:294-310](file:///Users/kbld/WiiSXRX/Gamecube/libgui/GraphicsGX.cpp#L294-L310) (`Gamecube/libgui/GraphicsGX.cpp`) — `Graphics::drawRect`
- **Details**: Graphics::drawRect() calls GX_Begin(GX_LINESTRIP, GX_VTXFMT0, 4) and emits the 4 corners (x,y) -> (x+w,y) -> (x+w,y+h) -> (x,y+h). A 4-vertex GX_LINESTRIP draws only 3 line segments, leaving the left vertical edge from (x,y+h) back to (x,y) undrawn.
- **Impact**: Any rectangle drawn with Graphics::drawRect() is missing its fourth side.
- **Suggested Fix**: Pass vertex count 5 to GX_Begin(GX_LINESTRIP, GX_VTXFMT0, 5) and repeat the starting vertex (x, y) at the end to close the rectangle.

### BUG-242 — `[LOW]` `[resource-leak]` Uninitialized gfx in Gui constructor and unfreed 256 KB gpfifo in Graphics::init

- **Status**: `[ ] Open`
- **Location**: [Gui.cpp:41-59](file:///Users/kbld/WiiSXRX/Gamecube/libgui/Gui.cpp#L41-L59) (`Gamecube/libgui/Gui.cpp`) — `Gui::setVmode`
- **Details**: Gui::Gui() does not initialize gfx to NULL, Gui::setVmode() assigns 'gfx = new Graphics(vmode);' without freeing any prior instance, and Graphics::init() (GraphicsGX.cpp:113) allocates a 256 KB GX FIFO buffer via 'memalign(32, DEFAULT_FIFO_SIZE)' into a local pointer that is never stored or freed in Graphics::~Graphics().
- **Impact**: 256 KB GX FIFO leak on Graphics destruction (and Graphics leak if setVmode() is called more than once).
- **Suggested Fix**: Initialize gfx(NULL) in Gui::Gui(), delete gfx before reallocating in Gui::setVmode(), and store gpfifo as a member of Graphics so Graphics::~Graphics() can free it after GX_AbortFrame()/GX_DrawDone().

### BUG-243 — `[LOW]` `[logic-bug]` Parameter shadows member fontColor in IplFont::drawInit

- **Status**: `[ ] Open`
- **Location**: [IPLFont.cpp:201, 250, 334](file:///Users/kbld/WiiSXRX/Gamecube/libgui/IPLFont.cpp#L201) (`Gamecube/libgui/IPLFont.cpp`) — `IplFont::drawInit`
- **Details**: IplFont::drawInit(GXColor fontColor) takes a parameter named 'fontColor' that shadows the member variable IplFont::fontColor (IPLFont.h:70). Line 250 passes the parameter to GX_SetTevColor(GX_TEVREG1, fontColor) but never assigns this->fontColor = fontColor. As a result, IplFont::drawString() (line 334) sends stale/zeroed this->fontColor via GX_Color4u8() (currently masked visually only because TEV stage 0 reads GX_CC_C1/GX_CA_A1 instead of vertex color).
- **Impact**: this->fontColor remains stale/uninitialized across drawInit() calls unless setColor() is explicitly called.
- **Suggested Fix**: Assign 'this->fontColor = fontColor;' inside IplFont::drawInit() (or rename the parameter to fontColour as in setColor()).

### BUG-244 — `[LOW]` `[toolchain-compat]` Functions IsWiiU and IsWiiUFastCPU placed outside INPUTMANAGER_H include guard

- **Status**: `[ ] Open`
- **Location**: [InputManager.h:59-70](file:///Users/kbld/WiiSXRX/Gamecube/libgui/InputManager.h#L59-L70) (`Gamecube/libgui/InputManager.h`) — `IsWiiU / IsWiiUFastCPU`
- **Details**: The '#endif' closing the '#ifndef INPUTMANAGER_H' include guard is placed on line 59, BEFORE 'extern bool isWiiVC;' and the definitions of 'static inline bool IsWiiU(void)' and 'static inline bool IsWiiUFastCPU(void)' on lines 61-69. Including InputManager.h twice in the same translation unit causes redefinition compilation errors.
- **Impact**: Compilation failure if InputManager.h is ever included more than once (directly or transitively) in any translation unit.
- **Suggested Fix**: Move '#endif' from line 59 to the end of the file (after line 69).

### BUG-245 — `[LOW]` `[logic-bug]` Duplicate overlapping drawString and drawStringWrap of CdromLabel in InputStatusBar

- **Status**: `[ ] Open`
- **Location**: [InputStatusBar.cpp:109-111](file:///Users/kbld/WiiSXRX/Gamecube/libgui/InputStatusBar.cpp#L109-L111) (`Gamecube/libgui/InputStatusBar.cpp`) — `InputStatusBar::drawComponent`
- **Details**: InputStatusBar::drawComponent() calls IplFont::drawString() at line 110 to draw CdromLabel unwrapped at (box_x + 15, text_y), and then on the very next line (111) calls IplFont::drawStringWrap() on the exact same buffer at the exact same (box_x + 15, text_y) coordinates. This draws the first line of the CD-ROM label twice and renders unwrapped text extending beyond the wrap width.
- **Impact**: Garbled/overlapping CD-ROM label text in the main menu status bar whenever a game is loaded.
- **Suggested Fix**: Remove the redundant IplFont::getInstance().drawString() call at line 110 and rely solely on drawStringWrap() at line 111.

### BUG-246 — `[LOW]` `[memory-safety]` MenuContext destructor deletes frames without unregistering them from Gui, Focus, and Cursor

- **Status**: `[ ] Open`
- **Location**: [MenuContext.cpp:64-74](file:///Users/kbld/WiiSXRX/Gamecube/menu/MenuContext.cpp#L64-L74) (`Gamecube/menu/MenuContext.cpp`) — `MenuContext::~MenuContext`
- **Details**: MenuContext::MenuContext() registers all 7 frames with Gui::getInstance().addFrame(...) (lines 49-55) and sets Focus and Cursor currentFrame (lines 121-122). MenuContext::~MenuContext() deletes all 7 frame objects without calling Gui::getInstance().removeFrame(...) or clearing Focus/Cursor currentFrame, leaving dangling Frame* pointers in Gui::frameList, Focus, and Cursor.
- **Impact**: Dangling pointers in Gui, Focus, and Cursor singletons upon MenuContext destruction.
- **Suggested Fix**: Call Focus::getInstance().setCurrentFrame(NULL), Cursor::getInstance().setCurrentFrame(NULL), and Gui::getInstance().removeFrame(...) for each frame before deleting them in MenuContext::~MenuContext().

---
