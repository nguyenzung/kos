#include <driver/vesa.h>
#include <kernel/multiboot.h>
#include <driver/serial.h>
#include <stdlib/string.h>

using namespace driver;
using namespace kernel;

IMPL_MODULE_INSTANCE(VESA)

VESA::VESA()
    :frameBuffer(nullptr)
{
    VESA::instance = this;   
    // Zero size means "no framebuffer": Kernel::loadGraphics() skips such a device.
    this->width = 0;
    this->height = 0;
    this->depth = 0;
}

VESA::~VESA()
{
    
}

void VESA::setupVideoMode()
{
    driver::SERIAL::getInstance()->printSerial("\n VESA Setup Video Mode ");
    Multiboot * multiboot = Multiboot::getInstance();
    MultibootTagFrameBuffer *frameBuffer = multiboot->getFrameBuffer();
    // The framebuffer tag is optional in our Multiboot2 header (flags = 1), so GRUB
    // may boot without one. Keep width/height at 0 so no drawing reaches this device.
    if (frameBuffer == nullptr)
    {
        driver::SERIAL::getInstance()->printSerial("\n VESA: no framebuffer from bootloader, graphics disabled ");
        return;
    }
    // All geometry comes from the tag: GRUB may set a mode other than the one our
    // header asks for (UEFI GOP often lacks 1024x768), and pitch can be padded.
    this->frameBuffer = (void*)frameBuffer->address;
    this->width = frameBuffer->width;
    this->height = frameBuffer->height;
    this->depth = (frameBuffer->bpp + 7) / 8;
    this->pitch = frameBuffer->pitch;
    this->redPosition = frameBuffer->framebufferRedFieldPosition;
    this->redMaskSize = frameBuffer->framebufferRedMaskSize;
    this->greenPosition = frameBuffer->framebufferGreenFieldPosition;
    this->greenMaskSize = frameBuffer->framebufferGreenMaskSize;
    this->bluePosition = frameBuffer->framebufferBlueFieldPosition;
    this->blueMaskSize = frameBuffer->framebufferBlueMaskSize;
    this->clearScreen(0xff,0x00,0x00);
}

void VESA::drawPixel(uint16 x, uint16 y, uint8 r, uint8 g, uint8 b)
{
    if (frameBuffer == nullptr)
        return;
    if (x >= width || y >= height)
        return;
    // Scale each 8-bit channel to its mask size and place it at its bit offset,
    // then store the pixel little-endian in depth bytes (covers 15/16/24/32 bpp).
    uint32 pixel = ((uint32)(r >> (8 - redMaskSize)) << redPosition)
                 | ((uint32)(g >> (8 - greenMaskSize)) << greenPosition)
                 | ((uint32)(b >> (8 - blueMaskSize)) << bluePosition);
    uint8 *address = (uint8*)frameBuffer + (uint64)y * pitch + (uint64)x * depth;
    for (uint8 i = 0; i < depth; ++i)
        address[i] = (pixel >> (8 * i)) & 0xff;
}

void VESA::drawRectangle(uint16 x, uint16 y, uint16 w, uint16 h, uint8 r, uint8 g, uint8 b)
{
    for (int j = y; j < y + h; ++j)
        for (int i = x; i < x + w; ++i)
            this->drawPixel(i, j, r, g, b);        
}

void VESA::clearScreen(uint8 r, uint8 g, uint8 b)
{
    this->drawRectangle(0, 0, width, height, r, g, b);
}

