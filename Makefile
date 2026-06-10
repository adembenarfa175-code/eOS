# ==============================================================================
# eOS MASTER HIERARCHICAL MAKEFILE (FINAL PRODUCTION BUILD)
# Developer: Professional
# ==============================================================================

CC32      = clang
CFLAGS32  = -target i686-pc-windows-gnu -ffreestanding -O2 -Wall -Wextra -fno-exceptions -fno-rtti
ASM       = nasm

CC16      = clang -target i386-pc-linux-gnu -m16
CFLAGS16  = -ffreestanding -O2 -Wall -Wextra -fno-exceptions -fno-rtti -nostdlib

WIN_OBJS  = build/isr32.o \
            build/kmain.o \
            build/vmm.o \
            build/pm_utils.o \
            build/e95.o \
            build/ntkernel.o \
            build/emainkernel.o \
            build/win32_kernel32.o \
            build/win32_gdi32.o \
            build/win32_user32.o \
            build/desktop.o

DOS_OBJS  = build/dos_isr.o \
            build/msdos_core.o \
            build/dos_video.o \
            build/dos_disk.o

.PHONY: all clean setup_sysroot build_dos build_windows

# عدل هذا السطر في الـ Makefile
all: setup_sysroot sysroot/DOS/IO.SYS sysroot/DOS/MSDOS.SYS sysroot/DOS/COMMAND.COM build_windows BOOTMGR.EXE build/boot.bin

	@echo "================================================================================"
	@echo " [🚀] STAGE 3: ASSEMBLING TARGET FILE-SYSTEM DISTRIBUTION (sysroot)"
	@echo "================================================================================"
	cp build/boot.bin sysroot/
	cp BOOTMGR.EXE sysroot/
	cp build/kernel32.bin sysroot/Windows/System32/
	cp build/kernel32.bin sysroot/Windows/recovery/rec_kernel.bin
	ld.lld -m i386pe --image-base 0x400000 --entry=_WinMain --allow-multiple-definition build/desktop.o build/win32_user32.o build/win32_gdi32.o build/win32_kernel32.o build/ntkernel.o build/emainkernel.o -o "sysroot/Application (x32)/explorer.exe"
	cp BOOTMGR.EXE sysroot/Windows/recovery/
	@echo "================================================================================"
	@echo " [👑] eOS FINALIZED: Tree deploy successfully at ./sysroot/"
	@echo "================================================================================"

setup_sysroot:
	@echo "--> [1/3] Initializing deployment environment directories..."
	mkdir -p build
	mkdir -p sysroot/DOS
	mkdir -p sysroot/Windows/System32
	mkdir -p sysroot/Windows/recovery
	mkdir -p "sysroot/Application (x32)"

build_dos: 
# --- قواعد بناء مكونات الـ DOS منفصلة وموزعة هندسياً ---

# 1. تجميع ملفات كائنات الـ BIOS والـ Devices
build/dos_video.o: eMSDOS/BIOS/VIDEO.ASM
	nasm -f elf32 eMSDOS/BIOS/VIDEO.ASM -o build/dos_video.o

build/dos_disk.o: eMSDOS/BIOS/DISK.ASM
	nasm -f elf32 eMSDOS/BIOS/DISK.ASM -o build/dos_disk.o

build/dos_keyboard.o: eMSDOS/DEV/KEYBOARD.C
	clang -target i386-pc-linux-gnu -m16 -ffreestanding -O2 -nostdlib -IeMSDOS/H -IeMSDOS/INC -c eMSDOS/DEV/KEYBOARD.C -o build/dos_keyboard.o

build/dos_serial.o: eMSDOS/DEV/SERIAL.C
	clang -target i386-pc-linux-gnu -m16 -ffreestanding -O2 -nostdlib -IeMSDOS/H -IeMSDOS/INC -c eMSDOS/DEV/SERIAL.C -o build/dos_serial.o

# ربط ملفات الـ BIOS لإنتاج IO.SYS
sysroot/DOS/IO.SYS: build/dos_video.o build/dos_disk.o build/dos_keyboard.o build/dos_serial.o
	ld.lld -m elf_i386 --image-base 0x700 --oformat binary $^ -o sysroot/DOS/IO.SYS

# 2. تجميع ملفات النواة الصافية والمقاطعات
build/dos_isr.o: eMSDOS/DOS/ISR.ASM
	nasm -f elf32 eMSDOS/DOS/ISR.ASM -o build/dos_isr.o

build/msdos_core.o: eMSDOS/DOS/MSDOS.c
	clang -target i386-pc-linux-gnu -m16 -ffreestanding -O2 -Wall -Wextra -fno-exceptions -fno-rtti -nostdlib -IeMSDOS/H -IeMSDOS/INC -c eMSDOS/DOS/MSDOS.c -o build/msdos_core.o

build/dos_malloc.o: eMSDOS/LIB/MALLOC.C
	clang -target i386-pc-linux-gnu -m16 -ffreestanding -O2 -nostdlib -IeMSDOS/H -IeMSDOS/INC -c eMSDOS/LIB/MALLOC.C -o build/dos_malloc.o

# ربط النواة الصافية لإنتاج MSDOS.SYS
# إذا فشل البناء، استخدم هذا السطر الوحيد للربط:
sysroot/DOS/MSDOS.SYS: build/dos_isr.o build/msdos_core.o build/dos_malloc.o build/dos_video.o
	ld.lld -m elf_i386 --image-base 0x1000 --oformat binary $^ -o sysroot/DOS/MSDOS.SYS

# 3. تجميع مفسر الأوامر ومكاتبه النصية
build/dos_command.o: eMSDOS/CMD/COMMAND.C
	clang -target i386-pc-linux-gnu -m16 -ffreestanding -O2 -IeMSDOS/H -IeMSDOS/INC -c eMSDOS/CMD/COMMAND.C -o build/dos_command.o

build/dos_cmd_api.o: eMSDOS/CMD/API.C
	clang -target i386-pc-linux-gnu -m16 -ffreestanding -O2 -IeMSDOS/H -IeMSDOS/INC -c eMSDOS/CMD/API.C -o build/dos_cmd_api.o

build/dos_printf.o: eMSDOS/LIB/PRINTF.C
	clang -target i386-pc-linux-gnu -m16 -ffreestanding -O2 -IeMSDOS/H -IeMSDOS/INC -c eMSDOS/LIB/PRINTF.C -o build/dos_printf.o

build/dos_string.o: eMSDOS/LIB/STRING.C
	clang -target i386-pc-linux-gnu -m16 -ffreestanding -O2 -IeMSDOS/H -IeMSDOS/INC -c eMSDOS/LIB/STRING.C -o build/dos_string.o

# ربط الـ Shell لإنتاج COMMAND.COM
sysroot/DOS/COMMAND.COM: build/dos_command.o build/dos_cmd_api.o build/dos_printf.o build/dos_string.o
	ld.lld -m elf_i386 --image-base 0x3000 --oformat binary $^ -o sysroot/DOS/COMMAND.COM

# تم استبدال خيارات التبعية الافتراضية بـ -nostdlib المتوافق تماماً مع lld في كافة المنصات
build_windows: $(WIN_OBJS)
	@echo "--> [2/3 - B] Linking 32-bit eWindows 95 Protected Cores & Win32 sub-systems..."
	ld.lld -m i386pe --image-base 0x100000 --entry=_e95_kernel_main --allow-multiple-definition $(WIN_OBJS) -o build/kernel32.bin
	@echo "--> [✔] Windows Kernel linked: build/kernel32.bin is ready."

build/boot.bin: eWindows95/bootloader/boot.asm
	$(ASM) -f bin eWindows95/bootloader/boot.asm -o build/boot.bin

build/bootmgr_main.o: eWindows95/bootloader/bootmgr/main.c
	$(CC32) $(CFLAGS32) -IeWindows95/bootloader/bootmgr -c eWindows95/bootloader/bootmgr/main.c -o build/bootmgr_main.o

BOOTMGR.EXE: build/bootmgr_main.o
	ld.lld -m i386pe --image-base 0x200000 --entry=_bootmgr_main build/bootmgr_main.o -o BOOTMGR.EXE

build/ntkernel.o: eWindows95/kernel/nt3.1/ntkernel.c
	$(CC32) $(CFLAGS32) -IeWindows95/kernel/nt3.1 -c eWindows95/kernel/nt3.1/ntkernel.c -o build/ntkernel.o

build/emainkernel.o: eWindows95/kernel/emainkernel.c
	$(CC32) $(CFLAGS32) -IeWindows95/kernel -c eWindows95/kernel/emainkernel.c -o build/emainkernel.o

build/win32_kernel32.o: eWindows95/win32api/kernel32/kernel32.c
	$(CC32) $(CFLAGS32) -IeWindows95/win32api/kernel32 -c eWindows95/win32api/kernel32/kernel32.c -o build/win32_kernel32.o

build/win32_gdi32.o: eWindows95/win32api/gdi32/gdi32.c
	$(CC32) $(CFLAGS32) -IeWindows95/win32api/gdi32 -c eWindows95/win32api/gdi32/gdi32.c -o build/win32_gdi32.o

build/win32_user32.o: eWindows95/win32api/user32/user32.c
	$(CC32) $(CFLAGS32) -IeWindows95/win32api/user32 -c eWindows95/win32api/user32/user32.c -o build/win32_user32.o

build/desktop.o: eWindows95/apps/desktop.c
	$(CC32) $(CFLAGS32) -c eWindows95/apps/desktop.c -o build/desktop.o

build/isr32.o: eWindows95/kernel/e95/isr32.asm
	$(ASM) -f win32 eWindows95/kernel/e95/isr32.asm -o build/isr32.o

build/kmain.o: eWindows95/kernel/e95/kmain.c
	$(CC32) $(CFLAGS32) -c eWindows95/kernel/e95/kmain.c -o build/kmain.o

build/vmm.o: eWindows95/kernel/e95/vmm.c
	$(CC32) $(CFLAGS32) -c eWindows95/kernel/e95/vmm.c -o build/vmm.o

build/pm_utils.o: eWindows95/kernel/e95/pm_utils.c
	$(CC32) $(CFLAGS32) -c eWindows95/kernel/e95/pm_utils.c -o build/pm_utils.o

build/e95.o: eWindows95/kernel/e95/e95.c
	$(CC32) $(CFLAGS32) -c eWindows95/kernel/e95/e95.c -o build/e95.o

clean:
	rm -rf build/*.o build/*.bin BOOTMGR.EXE sysroot
