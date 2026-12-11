#include "franspu.h"

/* SPU RAM is 512 KB; the transfer address wraps around inside it and
 * is always kept even and in range before it's used. */
#define SPU_RAM_SIZE 0x80000

// READ DMA (one value)
unsigned short  FRAN_SPU_readDMA(void)
{
	unsigned short s;
	spuAddr &= (SPU_RAM_SIZE - 2);
 	s=LE2HOST16(spuMem[spuAddr>>1]);
 	spuAddr+=2;
 	if(spuAddr>=SPU_RAM_SIZE) spuAddr=0;
 	return s;
}

// READ DMA (many values)
void  FRAN_SPU_readDMAMem(unsigned short * pusPSXMem,int iSize)
{
	unsigned long bytes;

	if (pusPSXMem == NULL || iSize <= 0) return;
	bytes = (unsigned long)iSize << 1;
	spuAddr &= (SPU_RAM_SIZE - 2);
	while (bytes > 0)
	{
		unsigned long chunk = SPU_RAM_SIZE - spuAddr;
		if (chunk > bytes) chunk = bytes;
		memcpy(pusPSXMem, &spuMem[spuAddr>>1], chunk);
		pusPSXMem += chunk >> 1;
		bytes -= chunk;
		spuAddr = (spuAddr + chunk) & (SPU_RAM_SIZE - 2);
	}
}

// WRITE DMA (one value)
void  FRAN_SPU_writeDMA(unsigned short val)
{
	spuAddr &= (SPU_RAM_SIZE - 2);
 	spuMem[spuAddr>>1] = HOST2LE16(val);
 	spuAddr+=2;              
 	if(spuAddr>=SPU_RAM_SIZE) spuAddr=0;
}

// WRITE DMA (many values)
void  FRAN_SPU_writeDMAMem(unsigned short * pusPSXMem,int iSize)
{
	unsigned long bytes;

	if (pusPSXMem == NULL || iSize <= 0) return;
	bytes = (unsigned long)iSize << 1;
	spuAddr &= (SPU_RAM_SIZE - 2);
	while (bytes > 0)
	{
		unsigned long chunk = SPU_RAM_SIZE - spuAddr;
		if (chunk > bytes) chunk = bytes;
		memcpy(&spuMem[spuAddr>>1], pusPSXMem, chunk);
		pusPSXMem += chunk >> 1;
		bytes -= chunk;
		spuAddr = (spuAddr + chunk) & (SPU_RAM_SIZE - 2);
	}
}
