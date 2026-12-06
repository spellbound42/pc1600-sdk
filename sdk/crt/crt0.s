;--------------------------------------------------------------------------
;  crt0.s - for SHARP PC-1600
;  (c) spellbound
;
;  crt0 may be ommitted, but then _GSINIT code like _sdcc_heap_init()
;  must be called manually from main().
;  Additionally initializers for non-static globals wont work without crt0
;--------------------------------------------------------------------------

	.module crt0
	.globl	_main
	.globl  l__INITIALIZER
	.globl	s__INITIALIZED
	.globl  s__INITIALIZER
	.globl  l__DATA
	.globl  s__DATA

	;; Program start: crt0 is linked first, so this is the start of _CODE.
	;; The load address is CODE_LOC of the project.
	.area	_CODE

        ;; Initialise global variables
        call    gsinit
	
	;; call user code
	call	_main
	
	;; end
	ret

	;; Ordering of segments for the linker.
	.area	_HOME
	.area	_INITIALIZER
	.area   _GSINIT
	.area   _GSFINAL

	.area	_DATA
	.area	_INITIALIZED
	.area	_BSEG
	.area   _BSS
	.area   _HEAP

	;; code from this module to be placed in the _GSINIT linkage area
	.area   _GSINIT
gsinit::
	;; clear l__DATA bytes from s__DATA: globals without initializer start with 0, as in C
	ld	hl, #s__DATA
	ld	bc, #l__DATA
gsinit_clear:
	ld	a, b
	or	a, c
	jr	Z, gsinit_copy
	ld	(hl), #0
	inc	hl
	dec	bc
	jr	gsinit_clear
gsinit_copy:
	;; copy l_INITIALIZER bytes from s_INITIALIZER to s_INITIALIZED
	ld	bc, #l__INITIALIZER
	ld	a, b
	or	a, c
	jr	Z, gsinit_next
	ld	de, #s__INITIALIZED
	ld	hl, #s__INITIALIZER
	ldir
gsinit_next:
	.area   _GSFINAL
	ret
