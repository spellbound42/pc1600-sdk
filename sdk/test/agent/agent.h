/*-------------------------------------------------------------------------
;  SDK test suite: test agent on the target, driven by pytest through the debugger
;  (c) spellbound
--------------------------------------------------------------------------*/

#ifndef __pc1600_test_agent_included
#define __pc1600_test_agent_included

#include "PC1600.h"

#define AGENT_IDLE  0x00        // cmd: nothing to do
#define AGENT_CALL  0x01        // cmd: call fn
#define AGENT_EXIT  0xFF        // cmd: return to BASIC

// Written by pytest, executed by agentRun. Layout is mirrored in sdkcall.py.
typedef struct {
    volatile BYTE       cmd;        // AGENT_*, set to AGENT_IDLE after a call
    volatile BYTE       count;      // incremented after each call
    USHORT16            fn;         // address of a call_<function> thunk
    BYTE                args[16];   // packed arguments, little endian
    BYTE                ret[4];     // return value
    BYTE                buf[256];   // buffer for pointer arguments and results
} CALLBLOCK;

extern CALLBLOCK cb;

// A thunk takes its arguments from cb and writes the result to cb, one per tested function:
//   void call_sdkByteToHex(void) { RET_PTR(sdkByteToHex((CHAR *)BUF, ARG_BYTE(0))); }
// Thunks are not static, pytest finds them by name in the linker map.
#define ARG_BYTE(o)     (cb.args[o])
#define ARG_WORD(o)     (*(USHORT16 *)&cb.args[o])
#define ARG_ULONG(o)    (*(ULONG32 *)&cb.args[o])
#define BUF             (cb.buf)
#define RET_BYTE(v)     (cb.ret[0] = (BYTE)(v))
#define RET_WORD(v)     (*(USHORT16 *)cb.ret = (USHORT16)(v))
#define RET_ULONG(v)    (*(ULONG32 *)cb.ret = (ULONG32)(v))
#define RET_PTR(v)      RET_WORD(v)

// pytest stops here (break point) before each command.
void agentReady(void);

// Loops until AGENT_EXIT. main() of a stub calls only this.
void agentRun(void);

#endif
