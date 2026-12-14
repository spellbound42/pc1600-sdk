/*-------------------------------------------------------------------------
;  ROM layer: system RAM addresses
;  (c) spellbound
;
;  See docs/curated/system-ram.md. Names are those of the TR or the SH. An
;  address without such a name gets an SDK name only when a wrapper or a
;  project needs it, marked "SDK name" with its source. Plotter, cassette and
;  BASIC addresses are not covered for now.
--------------------------------------------------------------------------*/

#ifndef __pc1600_sysram_included
#define __pc1600_sysram_included

// --- Work area expansion, pointers to the area starts (TR 6.2 p.198-199) ---

#define PTR1        0xF030      // EXROM1, 2 bytes
#define PTR2        0xF032      // EXROM2
#define PTR3        0xF034      // EXROM3, CE-1F01A
#define PTR4        0xF036      // EXROM4, CE-1600P
#define PTR5        0xF038      // EXROM5, CE-1600F
#define PTR6        0xF03A      // EXROM6
#define PTR7        0xF03C      // EXROM7
#define PTR8        0xF03E      // EXROM8
#define PTR9        0xF040      // EXROM9
#define PTRA        0xF042      // EXROMA
#define PTRB        0xF044      // EXROMB, CE-1600P
#define PTRC        0xF046      // EXROMC, CE-1600P cassette
#define PTRD        0xF048      // EXROMD
#define PTRE        0xF04A      // EXROME
#define PTRF        0xF04C      // communication buffer, FBBP
#define PTRG        0xF04E      // file buffer, FCBPTR, 313 bytes per file

// --- Slots (TR 3.12.2 p.128, SH E7) ---

#define S1MTB       0xF016      // S1 first logical bank, &FE extension, &FF unused
#define S1MBB       0xF018      // S1 last logical bank
#define S1BASSTART  0xF019      // SDK name, SH E7: S1 BASIC start, end, with logical banks, 6 bytes
#define S2MTB       0xF020      // S2 first logical bank
#define S2MBB       0xF022      // S2 last logical bank
#define S0START     0xF029      // SDK name, SH E7: S0 start, high byte
#define S0MTB       0xF02A      // S0 first logical bank
#define FBNO        0xF02D      // MAXFILES value (TR 6.3 p.200)
#define S1RAMSIZ    0xF055      // SDK name, SH E7: S1 RAM size in 2 KB units
#define S2RAMSIZ    0xF05B      // SDK name, SH E7: S2 RAM size in 2 KB units

// --- Copies of write only ports ---

#define CD_MIRROR   0xF07D      // SDK name, SH E7: copy of PORT_CD, bits CD_...

// --- Files ---

#define DEFAULT_FCB 0xF3C7      // TR 3.3.1 p.46, [SH] name: FCB of LOAD, SAVE, BLOAD, BSAVE, FCB_TOTAL_SIZE bytes

// --- Display (TR 3.1.2 p.28, TR 6.3 p.200) ---

#define DSPLPTR     0xF05C      // LCD display start line
#define LCDWK1      0xF05D      // b4 blink speed, b3 user font &00-&1F, b2 PC-1500 font
#define LCDWK2      0xF05E      // b1 no LCD access in interrupt, b0 cursor on in blink
#define CRSRY       0xF05F      // cursor Y
#define CRSRX       0xF060      // cursor X
#define CTRCGA      0xF061      // font table for codes &00-&1F, 2 bytes, above &8000
#define CTRCGB      0xF063      // bank of that table
#define UPACGA      0xF064      // font table for codes &80-&FF, 2 bytes, above &8000
#define UPACGB      0xF066      // bank of that table
#define CRSRT       0xF067      // cursor type: &00 off, &01 underline, &02 square, &03 space
#define CBLCTR      0xF068      // cursor blink counter

#define LCDWK2_NO_IRQ   0x02    // LCDWK2 b1: the interrupt leaves the LCD alone (cursor blink)

// --- User interrupt 2, the 1/64 s timer (TR 3.4.1 p.59-60, SH B3 p.13-14) ---

#define USRINT2_MASK    0xF0B7  // SDK name, TR 3.4.1 p.60: high byte of ROM interrupt mask 2
#define USRINT2_BANK    0xF0BC  // SDK name, TR 3.4.1 p.60: bank of the handler, OR USRINT_ACTIVE
#define USRINT2_ADDR    0xF0BD  // SDK name, TR 3.4.1 p.60: address of the handler, 2 bytes

#define USRINT2_ON      0x80    // USRINT2_MASK b7: user interrupt 2 on
#define USRINT_ACTIVE   0xC0    // bank byte of a user interrupt: b7 and b6 set (SH B3 p.14)

// --- Keyboard (TR 3.2.2 p.37, SH E7 p.99) ---

#define KEYWK1      0xF079      // b7 no code conversion, b2 repeat on, b1 click on, b0 no key scan
#define KEYWK2      0xF07A      // b4 forced return from KEYGET, b2 KEYGET running
#define KEYWK3      0xF07B      // b2 disable OFF key, b1 disable auto power-off
#define KEYCDB      0xF11F      // bank of the key code table (TR 3.2.6 p.39)
#define KEYCDA      0xF120      // key code table, 2 bytes

// --- Graphics work area (TR 3.1.1 p.19-26, TR 3.1.2 p.28) ---

#define X1POS       0xF08E      // LINE start X, 2 bytes
#define Y1POS       0xF090      // LINE start Y, 2 bytes
#define X2POS       0xF092      // LINE end X, 2 bytes
#define Y2POS       0xF094      // LINE end Y, 2 bytes
#define DOTSOP      0xF096      // LINE operation: &00 set, &01 reset, &02 invert
#define LINPTN      0xF097      // LINE dot pattern, 2 bytes
#define GCRSRX      0xF099      // graphics cursor X, 2 bytes
#define GCRSRY      0xF09B      // graphics cursor Y, 2 bytes

#define LPTN_SOLID  0xFFFF      // LINPTN value: solid line
#define DTOP_SET    0x00        // DOTSOP value: set dots
#define DTOP_RESET  0x01        // DOTSOP value: reset dots, OR for patterns
#define DTOP_INVERT 0x02        // DOTSOP value: invert dots, XOR

// --- BASIC program and logical banks ---

#define BANKCUR     0xF1C1      // SDK name, SH E7: logical bank CURRENT
#define BANKINT     0xF1CE      // SDK name, SH E7: logical bank INTERPRET
#define ADTBL       0xF1D5      // first byte: slot selected by TITLE, then logical banks 1-5
#define CURLINE     0xF89C      // SDK name, TR 6.3 p.201: current line, 2P notation, high byte first
#define CURTOP      0xF89E      // SDK name, TR 6.3 p.201: current top, 2P notation
#define MODEF       0xF86B      // b7 RMT OFF, b0 BEEP OFF, read by BONOFF (TR p.116)
#define BASPTR      0xFE3C      // SDK name, SH E7: start, end and banks of the selected program, 6 bytes

// --- ROM work areas ---

#define S0OLD       0xF424      // SDK name, [ROM]: INIT work area, copy of S0START, S0MTB
#define S2RDBASE    0xFC0E      // SDK name, [ROM] #3a,&4F2F: S2 RAM disk base, hw page of the header

#endif
