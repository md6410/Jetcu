/*
 * Memory of the RT1064 as it is after a reset: 128 KB ITCM, 128 KB DTCM, 768 KB OCRAM,
 * 4 MB internal flash. For a program that has the flash for itself. With updates:
 * rt1064_loader.ld and rt1064_slot.ld. Give the linker this folder with -L.
 */
ENTRY(Reset_Handler)

MEMORY {
	itcm (rx)  : ORIGIN = 0x00000000, LENGTH = 128K
	dtcm (rw)  : ORIGIN = 0x20000000, LENGTH = 128K - 64
	crash (rw) : ORIGIN = 0x2001FFC0, LENGTH = 64
	ocram (rw) : ORIGIN = 0x20200000, LENGTH = 768K
	flash (rx) : ORIGIN = 0x70000000, LENGTH = 4M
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
}
