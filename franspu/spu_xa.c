////////////////////////////////////////////////////////////////////////
// XA GLOBALS
////////////////////////////////////////////////////////////////////////

#include "franspu.h"

xa_decode_t   * xapGlobal=0;

unsigned long * XAFeed  = NULL;
unsigned long * XAPlay  = NULL;
unsigned long * XAStart = NULL;
unsigned long * XAEnd   = NULL;
unsigned long   XARepeat  = 0;

int             iLeftXAVol  = 32767;
int             iRightXAVol = 32767;

// MIX XA 
void MixXA(short *cdL, short *cdR)
{
	int i;
	unsigned long XALastVal = 0;
	int leftvol =iLeftXAVol;
	int rightvol=iRightXAVol;
	int *ssuml=SSumL;
	int *ssumr=SSumR;
	
	for(i=0;i<NSSIZE && XAPlay!=XAFeed;i++)
	{
		short l, r;
		XALastVal=*XAPlay++;
		if(XAPlay==XAEnd) XAPlay=XAStart;
		l = (short)(XALastVal&0xffff);
		r = (short)((XALastVal>>16)&0xffff);
		if(cdL) cdL[i] = l;
		if(cdR) cdR[i] = r;
		(*ssuml++)+=(l * leftvol)/32768;
		(*ssumr++)+=(r * rightvol)/32768;
	}
	
	if(XAPlay==XAFeed && XARepeat)
	{
		short l = (short)(XALastVal&0xffff);
		short r = (short)((XALastVal>>16)&0xffff);
		XARepeat--;
		for(;i<NSSIZE;i++)
		{
			if(cdL) cdL[i] = l;
			if(cdR) cdR[i] = r;
			(*ssuml++)+=(l * leftvol)/32768;
			(*ssumr++)+=(r * rightvol)/32768;
		}
	}
	for(;i<NSSIZE;i++)
	{
		if(cdL) cdL[i] = 0;
		if(cdR) cdR[i] = 0;
	}
}

// queues nsamples samples (pairs if stereo) played at freq Hz into the ring
static void FeedPCM(int freq, int nsamples, int stereo, short *pcm)
{
	int sinc,spos,i,iSize;
	
	XARepeat  = 100;                                      // set up repeat
	
	iSize=((44100*nsamples)/freq);                        // get size
	if(iSize <= 0) return;                                // none? bye
	
	// no room left in the ring (it is full when XAFeed is just behind XAPlay)?
	if(XAFeed+1==XAPlay || (XAFeed+1==XAEnd && XAPlay==XAStart)) return;
	
	spos=0x10000L;
	sinc = (nsamples << 16) / iSize;                      // calc freq by num / size
	
	if(stereo)
	{
		short * pS=pcm;
		unsigned long l=0;
		
		for(i=0;i<iSize;i++)
		{
			while(spos>=0x10000L)
			{
				// MixXA wants left in the low half, right in the high half
				l = (unsigned long)(unsigned short)pS[0] |
				    ((unsigned long)(unsigned short)pS[1] << 16);
				pS += 2;
				spos -= 0x10000L;
			}
			
			*XAFeed++=l;
			
			if(XAFeed==XAEnd)
				XAFeed=XAStart;
			if(XAFeed==XAPlay) 
			{
				// full: step back so the ring doesn't look empty
				XAFeed = (XAPlay!=XAStart) ? (XAPlay-1) : (XAEnd-1);
				break;
			}
			
			spos += sinc;
		}
	}
	else
	{
		unsigned short * pS=(unsigned short *)pcm;
		short s=0;
		
		for(i=0;i<iSize;i++)
		{
			while(spos>=0x10000L)
			{
				s = *pS++;
				spos -= 0x10000L;
			}
			unsigned long l=(unsigned short)s;
			
			*XAFeed++=(l|(l<<16));
			
			if(XAFeed==XAEnd)
				XAFeed=XAStart;
			if(XAFeed==XAPlay) 
			{
				// full: step back so the ring doesn't look empty
				XAFeed = (XAPlay!=XAStart) ? (XAPlay-1) : (XAEnd-1);
				break;
			}
			
			spos += sinc;
		}
	}
}

// FEED XA 
void FeedXA(xa_decode_t *xap)
{
	if(!bSPUIsOpen || !XAStart) return;
	if(xap->freq <= 0 || xap->nsamples <= 0 || xap->nsamples > 4032) return;
	
	xapGlobal = xap;                                      // store info for save states
	FeedPCM(xap->freq, xap->nsamples, xap->stereo, xap->pcm);
}

// CD AUDIO
//
// The emulated drive hands over one sector (588 stereo samples, 16-bit
// little endian, 44100 Hz) each 1/75 s of emulated time. It goes through
// the XA ring, which the mixer drains in real time. The two clocks differ a
// little (the frame limiter follows the TV, not the PSX), so the ring is
// held between two levels by playing a sector a little faster or slower.

#define CDDA_LOW   4096   // samples queued: below this, stretch
#define CDDA_HIGH  8192   //                 above this, squeeze

#define CDDA_SAMPLES 588  // stereo samples in one sector

static short cddaPcm[CDDA_SAMPLES * 2];

static int XAQueued(void)
{
	if(XAFeed >= XAPlay) return XAFeed - XAPlay;
	return (XAEnd - XAPlay) + (XAFeed - XAStart);
}

void FRAN_SPU_playCDDAchannel(short *pcm, int bytes)
{
	int i, n, queued, freq;

	if(!bSPUIsOpen || !XAStart || !pcm || bytes <= 0) return;
	n = bytes / 4;
	if(n > CDDA_SAMPLES) n = CDDA_SAMPLES;

	queued = XAQueued();
	if(queued == 0)
	{	// starting (or starved): queue some silence first, so the ring
		// doesn't run dry between two frames
		memset(cddaPcm, 0, sizeof(cddaPcm));
		for(i = 0; i < 8 && XAQueued() < CDDA_LOW; i++)
			FeedPCM(44100, CDDA_SAMPLES, 1, cddaPcm);
		queued = XAQueued();
	}

	for(i = 0; i < n * 2; i++)
		cddaPcm[i] = (short)__builtin_bswap16((unsigned short)pcm[i]);
	if(queued < CDDA_LOW / 2)           freq = 43218; // -2%
	else if(queued < CDDA_LOW)          freq = 43880; // -0.5%
	else if(queued > CDDA_HIGH * 3 / 2) freq = 44982; // +2%
	else if(queued > CDDA_HIGH)         freq = 44320; // +0.5%
	else                                freq = 44100;
	FeedPCM(freq, n, 1, cddaPcm);
}
