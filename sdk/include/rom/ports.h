/*-------------------------------------------------------------------------
;  ROM layer: I/O ports
;  (c) spellbound
;
;  See docs/curated/ports.md. Names are the register names of the TR or the
;  SH. Ports without such a name are named after device and function.
;  Read and write may have different names on one port.
;  Writing a wrong value to &30-&3D stops the PC-1600 (TR 7.1.1 p.214).
--------------------------------------------------------------------------*/

#ifndef __pc1600_ports_included
#define __pc1600_ports_included

// --- &10-&1F: LH-5810 compatible port [SH] SH E6 p.94 ---

__sfr __at (0x14) PORT_DIVRESET;    // write: divider reset
__sfr __at (0x15) PORT_U;           // read: U register, serial receive
__sfr __at (0x16) PORT_L;           // write: L register, serial output
__sfr __at (0x17) PORT_F;           // write: F register, modulation of the serial output
__sfr __at (0x18) PORT_OPC;         // OPC register, b7 buzzer line (active 0), b6 buzzer on
__sfr __at (0x19) PORT_G;           // G register, wait control, baud rate
__sfr __at (0x1A) PORT_MSK;         // write: interrupt mask b3-b0, read: requests b7-b4 and mask
__sfr __at (0x1B) PORT_IF;          // interrupt flip-flops, b3-b0 as PORT_MSK
__sfr __at (0x1C) PORT_DDA;         // direction of port A, set bit = output
__sfr __at (0x1D) PORT_DDB;         // direction of port B
__sfr __at (0x1E) PORT_OPA;         // OPA register, keyboard strobe
__sfr __at (0x1F) PORT_OPB;         // OPB register, b7 BREAK/ON key, b6 key strobe 8, b5 1/64 s, b2 cassette

// --- &20-&27: TC8576F UART [SH] SH E6 p.95, &24-&27 mirror &20-&23 ---

__sfr __at (0x20) PORT_UART_DATA;   // serial input and output
__sfr __at (0x21) PORT_UART_PDATA;  // parallel output, command port for the sub-CPU
__sfr __at (0x22) PORT_UART_PARAM;  // write: parameters, register address in PORT_UART_CMD
__sfr __at (0x22) PORT_UART_STAT;   // read: status of the serial interface
__sfr __at (0x23) PORT_UART_CMD;    // write: command and register address
__sfr __at (0x23) PORT_UART_PSTAT;  // read: status of the parallel interface

// --- &28-&2F: slot 2 (TR 7.1.1 p.212) ---

// vertical bank switch of slot 2, write only. A value selects 32 KB.
// OUT (n),A puts A on A8-A15 as well, modules can latch it from there.
__sfr __at (0x28) PORT_VBANKSW;

// --- &30-&3D: SC-7852 control registers, TR names IOR/IOW (TR 7.1.1 p.214) ---

__sfr __at (0x30) PORT_MOD;         // not described in TR or SH
__sfr __at (0x31) PORT_MAP;         // bank select, see memory.md
__sfr __at (0x32) PORT_INT;         // read: interrupt requests, bits as PORT_ZMSK
__sfr __at (0x32) PORT_PRI;         // write: not described
__sfr __at (0x33) PORT_P;           // read: sub-CPU return data (TR 7.1.5 p.223)
__sfr __at (0x33) PORT_CDF;         // write: not described
__sfr __at (0x34) PORT_LHMSK;       // interrupt mask for the LH-5803 [SH]
__sfr __at (0x35) PORT_ZMSK;        // interrupt mask for the Z80, set bit = enabled (TR 3.4.1 p.58)
__sfr __at (0x36) PORT_ADRS;        // read: not described
__sfr __at (0x36) PORT_CL1;         // write: not described
__sfr __at (0x37) PORT_KB;          // read: keyboard matrix input
__sfr __at (0x37) PORT_CGC;         // write: b4 LCD clock CK0 on, &11 first step of power-off
__sfr __at (0x38) PORT_STP;         // write: CPU switch [SH], used in power-off
__sfr __at (0x39) PORT_VCT;         // write: low byte of the interrupt vector (TR 3.4.1 p.59)
__sfr __at (0x3A) PORT_KA;          // write: not used
__sfr __at (0x3B) PORT_KS;          // write: not used
__sfr __at (0x3C) PORT_SLT;         // write: slot mapping, mirrored at &F08D [SH]. Use SLOT1MAP, SLOT2MAP
__sfr __at (0x3D) PORT_CD;          // write: ROM variant latch C/D, b2 1 = #3a, mirrored at &F07D [SH]

// Bank bits of PORT_MAP per page, see memory.md. SDK names. Prefer BANKSET and BANKREAD,
// these are for code that cannot call the ROM.
#define MAP_PAGE0_MASK  0x01                // b0, bank 0-1
#define MAP_PAGE1_MASK  0x0E                // b3-b1, bank 0-7
#define MAP_PAGE2_MASK  0x70                // b6-b4, bank 0-7
#define MAP_PAGE3_MASK  0x80                // b7, bank 0-1
#define MAP_PAGE1(bank) ((bank) << 1)       // bank bits for page 1
#define MAP_PAGE2(bank) ((bank) << 4)       // bank bits for page 2
#define MAP_PAGE3(bank) ((bank) << 7)       // bank bits for page 3

// Bits of PORT_CD [SH] SH B1 p.6. SDK names.
#define CD_3A           0x04                // b2 1 = #3a (normal), 0 = #3b

// --- &50-&5B: LCD drivers HD61102 I and II [SH] SH E6 p.95 ---
// &51 is left out: SH E6 p.95 lists it as unused, SH B5 p.16 as busy test.

__sfr __at (0x50) PORT_LCD12_CMD;   // write: command I+II
__sfr __at (0x52) PORT_LCD12_DATA;  // write: data I+II
__sfr __at (0x54) PORT_LCD2_CMD;    // write: command II
__sfr __at (0x55) PORT_LCD2_STAT;   // read: status II
__sfr __at (0x56) PORT_LCD2_DATA;   // write: data II
__sfr __at (0x57) PORT_LCD2_RDATA;  // read: data II
__sfr __at (0x58) PORT_LCD1_CMD;    // write: command I
__sfr __at (0x59) PORT_LCD1_STAT;   // read: status I
__sfr __at (0x5A) PORT_LCD1_DATA;   // write: data I
__sfr __at (0x5B) PORT_LCD1_RDATA;  // read: data I

// --- &70-&7B: floppy disk, drive I at &78, drive II at &70 [SH] SH E6 p.96 ---

__sfr __at (0x78) PORT_FDD1_CMD;    // write: &40 read, &60 write, &A0 format
__sfr __at (0x78) PORT_FDD1_STAT;   // read: b7 motor not up to speed, b6 not write protected, b3 disk in
__sfr __at (0x79) PORT_FDD1_SECT;   // write: sector
__sfr __at (0x7A) PORT_FDD1_MOTOR;  // write: b7 motor on
__sfr __at (0x7A) PORT_FDD1_STAT2;  // read: b6 disk changed, b1 ready, b0 error (inverted)
__sfr __at (0x7B) PORT_FDD1_DATA;   // data
__sfr __at (0x70) PORT_FDD2_CMD;    // drive II, as drive I
__sfr __at (0x70) PORT_FDD2_STAT;
__sfr __at (0x71) PORT_FDD2_SECT;
__sfr __at (0x72) PORT_FDD2_MOTOR;
__sfr __at (0x72) PORT_FDD2_STAT2;
__sfr __at (0x73) PORT_FDD2_DATA;

// --- &80-&83: CE-1600P [SH] SH E6 p.96 ---

__sfr __at (0x80) PORT_CE1600P_MASK;    // interrupt mask
__sfr __at (0x81) PORT_CE1600P_RESET;   // write: disk reset when b0 = 0
__sfr __at (0x81) PORT_CE1600P_CAUSE;   // read: interrupt cause, bits as the mask
__sfr __at (0x82) PORT_CE1600P_CTRL;    // plotter: cassette, remote, pen motor. Centronics: handshake
__sfr __at (0x83) PORT_CE1600P_MOTOR;   // plotter: Y motor b7-b4, X motor b3-b0
__sfr __at (0x83) PORT_CE1600P_PDATA;   // Centronics: parallel data

#endif
