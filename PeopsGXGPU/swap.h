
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
// GCC style
extern __inline__ unsigned short GETLE16(unsigned short *ptr) {
    unsigned short ret; __asm__ ("lhbrx %0, 0, %1" : "=r" (ret) : "r" (ptr), "m" (*ptr));
    return ret;
}
extern __inline__ unsigned long GETLE32(unsigned long *ptr) {
    unsigned long ret;
    __asm__ ("lwbrx %0, 0, %1" : "=r" (ret) : "r" (ptr), "m" (*ptr));
    return ret;
}
extern __inline__ unsigned long GETLE16D(unsigned long *ptr) {
    unsigned long ret;
    __asm__ ("lwbrx %0, 0, %1\n"
             "rlwinm %0, %0, 16, 0, 31" : "=r" (ret) : "r" (ptr), "m" (*ptr));
    return ret;
}

extern __inline__ void PUTLE16(unsigned short *ptr, unsigned short val) {
    __asm__ ("sthbrx %0, 0, %1" : : "r" (val), "r" (ptr) : "memory");
}
extern __inline__ void PUTLE32(unsigned long *ptr, unsigned long val) {
    __asm__ ("stwbrx %0, 0, %1" : : "r" (val), "r" (ptr) : "memory");
}
#else // _BIG_ENDIAN
#define GETLE16(X) (*(unsigned short *)(X))
#define GETLE32(X) (*(unsigned long *)(X))
#define GETLE16D(X) ({unsigned long val = GETLE32(X); (val<<16 | val >> 16);})
#define PUTLE16(X, Y) do { *((unsigned short *)(X))=(unsigned short)(Y); } while (0)
#define PUTLE32(X, Y) do { *((unsigned long *)(X))=(unsigned long)(Y); } while (0)
#endif //!_BIG_ENDIAN
