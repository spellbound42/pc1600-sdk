/*-------------------------------------------------------------------------
;  types, constants and low level macros
;  (c) spellbound
--------------------------------------------------------------------------*/

#ifndef __pc1600_types_included
#define __pc1600_types_included

// --- Types ---

#define BOOL        unsigned char   // TRUE or FALSE
#define BYTE        unsigned char   // 8 bit unsigned
#define CHAR        char            // character, plain char is unsigned in SDCC
#define UCHAR       unsigned char   // 8 bit unsigned
#define SHORT8      signed char     // 8 bit signed
#define USHORT8     unsigned char   // 8 bit unsigned
#define SHORT16     int             // 16 bit signed
#define USHORT16    unsigned int    // 16 bit unsigned
#define ULONG32     unsigned long   // 32 bit unsigned
#define FLOAT       float           // 32 bit float

// --- Constants ---

#define TRUE        1           // BOOL true
#define FALSE       0           // BOOL false

#define MAX_BYTE        255     // largest BYTE
#define MAX_SHORT8      127     // largest signed 8 bit value
#define MAX_USHORT8     255     // largest USHORT8
#define MAX_SHORT16     32767   // largest SHORT16
#define MAX_USHORT16    65535   // largest USHORT16

// --- Memory access macros ---

#define PEEK8(addr)         (*(volatile unsigned char *)(addr))            // read byte from addr
#define POKE8(addr, value)  (*(volatile unsigned char *)(addr) = (value))  // write byte to addr
#define PEEK16(addr)        (*(volatile unsigned int *)(addr))             // read 16 bit word from addr
#define POKE16(addr, value) (*(volatile unsigned int *)(addr) = (value))   // write 16 bit word to addr

// --- Interrupts ---

#define DI()        __asm__("di")  // disable interrupts
#define EI()        __asm__("ei")  // enable interrupts

#endif
