#include <kernel/multiboot.h>
#include <kernel/printer.h>
#include <stdlib/string.h>
#include <driver/serial.h>

using namespace kernel;
using namespace driver;

IMPL_MODULE_INSTANCE(Multiboot)

Multiboot::Multiboot()
    :mbHeader(nullptr)
    ,frameBuffer(nullptr)
    ,acpiOld(nullptr)
    ,acpiNew(nullptr)
{
    Multiboot::instance = this;
}

Multiboot::~Multiboot()
{
    
}

void Multiboot::initializeInLegacyMode(void *multibootAddress)
{
    mbHeader = (MultibootHeader*)multibootAddress;
    void *endTagAddress = (multibootAddress + mbHeader->totalSize);
    void *tagAddress = (multibootAddress + 8);
    while (tagAddress < endTagAddress) {
        MultibootTag *tag = (MultibootTag*)tagAddress;
        if (tag->type == 8)
        {
            frameBuffer = (MultibootTagFrameBuffer*)tag;
            frameBuffer->framebufferBlueFieldPosition;
        }
        else if (tag->type == MULTIBOOT_TAG_TYPE_ACPI_OLD)
        {
            acpiOld = tag;
        }
        else if (tag->type == MULTIBOOT_TAG_TYPE_ACPI_NEW)
        {
            acpiNew = tag;
        }
        tagAddress += ((tag->size + 7) & ~7);        
    }
}

MultibootHeader *Multiboot::getMultibootHeader()
{
    return mbHeader;
}

MultibootTagFrameBuffer *Multiboot::getFrameBuffer()
{
    return frameBuffer;
}

void *Multiboot::getRSDP()
{
    MultibootTag *tag = acpiNew ? acpiNew : acpiOld;
    return tag ? (void*)((uint8*)tag + sizeof(MultibootTag)) : nullptr;
}
