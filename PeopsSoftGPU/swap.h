
// byteswappings

/* casts first: shifting a signed value into the sign bit is undefined */
#define SWAP16(x) ((unsigned short)__builtin_bswap16((unsigned short)(x)))
#define SWAP32(x) ((unsigned long)__builtin_bswap32((unsigned long)(x)))

// big endian config
#define HOST2LE32(x) SWAP32(x)
#define HOST2BE32(x) (x)
#define LE2HOST32(x) SWAP32(x)
#define BE2HOST32(x) (x)

#define HOST2LE16(x) SWAP16(x)
#define HOST2BE16(x) (x)
#define LE2HOST16(x) SWAP16(x)
#define BE2HOST16(x) (x)

#define GETLEs16(X) ((short)GETLE16((unsigned short *)(X)))
#define GETLEs32(X) ((long)GETLE32((unsigned long *)(X)))

#ifdef _BIG_ENDIAN
// Plain C byte swaps: GCC turns these into lhbrx/lwbrx/sthbrx/stwbrx (with
// indexed addressing), and unlike inline asm with a "memory" clobber they
// don't act as a compiler barrier on every pixel write.
static __inline__ unsigned short GETLE16(unsigned short *ptr) {
    return __builtin_bswap16(*ptr);
}
static __inline__ unsigned long GETLE32(unsigned long *ptr) {
    return __builtin_bswap32(*ptr);
}
// two little endian 16 bit values, first one in the low half
static __inline__ unsigned long GETLE16D(unsigned long *ptr) {
    unsigned long val = __builtin_bswap32(*ptr);
    return (val << 16) | (val >> 16);
}

static __inline__ void PUTLE16(unsigned short *ptr, unsigned short val) {
    *ptr = __builtin_bswap16(val);
}
static __inline__ void PUTLE32(unsigned long *ptr, unsigned long val) {
    *ptr = __builtin_bswap32(val);
}
#else // _BIG_ENDIAN
#define GETLE16(X) (*(unsigned short *)(X))
#define GETLE32(X) (*(unsigned long *)(X))
#define GETLE16D(X) ({unsigned long val = GETLE32(X); (val<<16 | val >> 16);})
#define PUTLE16(X, Y) do { *((unsigned short *)(X))=(unsigned short)(Y); } while (0)
#define PUTLE32(X, Y) do { *((unsigned long *)(X))=(unsigned long)(Y); } while (0)
#endif //!_BIG_ENDIAN
