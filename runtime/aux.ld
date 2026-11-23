/*
 * Linker script for A/UX demand-paged (0413) executables.
 *
 * elf2aux turns the result into a COFF file that A/UX maps at address 0:
 * the 0xa8 bytes of headers come first, so .text starts at 0xa8, and the
 * data pages are mapped at 0x400000 plus their file offset.  Everything
 * the program loads must end up in .text, .data or .bss.
 */
OUTPUT_FORMAT("elf32-m68k")
OUTPUT_ARCH(m68k)
ENTRY(_start)

SECTIONS
{
  .text 0xa8 :
  {
    *(.text.unlikely .text.*_unlikely .text.unlikely.*)
    *(.text.startup .text.startup.*)
    *(.text .stub .text.* .gnu.linkonce.t.*)

    /* __istart: opened by crt2.o, closed by crtn.o */
    KEEP (*(SORT_NONE(.init)))

    /* __aux_fini, called by exit() in libaux */
    __aux_fini = .;
    KEEP (*(SORT_NONE(.fini)))
    SHORT (0x4e75)          /* rts */

    . = ALIGN(4);
    KEEP (*(.eh_frame))
    *(.gcc_except_table .gcc_except_table.*)
    . = ALIGN(4);
    _etext = .;
    PROVIDE (etext = .);
  }

  /* read-only data goes here too, as with A/UX's cc: libc's sscanf (through
     ungetc) and old programs write to string literals */
  .data ALIGN(4) + 0x400000 :
  {
    *(.rodata .rodata.* .gnu.linkonce.r.*)
    *(.rodata1)
    *(.data .data.* .gnu.linkonce.d.*)
    *(.data1)
    *(.sdata .sdata.* .gnu.linkonce.s.*)
    . = ALIGN(4);
    KEEP (*crtbegin.o(.ctors))
    KEEP (*(EXCLUDE_FILE (*crtend.o) .ctors))
    KEEP (*(SORT(.ctors.*)))
    KEEP (*(.ctors))
    KEEP (*crtbegin.o(.dtors))
    KEEP (*(EXCLUDE_FILE (*crtend.o) .dtors))
    KEEP (*(SORT(.dtors.*)))
    KEEP (*(.dtors))
    *(.tm_clone_table)
    . = ALIGN(4);
    _edata = .;
    PROVIDE (edata = .);
  }

  .bss :
  {
    __bss_start = .;
    *(.sbss .sbss.* .gnu.linkonce.sb.*)
    *(.bss .bss.* .gnu.linkonce.b.*)
    *(COMMON)
    . = ALIGN(4);
    _end = .;
    PROVIDE (end = .);
  }

  /* Debugging information stays in the ELF file (see --keep-elf). */
  .comment       0 : { *(.comment) }
  .debug          0 : { *(.debug) }
  .line           0 : { *(.line) }
  .debug_aranges  0 : { *(.debug_aranges) }
  .debug_pubnames 0 : { *(.debug_pubnames) }
  .debug_info     0 : { *(.debug_info .gnu.linkonce.wi.*) }
  .debug_abbrev   0 : { *(.debug_abbrev) }
  .debug_line     0 : { *(.debug_line .debug_line.* .debug_line_end) }
  .debug_frame    0 : { *(.debug_frame) }
  .debug_str      0 : { *(.debug_str) }
  .debug_loc      0 : { *(.debug_loc) }
  .debug_macinfo  0 : { *(.debug_macinfo) }
  .debug_pubtypes 0 : { *(.debug_pubtypes) }
  .debug_ranges   0 : { *(.debug_ranges) }
  .debug_macro    0 : { *(.debug_macro) }
  .debug_addr     0 : { *(.debug_addr) }
  .debug_line_str 0 : { *(.debug_line_str) }
  .debug_loclists 0 : { *(.debug_loclists) }
  .debug_rnglists 0 : { *(.debug_rnglists) }
  .debug_str_offsets 0 : { *(.debug_str_offsets) }

  /DISCARD/ : { *(.note.GNU-stack) *(.gnu_debuglink) *(.gnu.lto_*) *(.note.gnu.build-id) }
}
