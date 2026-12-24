/*
 * For a program that the loader of update/ starts and replaces: 1 MB after the first 128 KB.
 * The head of the program (jl_image in update/jl_update.h) is in the section .image_head.
 */
ENTRY(Reset_Handler)

MEMORY {
	itcm (rx)  : ORIGIN = 0x00000000, LENGTH = 128K
	dtcm (rw)  : ORIGIN = 0x20000000, LENGTH = 128K - 64
	crash (rw) : ORIGIN = 0x2001FFC0, LENGTH = 64
	ocram (rw) : ORIGIN = 0x20200000, LENGTH = 768K
	flash (rx) : ORIGIN = 0x70020000, LENGTH = 1M
}

SECTIONS {
	/DISCARD/ : { *(.boot_flash) *(.boot_table) *(.boot_data) }
	.head 0x70020000 : { KEEP(*(.image_head)) } > flash
	.vectors 0x70020400 : { KEEP(*(.vectors)) } > flash

	INCLUDE rt1064_sections.ld
}
