/*
 * The part that all linker scripts of the RT1064 share: everything after the vector table.
 * Files whose names start with jl_motor, jl_ident, jl_sixstep, jl_rt_uart, jl_rt_can,
 * jl_rt_flash or jl_rt_system, and everything in the section .fast, run from the ITCM,
 * where nothing has to wait for the flash.
 */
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
		*jl_rt_flash*.o(.text .text.* .rodata .rodata.*)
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

	.bss (NOLOAD) : {
		. = ALIGN(8);
		jl_rt_bss_start = .;
		*(.bss .bss.* COMMON)
		. = ALIGN(8);
		jl_rt_bss_end = .;
	} > dtcm

	/* At a fixed place, so that a loader and its program find the same: the last crash */
	.noinit 0x2001FFC0 (NOLOAD) : { *(.noinit) } > dtcm
	ASSERT(jl_rt_bss_end <= 0x2001FFC0, "no room for the crash record")

	/* Large things that are not used often: __attribute__((section(".slow"))) */
	.slow (NOLOAD) : {
		. = ALIGN(8);
		jl_rt_slow_start = .;
		*(.slow)
		. = ALIGN(8);
		jl_rt_slow_end = .;
	} > ocram

	/DISCARD/ : { *(.comment) }
