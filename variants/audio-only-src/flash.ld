ENTRY(reset_handler)
MEMORY {
    PLAYER (rx) : ORIGIN = 0x00000000, LENGTH = 0x1000
    AUDIO (r) : ORIGIN = 0x00001000, LENGTH = 0x7e000
    RAM (rwx) : ORIGIN = 0x20000000, LENGTH = 0x20000
}
SECTIONS {
    .text : { KEEP(*(.vectors)) *(.text .text.* .rodata .rodata.*) } > PLAYER
    .ARM.exidx : { *(.ARM.exidx*) } > PLAYER
    .bss (NOLOAD) : ALIGN(4) {
        __bss_start = .;
        *(.bss .bss.* COMMON)
        . = ALIGN(4);
        __bss_end = .;
    } > RAM
    .data : { *(.data .data.*) } > RAM AT> PLAYER
    __stack_top = ORIGIN(RAM) + LENGTH(RAM);
    ASSERT(SIZEOF(.data) == 0, "initialized RAM is unsupported")
    ASSERT(__stack_top - __bss_end >= 4096, "not enough stack space")
    .audio : { KEEP(*(.audio)) } > AUDIO
}
