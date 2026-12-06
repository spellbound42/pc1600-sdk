/*-------------------------------------------------------------------------
;  ROM layer: key codes of KEYDIRECT and KEYGET, TR 10.2 p.275, KEY_BREAK from the ROM
;  (c) spellbound
--------------------------------------------------------------------------*/

#ifndef __pc1600_keys_included
#define __pc1600_keys_included

#define KEY_NONE    0x00        // no key pressed
// BREAK alone, entry 0 of the key code table #6,&94FB. KEYGET gives it too, unless SHIFT or
// KBII is on: then the conversion tables apply.
#define KEY_BREAK   0x0E
#define KEY_SHIFT   0x01        // SHIFT
#define KEY_SML     0x02        // SML
#define KEY_CTRL    0x03        // CTRL
#define KEY_KBII    0x04        // KBII
#define KEY_BS      0x05        // BS
#define KEY_LEFT    0x08        // cursor left
#define KEY_UPDN    0x09        // up/down arrow key
#define KEY_DOWN    0x0A        // cursor down
#define KEY_UP      0x0B        // cursor up
#define KEY_RIGHT   0x0C        // cursor right
#define KEY_ENTER   0x0D        // ENTER
#define KEY_F1      0x11        // function key F1
#define KEY_F2      0x12        // function key F2
#define KEY_F3      0x13        // function key F3
#define KEY_F4      0x14        // function key F4
#define KEY_F5      0x15        // function key F5
#define KEY_F6      0x16        // function key F6
#define KEY_CL      0x18        // CL
#define KEY_RCL     0x19        // RCL
#define KEY_DEF     0x1B        // DEF
#define KEY_MODE    0x1F        // MODE
#define KEY_SPACE   0x20        // SPACE
#define KEY_LBRKT   0x28        // (
#define KEY_RBRKT   0x29        // )
#define KEY_MULT    0x2A        // *
#define KEY_PLUS    0x2B        // +
#define KEY_MINUS   0x2D        // -
#define KEY_DOT     0x2E        // .
#define KEY_DIV     0x2F        // /
#define KEY_0       0x30        // digit 0
#define KEY_1       0x31        // digit 1
#define KEY_2       0x32        // digit 2
#define KEY_3       0x33        // digit 3
#define KEY_4       0x34        // digit 4
#define KEY_5       0x35        // digit 5
#define KEY_6       0x36        // digit 6
#define KEY_7       0x37        // digit 7
#define KEY_8       0x38        // digit 8
#define KEY_9       0x39        // digit 9
#define KEY_EQU     0x3D        // =

#endif
