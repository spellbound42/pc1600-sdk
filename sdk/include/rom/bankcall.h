/*-------------------------------------------------------------------------
;  ROM layer: bank call
;  (c) spellbound
;
;  Calls and jumps into another bank (TR 3.12.3 p.134). The ROM passes the
;  main registers through to the target, a C caller has nothing in them, so
;  the target takes no parameters. Exchange data through fixed addresses or
;  global variables. BANKCALL2 (RST &20 with inline data) has no C form.
--------------------------------------------------------------------------*/

#ifndef __pc1600_bankcall_included
#define __pc1600_bankcall_included

#include "../types.h"

typedef void (*BankTarget)(void);

// Calls aAddr in aBank (0-7) and returns.
void BANKCALL(UCHAR aBank, BankTarget aAddr);

// Jumps to aAddr in aBank (0-7), does not return (TR 3.12.3 p.134). [ROM] The banks are not
// restored: a target that ends with RET comes back to the caller with the banks it left.
void BANKJUMP(UCHAR aBank, BankTarget aAddr);

// [SH] Jumps to aAddr in aBank. [RESOLVED] SH Anhang 8: a jump. ROM: it goes through RST &18,
// a target that returns comes back to the caller, port &31 and the ROM select restored. During the
// target pages 0 and 1 are bank 0. b7 and b6 of aBank are ignored.
void JPHLA(UCHAR aBank, BankTarget aAddr);

#endif
