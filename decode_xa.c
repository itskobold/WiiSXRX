/***************************************************************************
 *   Copyright (C) 2007 Ryan Schultz, PCSX-df Team, PCSX team              *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, write to the                         *
 *   Free Software Foundation, Inc.,                                       *
 *   51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.           *
 ***************************************************************************/

/* 
* XA audio decoding functions (Kazzuya).
*/

#include "decode_xa.h"

#define _FIXED

#define NOT(_X_)				(!(_X_))
#define XACLAMP(_X_,_MI_,_MA_)	{if(_X_<_MI_)_X_=_MI_;if(_X_>_MA_)_X_=_MA_;}

#define SH	4
#define SHC	10

//============================================
//===  ADPCM DECODING ROUTINES
//============================================

#ifndef _FIXED
static float K0[4] = {
    0.0,
    0.9375,
    1.796875,
    1.53125
};

static float K1[4] = {
    0.0,
    0.0,
    -0.8125,
    -0.859375
};
#else
static int K0[4] = {
	0.0       * (1<<SHC),
	0.9375    * (1<<SHC),
	1.796875  * (1<<SHC),
	1.53125   * (1<<SHC)
};
 
static int K1[4] = {
	0.0       * (1<<SHC),
	0.0       * (1<<SHC),
	-0.8125   * (1<<SHC),
	-0.859375 * (1<<SHC)
};
#endif

#define BLKSIZ 28       /* block size (32 - 4 nibbles) */

//===========================================
void ADPCM_InitDecode(ADPCM_Decode_t *decp) {
	decp->y0 = 0;
	decp->y1 = 0;
}

//===========================================
#ifndef _FIXED
#define IK0(fid)	((int)((-K0[fid]) * (1<<SHC)))
#define IK1(fid)	((int)((-K1[fid]) * (1<<SHC)))
#else
#define IK0(fid)	(-K0[fid])
#define IK1(fid)	(-K1[fid])
#endif

/* Decodes one 28-sample sound unit. raw[] holds the samples already
 * placed in the top bits of a 16-bit word (4-bit: nibble << 12,
 * 8-bit: byte << 8). */
static __inline void ADPCM_DecodeUnit( ADPCM_Decode_t *decp, u8 filter_range, const s16 *raw, short *destp, int inc ) {
	int i;
	int range, filterid;
	s32 fy0, fy1;

	filterid = (filter_range >>  4) & 0x03; // only 4 filters exist
	range    = (filter_range >>  0) & 0x0f;
	if (range > 12) range = 9;              // reserved shift values

	fy0 = decp->y0;
	fy1 = decp->y1;

	for (i = 0; i < BLKSIZ; i++) {
		s32 x = ((s32)raw[i] >> range) * (1 << SH);

		x -= (IK0(filterid) * fy0 + (IK1(filterid) * fy1)) >> SHC;
		// the clamped value is what feeds the filter history
		XACLAMP( x, -32768 * (1 << SH), 32767 * (1 << SH) );
		fy1 = fy0; fy0 = x;
		*destp = x >> SH; destp += inc;
	}
	decp->y0 = fy0;
	decp->y1 = fy1;
}

/* 4-bit unit u (0..7): nibble (u & 1) of byte (u >> 1) of each 32-bit word */
static __inline void ADPCM_DecodeUnit4( ADPCM_Decode_t *decp, u8 filter_range, const u8 *datap, int unit, short *destp, int inc ) {
	s16 raw[BLKSIZ];
	int k;
	const u8 *p = datap + (unit >> 1);
	int shift = (unit & 1) ? 4 : 0;

	for (k = 0; k < BLKSIZ; k++, p += 4)
		raw[k] = (s16)(u16)(((p[0] >> shift) & 0x0f) << 12);
	ADPCM_DecodeUnit(decp, filter_range, raw, destp, inc);
}

/* 8-bit unit u (0..3): byte u of each 32-bit word */
static __inline void ADPCM_DecodeUnit8( ADPCM_Decode_t *decp, u8 filter_range, const u8 *datap, int unit, short *destp, int inc ) {
	s16 raw[BLKSIZ];
	int k;
	const u8 *p = datap + unit;

	for (k = 0; k < BLKSIZ; k++, p += 4)
		raw[k] = (s16)(u16)(p[0] << 8);
	ADPCM_DecodeUnit(decp, filter_range, raw, destp, inc);
}

//===========================================
static void xa_decode_data( xa_decode_t *xdp, unsigned char *srcp ) {
	const u8    *sound_groupsp;
	const u8    *sound_datap;
	int         j, u;
	short		*destp;
	int         units = (xdp->nbits == 8) ? 4 : 8;

	destp = xdp->pcm;

	// 18 sound groups of 128 bytes: 16 bytes of unit parameters (unit u
	// at byte 4 + u) and 28 words of sample data
	for (j=0; j < 18; j++) {
		sound_groupsp = srcp + j * 128;
		sound_datap = sound_groupsp + 16;

		for (u = 0; u < units; u += 2) {
			u8 p0 = sound_groupsp[4 + u];
			u8 p1 = sound_groupsp[4 + u + 1];

			if (xdp->stereo) {
				// even units are left, odd units right
				if (units == 4) {
					ADPCM_DecodeUnit8( &xdp->left,  p0, sound_datap, u,     destp+0, 2 );
					ADPCM_DecodeUnit8( &xdp->right, p1, sound_datap, u + 1, destp+1, 2 );
				} else {
					ADPCM_DecodeUnit4( &xdp->left,  p0, sound_datap, u,     destp+0, 2 );
					ADPCM_DecodeUnit4( &xdp->right, p1, sound_datap, u + 1, destp+1, 2 );
				}
				destp += 28*2;
			} else {
				if (units == 4) {
					ADPCM_DecodeUnit8( &xdp->left, p0, sound_datap, u,     destp,      1 );
					ADPCM_DecodeUnit8( &xdp->left, p1, sound_datap, u + 1, destp + 28, 1 );
				} else {
					ADPCM_DecodeUnit4( &xdp->left, p0, sound_datap, u,     destp,      1 );
					ADPCM_DecodeUnit4( &xdp->left, p1, sound_datap, u + 1, destp + 28, 1 );
				}
				destp += 28*2;
			}
		}
	}
}

//============================================
//===  XA SPECIFIC ROUTINES
//============================================
typedef struct {
u8  filenum;
u8  channum;
u8  submode;
u8  coding;

u8  filenum2;
u8  channum2;
u8  submode2;
u8  coding2;
} xa_subheader_t;

#define SUB_SUB_EOF     (1<<7)  // end of file
#define SUB_SUB_RT      (1<<6)  // real-time sector
#define SUB_SUB_FORM    (1<<5)  // 0 form1  1 form2
#define SUB_SUB_TRIGGER (1<<4)  // used for interrupt
#define SUB_SUB_DATA    (1<<3)  // contains data
#define SUB_SUB_AUDIO   (1<<2)  // contains audio
#define SUB_SUB_VIDEO   (1<<1)  // contains video
#define SUB_SUB_EOR     (1<<0)  // end of record

#define AUDIO_CODING_GET_STEREO(_X_)    ( (_X_) & 3)
#define AUDIO_CODING_GET_FREQ(_X_)      (((_X_) >> 2) & 3)
#define AUDIO_CODING_GET_BPS(_X_)       (((_X_) >> 4) & 3)
#define AUDIO_CODING_GET_EMPHASIS(_X_)  (((_X_) >> 6) & 1)

#define SUB_UNKNOWN 0
#define SUB_VIDEO   1
#define SUB_AUDIO   2

//============================================
static int parse_xa_audio_sector( xa_decode_t *xdp, 
								  xa_subheader_t *subheadp,
								  unsigned char *sectorp,
								  int is_first_sector ) {
    if ( is_first_sector ) {
		switch ( AUDIO_CODING_GET_FREQ(subheadp->coding) ) {
			case 0: xdp->freq = 37800;   break;
			case 1: xdp->freq = 18900;   break;
			default: xdp->freq = 0;      break;
		}
		switch ( AUDIO_CODING_GET_BPS(subheadp->coding) ) {
			case 0: xdp->nbits = 4; break;
			case 1: xdp->nbits = 8; break;
			default: xdp->nbits = 0; break;
		}
		switch ( AUDIO_CODING_GET_STEREO(subheadp->coding) ) {
			case 0: xdp->stereo = 0; break;
			case 1: xdp->stereo = 1; break;
			default: xdp->stereo = 0; break;
		}

		if ( xdp->freq == 0 || xdp->nbits == 0 )
			return -1;

		ADPCM_InitDecode( &xdp->left );
		ADPCM_InitDecode( &xdp->right );

		// 18 groups of 8 (4-bit) or 4 (8-bit) units of 28 samples
		xdp->nsamples = 18 * 28 * (xdp->nbits == 4 ? 8 : 4);
		if (xdp->stereo == 1) xdp->nsamples /= 2;
    }
	if ( xdp->freq == 0 || xdp->nbits == 0 )
		return -1;
	xa_decode_data( xdp, sectorp );

	return 0;
}

//================================================================
//=== THIS IS WHAT YOU HAVE TO CALL
//=== xdp              - structure were all important data are returned
//=== sectorp          - data in input
//=== pcmp             - data in output
//=== is_first_sector  - 1 if it's the 1st sector of the stream
//===                  - 0 for any other successive sector
//=== return -1 if error
//================================================================
s32 xa_decode_sector( xa_decode_t *xdp,
					   unsigned char *sectorp, int is_first_sector ) {
	if (parse_xa_audio_sector(xdp, (xa_subheader_t *)sectorp, sectorp + sizeof(xa_subheader_t), is_first_sector))
		return -1;

	return 0;
}

/* EXAMPLE:
"nsamples" is the number of 16 bit samples
every sample is 2 bytes in mono and 4 bytes in stereo

xa_decode_t	xa;

	sectorp = read_first_sector();
	xa_decode_sector( &xa, sectorp, 1 );
	play_wave( xa.pcm, xa.freq, xa.nsamples );

	while ( --n_sectors )
	{
		sectorp = read_next_sector();
		xa_decode_sector( &xa, sectorp, 0 );
		play_wave( xa.pcm, xa.freq, xa.nsamples );
	}
*/
