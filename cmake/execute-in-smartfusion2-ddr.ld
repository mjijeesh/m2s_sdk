/*
 * cmake/execute-in-smartfusion2-ddr.ld
 * Linker script for applications loaded into 64 MB DDR2 (0xA0000000) by
 * 12_ddr_bootloader (or GDB) and executed after remapping DDR2 -> 0x00000000.
 *
 * Memory Split (64 MB DDR2 + 64 KB internal eSRAM):
 *   - 0x00000000 .. 0x01FFFFFF (32 MB) : Cached Code, Fonts & Read-Only Assets
 *   - 0xA2000000 .. 0xA3FFFFFF (32 MB) : Coherent Read/Write .data, .bss & Heap
 *   - 0x20000000 .. 0x2000FFFF (64 KB) : Zero-wait-state Cortex-M3 Main Stack
 */
OUTPUT_FORMAT("elf32-littlearm", "elf32-bigarm", "elf32-littlearm")
GROUP(-lc -lgcc -lm)
OUTPUT_ARCH(arm)
ENTRY(Reset_Handler)
SEARCH_DIR(.)
__DYNAMIC = 0;

MEMORY
{
    external_ram      (rx)  : ORIGIN = 0x00000000, LENGTH = 32M
    data_external_ram (rw)  : ORIGIN = 0xA2000000, LENGTH = 32M
    esram             (rwx) : ORIGIN = 0x20000000, LENGTH = 64K
}

ESRAM_START_ADDRESS = 0x20000000;
ESRAM_SIZE          = 64K;
MAIN_STACK_SIZE     = 16K;
MIN_SIZE_HEAP       = 64K;
TOP_OF_MDDR         = 0xA4000000;

PROVIDE(__main_stack_start = ESRAM_START_ADDRESS + ESRAM_SIZE);
PROVIDE(__process_stack_start = __main_stack_start - MAIN_STACK_SIZE);
PROVIDE(_estack = __main_stack_start);
PROVIDE(__mirrored_nvm = 0);
PROVIDE(__smartfusion2_memory_remap = 2);

SECTIONS
{
    .vector_table : ALIGN(0x10)
    {
        __vector_table_load = LOADADDR(.vector_table);
        __vector_table_start = .;
        __vector_table_vma_base_address = .;
        KEEP(*(.isr_vector))
        . = ALIGN(0x10);
        _evector_table = .;
    } >external_ram

    .boot_code : ALIGN(0x10)
    {
        *(.boot_code)
        . = ALIGN(0x10);
    } >external_ram

    .text : ALIGN(0x10)
    {
        CREATE_OBJECT_SYMBOLS
        __text_load = LOADADDR(.text);
        __text_start = .;
        *(.text .text.* .gnu.linkonce.t.*)
        *(.plt)
        *(.gnu.warning)
        *(.glue_7t) *(.glue_7) *(.vfp11_veneer)

        . = ALIGN(0x4);
        KEEP(*crtbegin.o(.ctors))
        KEEP(*(EXCLUDE_FILE(*crtend.o) .ctors))
        KEEP(*(SORT(.ctors.*)))
        KEEP(*crtend.o(.ctors))
        KEEP(*crtbegin.o(.dtors))
        KEEP(*(EXCLUDE_FILE(*crtend.o) .dtors))
        KEEP(*(SORT(.dtors.*)))
        KEEP(*crtend.o(.dtors))

        *(.rodata .rodata.* .gnu.linkonce.r.*)
        *(.ARM.extab* .gnu.linkonce.armextab.*)
        *(.gcc_except_table)
        *(.eh_frame_hdr)
        *(.eh_frame)

        KEEP(*(.vector_table))
        KEEP(*(.init))
        KEEP(*(.fini))

        PROVIDE_HIDDEN(__preinit_array_start = .);
        KEEP(*(.preinit_array))
        PROVIDE_HIDDEN(__preinit_array_end = .);
        PROVIDE_HIDDEN(__init_array_start = .);
        KEEP(*(SORT(.init_array.*)))
        KEEP(*(.init_array))
        PROVIDE_HIDDEN(__init_array_end = .);
        PROVIDE_HIDDEN(__fini_array_start = .);
        KEEP(*(.fini_array))
        KEEP(*(SORT(.fini_array.*)))
        PROVIDE_HIDDEN(__fini_array_end = .);
        . = ALIGN(0x10);
    } >external_ram

    __exidx_start = .;
    .ARM.exidx :
    {
        *(.ARM.exidx* .gnu.linkonce.armexidx.*)
    } >external_ram
    __exidx_end = .;
    _etext = .;
    PROVIDE(__text_end = .);

    /* LMA packed right after _etext so objcopy -O binary creates a small flat .bin! */
    .data : ALIGN(0x10)
    {
        __data_load = LOADADDR(.data);
        _sidata = LOADADDR(.data);
        __data_start = .;
        _sdata = .;
        KEEP(*(.jcr))
        *(.got.plt) *(.got)
        *(.shdata)
        *(.data .data.* .gnu.linkonce.d.*)
        . = ALIGN(0x10);
        _edata = .;
    } >data_external_ram AT>external_ram

    .bss (NOLOAD) : ALIGN(0x10)
    {
        __bss_start__ = .;
        _sbss = .;
        *(.shbss)
        *(.bss .bss.* .gnu.linkonce.b.*)
        *(COMMON)
        . = ALIGN(0x10);
        __bss_end__ = .;
        _end = .;
        __end = _end;
        _ebss = .;
        PROVIDE(end = .);
    } >data_external_ram

    .heap (NOLOAD) : ALIGN(0x10)
    {
        __heap_start__ = .;
        . += MIN_SIZE_HEAP;
        . += (ABSOLUTE(TOP_OF_MDDR) - .);
        . = ALIGN(0x10);
        _eheap = .;
    } >data_external_ram

    .stack (NOLOAD) : ALIGN(0x10)
    {
        __stack_start__ = .;
        . += MAIN_STACK_SIZE;
        . = ALIGN(0x10);
        _estack = .;
    } >esram

    /DISCARD/ : { *(.note.GNU-stack) }
}