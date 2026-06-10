global _bios_set_cursor
global _bios_scroll_window
_bios_set_cursor: equ 0x700 ; افترضنا أن IO.SYS يبدأ عند 0x700
_bios_scroll_window: equ 0x705
