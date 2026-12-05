BUILD_DIR=build
TARGET	= $(BUILD_DIR)/kos.iso

MAP	= $(BUILD_DIR)/kernel.map
LSS	= $(BUILD_DIR)/kernel.lss

CXX = x86_64-linux-gnu-g++
LD 	?= x86_64-elf-ld
AS 	= nasm # Force use nasm

CXXFLAGS = -I./include 
CXXFLAGS += -std=c++14
CXXFLAGS += -fno-stack-protector 
CXXFLAGS += -fno-exceptions
CXXFLAGS += -fno-rtti  
CXXFLAGS += -nostdlib
CXXFLAGS += -mgeneral-regs-only
CXXFLAGS += -MMD
CXXFLAGS += -O0
CXXFLAGS += -mno-red-zone
CXXFLAGS += -ffreestanding

ASFLAGS = -felf64 

LDFLAGS = -T kernel.ld -nostdlib -n
LDFLAGS += -Map=$(MAP)

CPP_HEAD_FILES := $(shell find . -name *.h)
CPP_SOURCE_FILES := $(shell find . -name *.cpp)
CPP_OBJ_FILES := $(patsubst ./%.cpp, $(BUILD_DIR)/%.o, $(CPP_SOURCE_FILES))

ASM_SOURCE_FILES := $(shell find . -name *.s)
ASM_OBJ_FILES := $(patsubst ./%.s, $(BUILD_DIR)/%.o, $(ASM_SOURCE_FILES))


.PHONY: all clean info demo uefi install deps

# Packages needed to build and run kos (Debian/Ubuntu):
#   nasm                 assembler for *.s
#   g++, binutils        x86_64-linux-gnu-g++, ld, objdump
#   grub-common          grub-mkrescue
#   grub-efi-amd64-bin   /usr/lib/grub/x86_64-efi used by grub-mkrescue
#   grub-pc-bin          BIOS boot support for the ISO
#   xorriso, mtools      required by grub-mkrescue (ISO + EFI FAT image via mformat)
#   qemu-system-x86      'make demo'
#   ovmf                 'make uefi' (/usr/share/ovmf/OVMF.fd)
DEPS = nasm g++ binutils grub-common grub-efi-amd64-bin grub-pc-bin xorriso mtools qemu-system-x86 ovmf

info: $(ASM_SOURCE_FILES)
	@echo $(ASM_SOURCE_FILES)

all:  $(TARGET)

$(TARGET): $(ASM_OBJ_FILES) $(CPP_OBJ_FILES) $(CPP_HEAD_FILES) kernel.ld
	$(LD) -o $(BUILD_DIR)/kernel.bin $(LDFLAGS) $(CPP_OBJ_FILES) $(ASM_OBJ_FILES) && \
	cp $(BUILD_DIR)/kernel.bin iso/boot && \
	grub-mkrescue /usr/lib/grub/x86_64-efi -o $@ iso

$(ASM_OBJ_FILES): $(BUILD_DIR)/%.o : %.s
	@echo $@ $<
	@mkdir -pv $(dir $@)
	$(AS) $(ASFLAGS) $< -o $@

$(CPP_OBJ_FILES): $(BUILD_DIR)/%.o : %.cpp 
	@echo $@ $<
	@mkdir -pv $(dir $@)
	$(CXX) $(CXXFLAGS)  -c $< -o $@

$(LSS): $(BUILD_DIR)/kernel.bin
	@echo Creating .lss ...
	@mkdir -pv $(dir $@)
	@objdump -S $< > $@

deps:
	sudo apt-get update
	sudo apt-get install -y $(DEPS)

clean:
	rm -rf build

demo:  $(TARGET)
	qemu-system-x86_64 -smp 4,sockets=2,cores=2,maxcpus=4 -cpu host -m 8192M -serial file:kos_serial.log -no-reboot -no-shutdown -cdrom $< --enable-kvm

uefi:  $(TARGET)
	qemu-system-x86_64 -bios /usr/share/ovmf/OVMF.fd -smp 4,sockets=2,cores=2,maxcpus=4 -cpu host -m 8192M -serial file:kos_serial.log -no-reboot -no-shutdown -cdrom $< --enable-kvm

install: $(BUILD_DIR)/kernel.bin
	cp $(BUILD_DIR)/kernel.bin /boot/
	
