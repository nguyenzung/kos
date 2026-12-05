#ifndef MULTIBOOTHEADER_H
#define MULTIBOOTHEADER_H

#include <kernel/type.h>
#include <kernel/utils.h>

namespace kernel
{

#define MULTIBOOT_FRAMEBUFFER_INDEXED      0
#define MULTIBOOT_FRAMEBUFFER_RGB          1
#define MULTIBOOT_FRAMEBUFFER_EGA_TEXT     2

typedef struct MultibootHeader
{
    uint32 totalSize;
    uint32 reseved;
} MultibootHeader;

typedef struct MultibootTag 
{
    uint32 type;
    uint32 size;
} MultibootTag;

// Multiboot2 spec §3.6.12 (GRUB multiboot2.h: multiboot_tag_framebuffer).
// framebuffer_addr is u64: a 32-bit field here shifted every later field
// (pitch read the address high half, width read pitch, ...), and an address
// above 4GB (possible with UEFI GOP) would be truncated.
typedef struct MultibootTagFrameBuffer
{
    MultibootTag tag;
    uint64  address;
    uint32  pitch;
    uint32  width;
    uint32  height;
    uint8   bpp;
    uint8   type;
    uint16  reserved;
    union
    {
        struct
        {
            // MULTIBOOT_FRAMEBUFFER_INDEXED: palette entries (r,g,b bytes) follow inline
            uint16 framebufferPaletteNumColors;
        };
        struct
        {
            uint8 framebufferRedFieldPosition;
            uint8 framebufferRedMaskSize;
            uint8 framebufferGreenFieldPosition;
            uint8 framebufferGreenMaskSize;
            uint8 framebufferBlueFieldPosition;
            uint8 framebufferBlueMaskSize;
        };
    };
} __attribute__ ((packed)) MultibootTagFrameBuffer;

static_assert(__builtin_offsetof(MultibootTagFrameBuffer, address) == 8, "Multiboot2 framebuffer_addr offset");
static_assert(__builtin_offsetof(MultibootTagFrameBuffer, pitch) == 16, "Multiboot2 framebuffer_pitch offset");
static_assert(__builtin_offsetof(MultibootTagFrameBuffer, bpp) == 28, "Multiboot2 framebuffer_bpp offset");
static_assert(__builtin_offsetof(MultibootTagFrameBuffer, framebufferRedFieldPosition) == 32, "Multiboot2 color_info offset");

// Multiboot2 spec §3.6.15-16: tags 14/15 carry a copy of the ACPI RSDP right
// after the tag header. GRUB provides them on both BIOS and UEFI.
#define MULTIBOOT_TAG_TYPE_ACPI_OLD         14
#define MULTIBOOT_TAG_TYPE_ACPI_NEW         15

class Multiboot    
{
public:
    MultibootHeader *mbHeader;
    MultibootTagFrameBuffer *frameBuffer;
    MultibootTag *acpiOld;          // ACPI 1.0 RSDP (revision 0)
    MultibootTag *acpiNew;          // ACPI 2.0+ RSDP (revision >= 2)
    
    Multiboot();
    ~Multiboot();
    
    DEF_MODULE_INSTANCE(Multiboot)
    
    void initializeInLegacyMode(void *multibootAddress);
    
    MultibootHeader *getMultibootHeader();
    MultibootTagFrameBuffer * getFrameBuffer();
    void *getRSDP();                // RSDP copy, ACPI 2.0+ preferred; nullptr if none
};

}

#endif // MULTIBOOTHEADER_H
