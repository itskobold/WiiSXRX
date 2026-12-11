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
void MixXA(void)
{
	int i;
	unsigned long XALastVal = 0;
	int leftvol =iLeftXAVol;
	int rightvol=iRightXAVol;
	int *ssuml=SSumL;
	int *ssumr=SSumR;
	
	for(i=0;i<NSSIZE && XAPlay!=XAFeed;i++)
	{
		XALastVal=*XAPlay++;
		if(XAPlay==XAEnd) XAPlay=XAStart;
		(*ssuml++)+=(((short)(XALastVal&0xffff))       * leftvol)/32768;
		(*ssumr++)+=(((short)((XALastVal>>16)&0xffff)) * rightvol)/32768;
	}
	
	if(XAPlay==XAFeed && XARepeat)
	{
		XARepeat--;
		for(;i<NSSIZE;i++)
		{
			(*ssuml++)+=(((short)(XALastVal&0xffff))       * leftvol)/32768;
			(*ssumr++)+=(((short)((XALastVal>>16)&0xffff)) * rightvol)/32768;
		}
	}
}

// FEED XA 
void FeedXA(xa_decode_t *xap)
{
	int sinc,spos,i,iSize;
	
	if(!bSPUIsOpen || !XAStart) return;
	if(xap->freq <= 0 || xap->nsamples <= 0 || xap->nsamples > 4032) return;
	
	xapGlobal = xap;                                      // store info for save states
	XARepeat  = 100;                                      // set up repeat
	
	iSize=((44100*xap->nsamples)/xap->freq);              // get size
	if(iSize <= 0) return;                                // none? bye
	
	// no room left in the ring (it is full when XAFeed is just behind XAPlay)?
	if(XAFeed+1==XAPlay || (XAFeed+1==XAEnd && XAPlay==XAStart)) return;
	
	spos=0x10000L;
	sinc = (xap->nsamples << 16) / iSize;                 // calc freq by num / size
	
	if(xap->stereo)
	{
		short * pS=xap->pcm;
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
		unsigned short * pS=(unsigned short *)xap->pcm;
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
