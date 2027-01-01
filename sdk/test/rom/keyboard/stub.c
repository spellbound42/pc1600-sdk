/*-------------------------------------------------------------------------
;  SDK test suite: stub of rom/keyboard
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "../../agent/agent.h"

// buf: data of KBUFSET at 0
void call_KEYGET(void)      { RET_BYTE(KEYGET()); }
void call_KEYGETR(void)     { RET_BYTE(KEYGETR()); }
void call_KEYGETND(void)    { RET_BYTE(KEYGETND()); }
void call_KEYDIRECT(void)   { RET_BYTE(KEYDIRECT()); }
void call_BREAKCHK(void)    { RET_BYTE(BREAKCHK()); }
void call_BREAKRESET(void)  { BREAKRESET(); }
void call_KBUFSET(void)     { KBUFSET(ARG_BYTE(0), BUF); }
void call_CURUDCHK(void)    { RET_BYTE(CURUDCHK()); }
void call_KEYSTRB(void)     { RET_BYTE(KEYSTRB(ARG_BYTE(0))); }
void call_KEYAUX(void)      { RET_BYTE(KEYAUX(ARG_BYTE(0))); }
void call_KEYSTATSET(void)  { KEYSTATSET(ARG_BYTE(0)); }
void call_KEYSTATREAD(void) { RET_BYTE(KEYSTATREAD()); }
void call_OFFCHK(void)      { RET_BYTE(OFFCHK()); }
void call_KEYNORM(void)     { KEYNORM(); }

// strobe and bit of every KEYMTX_ name, in the order of KEYMTX in the test
const BYTE matrix[] = {
    KEYMTX_0,
    KEYMTX_1,
    KEYMTX_2,
    KEYMTX_3,
    KEYMTX_4,
    KEYMTX_5,
    KEYMTX_6,
    KEYMTX_7,
    KEYMTX_8,
    KEYMTX_9,
    KEYMTX_A,
    KEYMTX_B,
    KEYMTX_C,
    KEYMTX_D,
    KEYMTX_E,
    KEYMTX_F,
    KEYMTX_G,
    KEYMTX_H,
    KEYMTX_I,
    KEYMTX_J,
    KEYMTX_K,
    KEYMTX_L,
    KEYMTX_M,
    KEYMTX_N,
    KEYMTX_O,
    KEYMTX_P,
    KEYMTX_Q,
    KEYMTX_R,
    KEYMTX_S,
    KEYMTX_T,
    KEYMTX_U,
    KEYMTX_V,
    KEYMTX_W,
    KEYMTX_X,
    KEYMTX_Y,
    KEYMTX_Z,
    KEYMTX_DOT,
    KEYMTX_PLUS,
    KEYMTX_MINUS,
    KEYMTX_MULT,
    KEYMTX_DIV,
    KEYMTX_EQU,
    KEYMTX_LBRKT,
    KEYMTX_RBRKT,
    KEYMTX_SPACE,
    KEYMTX_ENTER,
    KEYMTX_LEFT,
    KEYMTX_RIGHT,
    KEYMTX_UP,
    KEYMTX_DOWN,
    KEYMTX_UPDN,
    KEYMTX_F1,
    KEYMTX_F2,
    KEYMTX_F3,
    KEYMTX_F4,
    KEYMTX_F5,
    KEYMTX_F6,
    KEYMTX_BS,
    KEYMTX_CL,
    KEYMTX_MODE,
    KEYMTX_DEF,
    KEYMTX_RCL,
    KEYMTX_SHIFT,
    KEYMTX_SML,
    KEYMTX_KBII,
    KEYMTX_CTRL,
    KEYMTX_OFF,
    KEYMTX_BREAK,
};

void main(void) {
    agentRun();
}
