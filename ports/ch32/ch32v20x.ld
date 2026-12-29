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
        *machine_pin.o(.text .text.mp_hal_pin_* .text.machine_pin_call .text.machine_pin_obj_call .text.machine_pin_value .text.machine_pin_o* .text.machine_pin_irq_handler .text.machine_pin_l* .text.pin_* .rodata.machine_pin_type .rodata.machine_pin_table .srodata.machine_pin*)
        *machine_spi.o(.text .text.*)
        *py/vm.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *py/gc.o(.text .text.gc_[!di]* .text.gc_is_locked .text.gc_info_fast .text.gc_d[!u]*)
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
        *softtimer.o(.text .text.*)
        *mpirq.o(.text .text.*)
        *py/pairheap.o(.text .text.*)
        *py/ringbuf.o(.text .text.*)
        *string0.o(.text .text.*)
        /* Only what is common: 64-bit division and conversions are rare. */
        *libgcc.a:addsf3.o(.text .text.* .rodata .rodata.*)
        *libgcc.a:subsf3.o(.text .text.* .rodata .rodata.*)
        *libgcc.a:mulsf3.o(.text .text.* .rodata .rodata.*)
        *libgcc.a:divsf3.o(.text .text.* .rodata .rodata.*)
        *libgcc.a:fixsfsi.o(.text .text.* .rodata .rodata.*)
        *libgcc.a:floatsisf.o(.text .text.* .rodata .rodata.*)
        *libgcc.a:eqsf2.o(.text .text.* .rodata .rodata.*)
        *libgcc.a:lesf2.o(.text .text.* .rodata .rodata.*)
        *libgcc.a:gesf2.o(.text .text.* .rodata .rodata.*)
        *libgcc.a:_clz.o(.text .text.* .rodata .rodata.*)
        *libgcc.a:_clzsi2.o(.text .text.* .rodata .rodata.*)
        *libgcc.a:_ctzsi2.o(.text .text.* .rodata .rodata.*)
        *libgcc.a:_ashldi3.o(.text .text.* .rodata .rodata.*)
        *libgcc.a:_ashrdi3.o(.text .text.* .rodata .rodata.*)
        *libgcc.a:save-restore.o(.text .text.* .rodata .rodata.*)

        /* Drawing: arrays, framebuf and the frozen display modules.  An
           instruction takes about 30 cycles in slow flash. */
        *py/cstack.o(.text .text.*)
        *py/objarray.o(.text .text.* .rodata .rodata.* .srodata .srodata.*)
        *py/objstr.o(.text.bytes_make_new* .text.mp_obj_new_str_type_from_vstr .text.mp_obj_new_bytes_from_vstr .text.mp_obj_str_get_buffer .rodata.mp_type_bytes)
        *py/modbuiltins.o(.text.mp_builtin_min* .text.mp_builtin_max* .rodata.mp_module_builtins_globals* .srodata.mp_module_builtins_globals*)
        *extmod/modframebuf.o(.text.framebuf_poly .text.poly_int .text.rgb565_* .text.fill_rect .text.setpixel* .text.line .text.framebuf_make_new* .text.framebuf_fill .text.framebuf_rect .text.framebuf_ellipse .text.draw_ellipse_points .text.framebuf_args .rodata.formats .rodata.mp_type_framebuf .rodata.framebuf_locals_dict* .rodata.framebuf_module_globals* .srodata.framebuf*)
        *extmod/machine_spi.o(.rodata.machine_spi_* .rodata.mp_machine_spi_* .srodata.mp_machine_spi_*)
        *frozen_content.o(.rodata.fun_data_rostro_* .rodata.fun_data_st7789_* .rodata.const_qstr_table_data_rostro .rodata.const_qstr_table_data_st7789 .rodata.mp_qstr_frozen_const_pool .rodata.mp_qstr_frozen_const_hashes)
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
