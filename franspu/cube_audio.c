//cube_audio.c AUDIO output via libOGC

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version. See also the license.txt file for *
 *   additional informations.                                              *
 *                                                                         *
 ***************************************************************************/
#include "franspu.h"
#include "../psxcommon.h"

////////////////////////////////////////////////////////////////////////
// cube audio globals
////////////////////////////////////////////////////////////////////////
#include "../Gamecube/DEBUG.h"
#include <aesndlib.h>
#include <ogc/irq.h>


char audioEnabled;

static const u32 freq = 44100;
extern unsigned int iVolume; 
static AESNDPB* voice = NULL;

/* Ring of buffers queued for the DSP. aesnd_callback runs in interrupt
 * context, so the main thread only touches the ring with interrupts off. */
#define NUM_BUFFERS 4
static volatile struct { void* buffer; u32 len; } buffers[NUM_BUFFERS];
static volatile u32 fill_buffer, play_buffer;

static void aesnd_callback(AESNDPB* voice, u32 state);
void RemoveSound(void);

void SetVolume(void)
{
	// iVolume goes 1 (loudest) - 4 (lowest); volume goes 255-64
	u16 volume = (4 - iVolume + 1) * 64 - 1;
	if (voice) AESND_SetVoiceVolume(voice, volume, volume);
}

////////////////////////////////////////////////////////////////////////
// SETUP SOUND
////////////////////////////////////////////////////////////////////////

void SetupSound(void)
{
	u32 level;
	int i;

	if (voice) RemoveSound(); // never leak a voice when reopened

	level = IRQ_Disable();
	for (i = 0; i < NUM_BUFFERS; i++) {
		buffers[i].buffer = NULL;
		buffers[i].len = 0;
	}
	fill_buffer = play_buffer = 0;
	IRQ_Restore(level);

	voice = AESND_AllocateVoice(aesnd_callback);
	if (!voice) return; // no voice: run without sound
	AESND_SetVoiceFormat(voice, iDisStereo ? VOICE_MONO16 : VOICE_STEREO16);
	AESND_SetVoiceFrequency(voice, freq);
	SetVolume();
	AESND_SetVoiceStream(voice, true);
}

////////////////////////////////////////////////////////////////////////
// REMOVE SOUND
////////////////////////////////////////////////////////////////////////

void RemoveSound(void)
{
	if (voice) {
		AESND_SetVoiceStop(voice, true);
		AESND_FreeVoice(voice);
		voice = NULL;
	}
}

////////////////////////////////////////////////////////////////////////
// GET BYTES BUFFERED
////////////////////////////////////////////////////////////////////////

unsigned long SoundGetBytesBuffered(void)
{
	// only the buffers queued and not yet handed to the DSP
	unsigned long bytes_buffered = 0;
	u32 i, level;

	level = IRQ_Disable();
	for (i = play_buffer; i != fill_buffer; i = (i + 1) % NUM_BUFFERS)
		bytes_buffered += buffers[i].len;
	IRQ_Restore(level);
	
	return bytes_buffered;
}

static void aesnd_callback(AESNDPB* voice, u32 state){
	if(state == VOICE_STATE_STREAM) {
		if(play_buffer != fill_buffer) {
			AESND_SetVoiceBuffer(voice,
					(void*)buffers[play_buffer].buffer, buffers[play_buffer].len);
			play_buffer = (play_buffer + 1) % NUM_BUFFERS;
		}
	}
}

////////////////////////////////////////////////////////////////////////
// FEED SOUND DATA
////////////////////////////////////////////////////////////////////////
/* Returns 1 if the buffer was queued (and must not be touched until
 * played), 0 if it was dropped. */
int SoundFeedStreamData(unsigned char* pSound,long lBytes)
{
	u32 level;

	if(!audioEnabled || !voice || !pSound || lBytes <= 0) return 0;
	
	level = IRQ_Disable();
	if ((fill_buffer + 1) % NUM_BUFFERS == play_buffer) {
		// ring full: drop this buffer rather than overwrite a queued one
		IRQ_Restore(level);
		return 0;
	}
	buffers[fill_buffer].buffer = pSound;
	buffers[fill_buffer].len = lBytes;
	fill_buffer = (fill_buffer + 1) % NUM_BUFFERS;
	IRQ_Restore(level);
	
	AESND_SetVoiceStop(voice, false);
	return 1;
}

void pauseAudio(void){
	AESND_Pause(true);
}

void resumeAudio(void){
	AESND_Pause(false);
}
