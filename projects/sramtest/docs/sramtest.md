# SHARP PC-1600 RAM Module Test "SRAMTEST" [(by spellbound)]{.by}

Non invasive test of a RAM module in S2, 32 KB and up

`SRAMTEST.BIN` checks the capacity, the address lines and each cell with `00`, `55`, `AA`, `FF`. Each
cell gets its value back, so the module stays usable. It stops at the first fault.

> **IMPORTANT**
>
> - Save important data first. A power loss during the test destroys the data of the cell under test.
> - Loading `SRAMTEST.BIN` overwrites the memory from `&D000`. Make sure that a BASIC program in
>   memory does not reach it.

## Use

1. Load it with `BLOAD"__:SRAMTEST.BIN"`.
2. Start it with `CALL &D000`.
3. To abort the cell check hold any key, it is read once per vertical bank.

| Output | Meaning |
|--------|---------|
| `Capacity __KB` | Compare with the module: a broken upper address line looks like a smaller module |
| `Not supported` | The capacity is no power of two vertical banks |
| `No writable RAM in S2` | No RAM module, or it is write protected |
| `Address fault A__` | Faulty address line of the module |
| `Cell fault at &_____` | Faulty cell, with vertical bank, bank, written and read value |
| `Aborted at &_____` | Key held during the cell check |
| `All cells OK` | Test passed |
