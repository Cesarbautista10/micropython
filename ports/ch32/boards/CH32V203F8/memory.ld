/* CH32V203x8: 224K of flash, of which the first 64K run with zero wait states.
   The rest is executable too, but slower. */
MEMORY
{
    FLASH    (rx)  : ORIGIN = 0x08000000, LENGTH = 200K
    FLASH_FS (r)   : ORIGIN = 0x08032000, LENGTH = 24K
    RAM      (xrw) : ORIGIN = 0x20000000, LENGTH = 20K
}

_fast_flash_end = ORIGIN(FLASH) + 64K;
_stack_size = 4K;
_minimum_heap_size = 12K;
