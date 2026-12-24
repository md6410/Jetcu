/*
 * For the loader of update/: the first 64 KB of the flash. The journal after it is empty in
 * the file, so that a programmer clears it: what it says belongs to the programs before.
 */
ENTRY(Reset_Handler)

MEMORY {
	itcm (rx)  : ORIGIN = 0x00000000, LENGTH = 128K
	dtcm (rw)  : ORIGIN = 0x20000000, LENGTH = 128K - 64
	crash (rw) : ORIGIN = 0x2001FFC0, LENGTH = 64
	ocram (rw) : ORIGIN = 0x20200000, LENGTH = 768K
	flash (rx) : ORIGIN = 0x70000000, LENGTH = 64K
	journal (r) : ORIGIN = 0x70010000, LENGTH = 8K
}

SECTIONS {
	.boot 0x70000000 : {
		KEEP(*(.boot_flash))
		. = 0x1000;
		KEEP(*(.boot_table))
		KEEP(*(.boot_data))
		. = 0x2000;
		KEEP(*(.vectors))
	} > flash

	INCLUDE rt1064_sections.ld

	.journal : { KEEP(*(.journal)) } > journal
}
