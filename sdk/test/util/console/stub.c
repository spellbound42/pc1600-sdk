/*-------------------------------------------------------------------------
;  SDK test suite: stub of util/console
;  (c) spellbound
--------------------------------------------------------------------------*/

#include <stdio.h>
#include "../../agent/agent.h"

// buf: text at 128
#define IN  ((const CHAR *)(BUF + 128))

void call_sdkClearScreen(void) { sdkClearScreen(); }
void call_sdkNewLine(void)     { sdkNewLine(); }
void call_sdkPrintLine(void)   { sdkPrintLine(ARG_BYTE(0), IN); }
void call_putchar(void)        { RET_WORD(putchar(ARG_WORD(0))); }
void call_puts(void)           { puts(IN); }
void call_printf(void)         { printf("N=%u\n", ARG_WORD(0)); }
void call_printf_s(void)       { printf("<%s>", IN); }

// setup
void call_CRSRSET(void)        { CRSRSET(ARG_BYTE(0), ARG_BYTE(1)); }
void call_CRSRPOS(void)        { RET_WORD(CRSRPOS()); }
void call_PRTASTR0(void)       { PRTASTR0((const BYTE *)IN); }

void main(void) {
    agentRun();
}
