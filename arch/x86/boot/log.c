#include "boot.h"

extern EFI_GRAPHICS_OUTPUT_PROTOCOL* gop;

static inline void plot_pixel(int x, int y, uint32_t pixel){
    *((uint32_t*)(gop->Mode->FrameBufferBase + 4 * gop->Mode->Info->PixelPerScanLine * y + 4 * x)) = pixel;
}
