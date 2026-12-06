/*-------------------------------------------------------------------------
;  ROM layer: entry points of the jump table
;  (c) spellbound
--------------------------------------------------------------------------*/

#ifndef __pc1600_entry_included
#define __pc1600_entry_included

#define ROM_APO         0x0005  // auto power-off [SH]
#define ROM_JPHLA       0x001B  // jump to HL in bank A [SH]
#define ROM_POCLOS      0x0035  // close all files, power off [SH]
#define ROM_SSLOTMP     0x003B  // rebuild system addresses for memory and program modules
#define ROM_SETPRSLOT   0x003E  // rebuild system addresses &F050-&F05B
#define ROM_BSPCTR      0x00E5  // LCD on (A = &01) or off (A = &00)
#define ROM_PRTASTR     0x00EB  // display string (DE) up to end code A
#define ROM_PRTGSTR     0x00EE  // graphic print (DE) up to end code A, DOTSOP
#define ROM_PRTBSTR     0x00F1  // display string (DE) up to end code A [SH]
#define ROM_PRTANK      0x0100  // display character A
#define ROM_PRTASTR0    0x0106  // display string (DE) up to &00, normal matrix [SH]
#define ROM_SETANK      0x0109  // set character mode, cursor to (0,0)
#define ROM_LWIDTH      0x010F  // A OR &01: 40 characters, otherwise 26 [SH]
#define ROM_CLS         0x0112  // clear the screen
#define ROM_CRSRSET     0x0115  // set cursor position, D = X, E = Y
#define ROM_CRSRPOS     0x0118  // read cursor position, D = X, E = Y
#define ROM_RVSCHR      0x011B  // reverse A characters from D = X, E = Y, CF = 1: out of range
#define ROM_CRSRSTAT    0x011E  // cursor type A
#define ROM_LINE        0x0121  // draw a line, see X1POS..LINPTN
#define ROM_BOX         0x0124  // filled box, see X1POS..LINPTN
#define ROM_DOTSET      0x0127  // dot X1POS, Y1POS, operation DOTSOP
#define ROM_DOTREAD     0x012A  // dot X1POS, Y1POS, A = &01 on
#define ROM_UPSCRL      0x012D  // scroll up, clear bottom line
#define ROM_DWNSCRL     0x0130  // scroll down, clear top line
#define ROM_CGMODE      0x0133  // A = 0 PC-1600, 1 PC-1500 character set
#define ROM_CGSET80     0x0136  // character set >= &80, A = bank, DE = table [SH]
#define ROM_SMBLREAD    0x0139  // status symbols of set B to A
#define ROM_SMBLSET     0x013C  // status symbols of set B from A
#define ROM_ERSSTR      0x013F  // B spaces, A = 0: D = X, E = Y, A = 1: DE = X, HL = Y
#define ROM_INS1LN      0x0142  // insert blank line A
#define ROM_ERS1LN      0x0145  // clear line A
#define ROM_GCRSRPOS    0x0148  // graphics cursor to DE = X, BC = Y
#define ROM_GCRSRSET    0x014B  // graphics cursor from DE = X, BC = Y
#define ROM_PRTGCHR     0x014E  // graphic print character A, DOTSOP
#define ROM_PRTGSTR0    0x0151  // graphic print (DE) up to &00 [SH]
#define ROM_PRTGPTN     0x0154  // graphic print 1x8 dots A, DOTSOP
#define ROM_GPTNREAD    0x015A  // read 1x8 dots to A
#define ROM_SAVELCD     0x015D  // save screen line A to (DE), 156 bytes
#define ROM_LOADLCD     0x0160  // load screen line A from (DE), 156 bytes
#define ROM_PRTBSTR0    0x0163  // display string (DE) up to &00 [SH]
#define ROM_KEYGET      0x0166  // wait for a key code from the key buffer, CF = 1: timeout
#define ROM_KEYGETR     0x0169  // as KEYGET, no wait, CF = 1: key buffer empty
#define ROM_KBUFSET     0x016C  // clear key buffer, then load A codes from (DE)
#define ROM_BREAKCHK    0x016F  // CF = 1: BREAK latch set, key buffer cleared, latch kept
#define ROM_CURUDCHK    0x0172  // CF = 1: cursor up/down key, A b7/b6
#define ROM_KEYDIRECT   0x0175  // key pressed now in A, &00 = none, clears key buffer
#define ROM_KEYSTRB     0x0178  // key matrix row A to A, 0 = pressed
#define ROM_KEYAUX      0x017B  // input source A, CF = 1: parameter error
#define ROM_KEYSTATSET  0x017E  // click and repeat from A
#define ROM_KEYSTATREAD 0x0181  // KEYSTAT to A
#define ROM_OFFCHK      0x0184  // CF = 1: OFF pressed
#define ROM_KEYGETND    0x0187  // as KEYGETR, key buffer unchanged, CF = 1: empty
#define ROM_BREAKRESET  0x018A  // clear BREAK latch, OFF flag and key buffer
#define ROM_MEMORYCHK   0x018D  // test memory, D = bank, E = upper address bits
#define ROM_BANKSET     0x0190  // select bank A for page B
#define ROM_BANKREAD    0x0193  // read bank of page B into A
#define ROM_SLOT1MAP    0x0196  // map slot 1, A = mapping
#define ROM_SLOT2MAP    0x0199  // map slot 2, A = mapping
#define ROM_BANKJUMP    0x019C  // jump to HL' in bank A'
#define ROM_BANKCALL    0x019F  // call HL' in bank A'
#define ROM_BOUT        0x01B4  // A = tone, BC = duration, DE = count, CF = 1: stopped by BREAK
#define ROM_SOUT        0x01B7  // one beep, A = tone, BC = duration, CF as BOUT
#define ROM_SWAIT       0x01BA  // wait BC/64 s, CF = 1: stopped by BREAK
#define ROM_BONOFF      0x01BD  // beep on or off by b0 of MODEF
#define ROM_BON         0x01C0  // beep on [SH]
#define ROM_BUZON       0x01C3  // buzzer on, beep stays [SH]
#define ROM_TIMER       0x01D5  // timer IOCS
#define ROM_COM         0x01D8  // serial IOCS
#define ROM_FILE        0x01DE  // file IOCS
#define ROM_WPCHK       0x01E1  // RAM disk A, B >= &80 = write protected
#define ROM_INITMDSK    0x01E7  // init slot A as F, C = user RAM pages, CF = 1: error [SH]
#define ROM_CGNORM80    0x020B  // normal character set >= &80 [SH]
#define ROM_STATSYMGET  0x020E  // status symbols of LCD line A to A [SH]
#define ROM_STATSYMSET  0x0211  // status symbols of LCD line A from B [SH]
#define ROM_KEYNORM     0x0217  // standard key tables [SH]
#define ROM_EXROMWK     0x02DF  // assign DE bytes RAM to module C [SH]

#endif
