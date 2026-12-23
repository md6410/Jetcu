MEMORY { R(rwx) : ORIGIN = 0, LENGTH = 3M }
ENTRY(reset)
SECTIONS {
 .text : { KEEP(*(.vec)) *(.text*) *(.rodata*) } >R
 .ARM.exidx : { *(.ARM*) } >R
 .data : { *(.data*) } >R
 .bss : { *(.bss*) *(COMMON) } >R
}
_estack = 0x3F0000;
