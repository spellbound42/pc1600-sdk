/*-------------------------------------------------------------------------
;  SDK test suite: thunks of rom/file, also used by other stubs to check a RAM disk
;  (c) spellbound
--------------------------------------------------------------------------*/

// pytest fills fcb and dma by their map addresses. buf takes FileAlloc and the length.
BYTE fcb[FCB_TOTAL_SIZE];
BYTE dma[FILE_RECORD_SIZE];

void call_OPEN_FILE(void)     { RET_BYTE(OPEN_FILE(fcb)); }
void call_CLOSE_FILE(void)    { RET_BYTE(CLOSE_FILE(fcb)); }
void call_SEARCH_FIRST(void)  { RET_BYTE(SEARCH_FIRST(fcb)); }
void call_SEARCH_NEXT(void)   { RET_BYTE(SEARCH_NEXT(fcb)); }
void call_DELETE_FILE(void)   { RET_BYTE(DELETE_FILE(fcb)); }
void call_SEQUENTIAL_RD(void) { RET_BYTE(SEQUENTIAL_RD(fcb)); }
void call_SEQUENTIAL_WR(void) { RET_BYTE(SEQUENTIAL_WR(fcb)); }
void call_CREATE_FILE(void)   { RET_BYTE(CREATE_FILE(fcb)); }
void call_RENAME_FILE(void)   { RET_BYTE(RENAME_FILE(fcb)); }
void call_SET_DMA(void)       { RET_BYTE(SET_DMA(dma)); }
void call_GET_ALLOC(void)     { RET_BYTE(GET_ALLOC(fcb, (FileAlloc *)BUF)); }
void call_SET_ATTRB(void)     { RET_BYTE(SET_ATTRB(fcb)); }
void call_GET_LENGTH(void)    { RET_BYTE(GET_LENGTH(fcb, (ULONG32 *)BUF)); }
