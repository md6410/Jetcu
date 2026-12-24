/*
 * Memory of the RT1064 as it is after a reset: 128 KB ITCM, 128 KB DTCM, 768 KB OCRAM,
 * 4 MB internal flash. Files whose names start with jl_motor, jl_ident, jl_sixstep, jl_rt_uart,
 * jl_rt_can or jl_rt_system, and everything in the section .fast, run from the ITCM,
 * where nothing has to wait for the flash.
 */
ENTRY(Reset_Handler)

MEMORY {
	itcm (rx)  : ORIGIN = 0x00000000, LENGTH = 128K
	dtcm (rw)  : ORIGIN = 0x20000000, LENGTH = 128K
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

	.fast 0x00000000 : {
		jl_rt_vectors_ram = .;
		. = 0x400;
		jl_rt_fast_start = .;
		*(.fast .fast.*)
		*jl_motor*.o(.text .text.* .rodata .rodata.*)
		*jl_ident*.o(.text .text.* .rodata .rodata.*)
		*jl_sixstep*.o(.text .text.* .rodata .rodata.*)
		*jl_rt_uart*.o(.text .text.* .rodata .rodata.*)
		*jl_rt_can*.o(.text .text.* .rodata .rodata.*)
		*jl_rt_system*.o(.text .text.* .rodata .rodata.*)
		. = ALIGN(8);
		jl_rt_fast_end = .;
	} > itcm AT > flash
	/* The first 1 KB is empty in the image too: the vectors are written by the start-up */
	jl_rt_fast_from = LOADADDR(.fast) + 0x400;

	.text : {
		. = ALIGN(8);
		*(.text .text.*)
		*(.rodata .rodata.*)
		. = ALIGN(8);
	} > flash

	.ARM.exidx : { *(.ARM.exidx*) } > flash

	/* The stack is below the data: if it grows too large it leaves the memory, and that is
	 * a fault and not damaged data. */
	.stack (NOLOAD) : {
		. += 16K;
		jl_rt_stack_top = .;
	} > dtcm

	.data : {
		jl_rt_data_start = .;
		*(.data .data.*)
		. = ALIGN(8);
		jl_rt_data_end = .;
	} > dtcm AT > flash
	jl_rt_data_from = LOADADDR(.data);

	.noinit (NOLOAD) : { *(.noinit) } > dtcm

	.bss (NOLOAD) : {
		. = ALIGN(8);
		jl_rt_bss_start = .;
		*(.bss .bss.* COMMON)
		. = ALIGN(8);
		jl_rt_bss_end = .;
	} > dtcm

	/* Large things that are not used often: __attribute__((section(".slow"))) */
	.slow (NOLOAD) : {
		. = ALIGN(8);
		jl_rt_slow_start = .;
		*(.slow)
		. = ALIGN(8);
		jl_rt_slow_end = .;
	} > ocram

	/DISCARD/ : { *(.comment) }
}
