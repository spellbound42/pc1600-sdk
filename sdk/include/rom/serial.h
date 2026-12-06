/*-------------------------------------------------------------------------
;  ROM layer: serial
;  (c) spellbound
;
;  Serial IOCS, reached through COM &01D8 with the IOCS number in C (TR 3.6.3
;  p.67-74). One wrapper per IOCS routine, named as in the TR, [SH] names
;  where the TR has none. See docs/curated/iocs-serial.md.
;  RS-232C (COM1) and SIO (COM2) share one LSI and cannot work at the same time.
--------------------------------------------------------------------------*/

#ifndef __pc1600_serial_included
#define __pc1600_serial_included

#include "../types.h"

// Channel of CWCOM, CRCOM, CWOUTS, CRCTRL, CESND and CERCV. SDK names.
#define COM_SELECTED    0x00    // channel: the one selected now
#define COM_1           0x01    // channel: COM1, RS-232C
#define COM_2           0x02    // channel: COM2, SIO

// Results of CRCVA and CRCV1. SDK names.
#define CRCV_OK         0x00    // CRCVA, CRCV1: byte received
#define CRCV_NODATA     0x01    // CRCV1: no data
#define CRCV_ERROR      0x02    // CRCVA, CRCV1: receive error, see CRCVERR

// [SH] Reset, aState as SINIT_... of timer.h.
void CRESET(UCHAR aState);

// Format byte of the parameters of CWCOM and CRCOM, TR 3.6.3, SH B9 p.31. SDK names.
#define COMFMT_SINSOUT      0x80    // b7 SIN/SOUT control
#define COMFMT_XONXOFF      0x40    // b6 XON/XOFF control
#define COMFMT_PARITY_EVEN  0x20    // b5 1 = even, 0 = odd parity
#define COMFMT_PARITY_CHECK 0x10    // b4 parity check on
#define COMFMT_LEN_MASK     0x0C    // b3-b2 character length
#define COMFMT_LEN5         0x00
#define COMFMT_LEN6         0x04
#define COMFMT_LEN7         0x08
#define COMFMT_LEN8         0x0C
#define COMFMT_STOP2        0x01    // b0 1 = two stop bits, 0 = one. [OCR?] SH agrees

// aChannel COM_... Parameters, 3 bytes: 76800 / baud rate (2 bytes), then the format byte COMFMT_...
void CWCOM(UCHAR aChannel, const BYTE *aParams);
const BYTE *CRCOM(UCHAR aChannel);

// [SH] Error bits of CSNDA, CSNDEOL and CRCVERR, SH B9 p.31. SDK names.
#define COMERR_BREAK        0x80    // b7 BREAK key
#define COMERR_OVERFLOW     0x04    // b2 receive buffer full. [ROM] #3a,64B8
#define COMERR_TIMEOUT      0x02    // b1 timeout

// Result 0 or the error COMERR_...
UCHAR CSNDA(UCHAR aData);

// Waits for one byte. CRCV_OK or CRCV_ERROR, the byte in *aData.
// The ROM also sets ZF = 1 for &1A, not returned here: test *aData.
UCHAR CRCVA(UCHAR *aData);

// [SH] Reads and clears the receive error, bits COMERR_...
UCHAR CRCVERR(void);

// One byte without waiting. CRCV_OK, CRCV_NODATA or CRCV_ERROR, the byte in *aData.
UCHAR CRCV1(UCHAR *aData);

// [SH] Bytes in the receive buffer, free bytes in the buffer.
USHORT16 CNUMRCV(void);
USHORT16 CNUMFRE(void);

// EOL codes of CSETEOL and CREOL. [ROM] #6,9EEE. SDK names.
#define COMEOL_CR           0x00    // CR
#define COMEOL_LF           0x01    // LF
#define COMEOL_CRLF         0x02    // CR LF

// [SH] PCONSOLE line length, EOL code COMEOL_..., PZONE (&08-&FF).
// [ROM] #6,A338: the setters take the channel COM_... in D, the readers read the selected channel.
void CWIDTH(UCHAR aChannel, UCHAR aWidth);
void CSETEOL(UCHAR aChannel, UCHAR aEOL);
void CZONE(UCHAR aChannel, UCHAR aZone);
UCHAR CRWIDTH(void);
UCHAR CREOL(void);
UCHAR CRZONE(void);

// [SH] Sends the EOL code of the selected channel. Result 0 or the error COMERR_...
UCHAR CSNDEOL(void);

// RS and ER high or low in auto handshake. [SH] CSETHS may send XON.
void CSETHS(void);
void CRESHS(void);

// Outgoing signals of CWOUTS, TR p.70. SDK names.
#define COMOUT_MANUAL       0x80    // b7 1 = use COMOUT_RS_LOW and COMOUT_ER_LOW, 0 = auto handshake
#define COMOUT_RS_LOW       0x02    // b1 RS low
#define COMOUT_ER_LOW       0x01    // b0 ER low

// aChannel COM_..., outgoing signals COMOUT_...
void CWOUTS(UCHAR aChannel, UCHAR aSignals);

// Control signals of CRCTRL, CESND and CERCV, 1 = low, TR p.71, TR 5.7 p.175. Signal names of the TR.
#define COMSIG_CI           0x20    // b5
#define COMSIG_DSR          0x10    // b4 DR
#define COMSIG_CD           0x08    // b3
#define COMSIG_CTS          0x04    // b2 CS
#define COMSIG_RTS          0x02    // b1 RS
#define COMSIG_DTR          0x01    // b0 ER

// aChannel COM_..., result control signals COMSIG_..., 1 = low.
UCHAR CRCTRL(UCHAR aChannel);

// Bits of CWDEV and CRDEV, SH B9 p.32, same order in the TR. SDK names.
#define COMDEV_OPEN         0x80    // b7 CRDEV only: channel open
#define COMDEV_COM2         0x40    // b6 1 = COM2, 0 = COM1
#define COMDEV_PO           0x04    // b2 PO
#define COMDEV_KI           0x01    // b0 KI

// Channel, KI and PO, bits COMDEV_...
void CWDEV(UCHAR aDevice);
UCHAR CRDEV(void);

// aChannel COM_... Send or receive by signals: clear the bit of each signal to use, COMSIG_DSR,
// COMSIG_CD, COMSIG_CTS. Enabled while all used signals are high. aTimeout in 0.5 s,
// 0 = no limit. COM2 takes the timeout only.
void CESND(UCHAR aChannel, UCHAR aSignals, UCHAR aTimeout);
void CERCV(UCHAR aChannel, UCHAR aSignals, UCHAR aTimeout);

// Sends aCount break characters. TRUE = stopped by the BREAK key.
BOOL CSBRK(UCHAR aCount);

// Reserves the receive buffer, aSize &0050-&3FFF or 0 for the 40-byte standard buffer.
// Clears both buffers and the error flags. Result 0 = ok.
UCHAR CSRCVB(USHORT16 aSize);

// Initializes the send work area. [ROM] #6,A495: the send flags only.
void CCLRSB(void);

// Clears the receive buffer and the error flags.
void CCLRRB(void);

#endif
