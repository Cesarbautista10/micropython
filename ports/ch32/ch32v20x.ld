/* Linker script for CH32V20x.  Memory regions come from the board's memory.ld.

   Code is placed by speed: interrupt handlers and the parts of MicroPython
   that run all the time go first so that they land in zero-wait flash. */

ENTRY(_start)

SECTIONS
{
    .init :
    {
        KEEP(*(.init))
        . = ALIGN(256);
        KEEP(*(.vector))
    } >FLASH

    .text.fast :
    {
        . = ALIGN(4);
        *startup.o(.text .text.*)
        *ch32_it.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *ch32_soc.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *mphalport.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        */uart.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *machine_bitstream.o(.text .text.*)
        *machine_pin.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *machine_spi.o(.text .text.*)
        *py/vm.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *py/gc.o(.text .text.*)
        *py/bc.o(.text .text.*)
        *py/map.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *py/runtime.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *py/nlr*.o(.text .text.*)
        *py/malloc.o(.text .text.*)
        *py/argcheck.o(.text .text.*)
        *py/scheduler.o(.text .text.*)
        *py/smallint.o(.text .text.*)
        *py/sequence.o(.text .text.*)
        *py/obj.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *py/objtype.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *py/objfun.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *py/objlist.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *py/objdict.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *py/objtuple.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *py/objint.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *py/objint_longlong.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *py/objfloat.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *py/objbool.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *py/objrange.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *py/objgenerator.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *py/objboundmeth.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *py/objclosure.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *py/objmodule.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *py/objgetitemiter.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *py/objpolyiter.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *py/objslice.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *py/objcell.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *py/objsingleton.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *py/objnone.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *py/qstr.o(.text .text.*)
        *py/binary.o(.text .text.*)
        *softspi.o(.text .text.*)
        *softtimer.o(.text .text.*)
        *mpirq.o(.text .text.*)
        *py/pairheap.o(.text .text.*)
        *py/ringbuf.o(.text .text.*)
        *string0.o(.text .text.*)
        *libgcc.a:*(.text .text.* .rodata .rodata.*)
        . = ALIGN(4);
        _etext_fast = .;
    } >FLASH

    .text :
    {
        . = ALIGN(4);
        *(.text .text.*)
        *(.rodata .rodata.* .srodata .srodata.*)
        . = ALIGN(4);
        _etext = .;
    } >FLASH

    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.ramfunc)
        . = ALIGN(4);
        *(.data .data.*)
        . = ALIGN(8);
        PROVIDE(__global_pointer$ = . + 0x800);
        *(.sdata .sdata.* .sdata2 .sdata2.*)
        . = ALIGN(4);
        _edata = .;
    } >RAM AT>FLASH
    _sidata = LOADADDR(.data);

    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        _sbss = .;
        *(.sbss .sbss.*)
        *(.bss .bss.*)
        *(COMMON)
        . = ALIGN(16);
        _ebss = .;
    } >RAM

    /* Everything between .bss and the stack is the GC heap. */
    _heap_start = _ebss;
    _estack = ORIGIN(RAM) + LENGTH(RAM);
    _sstack = _estack - _stack_size;
    _heap_end = _sstack;

    _fs_start = ORIGIN(FLASH_FS);
    _fs_size = LENGTH(FLASH_FS);

    /DISCARD/ : { *(.eh_frame*) *(.comment) *(.note*) }
}

ASSERT(_heap_end - _heap_start >= _minimum_heap_size, "GC heap too small")
ASSERT(_etext_fast <= _fast_flash_end, "hot code does not fit in zero-wait flash")
