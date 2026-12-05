#ifndef VESA_H
#define VESA_H

#include <kernel/type.h>
#include <kernel/utils.h>
#include <kernel/multiboot.h>

#include <kernel/basegraphicsdevice.h>

using namespace kernel;

namespace driver
{

class VESA: public BaseGraphicsDevice {
public:

protected:    
    // Linear framebuffer as reported by the Multiboot2 framebuffer tag.
    void *frameBuffer;
    uint32 pitch;               // bytes per scanline, may exceed width * depth
    uint8 redPosition;          // bit offset of each channel inside a pixel
    uint8 redMaskSize;          // bits per channel
    uint8 greenPosition;
    uint8 greenMaskSize;
    uint8 bluePosition;
    uint8 blueMaskSize;
    
public:
    VESA();
    ~VESA();
    
    DEF_MODULE_INSTANCE(VESA)
    
    void setupVideoMode() override;
    void drawPixel(uint16 x, uint16 y, uint8 r, uint8 g, uint8 b) override;
    void drawRectangle(uint16 x, uint16 y, uint16 w, uint16 h, uint8 r, uint8 g, uint8 b) override;
    void clearScreen(uint8 r, uint8 g, uint8 b);
};

}

#endif // VESA_H
