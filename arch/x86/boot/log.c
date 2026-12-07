#include "boot.h"

extern EFI_GRAPHICS_OUTPUT_PROTOCOL* gop;

static inline void plot_pixel(int x, int y, uint32_t pixel){
    const EFI_GRAPHICS_OUTPUT_MODE_INFORMATION* info = gop->Mode->Info;
    if (x >= info->HorizontalResolution || y >= info->VerticalResolution) return;

    volatile uint32_t* fb = (volatile uint32_t*)(uintptr_t)gop->Mode->FrameBufferBase;
    fb[(uint64_t)y * info->PixelPerScanLine + x] = pixel;
}

static uint32_t pack_color_mask(uint8_t c, uint32_t mask){
    if (mask == 0) return 0;
    uint32_t shift = (uint32_t)__builtin_ctz(mask);
    uint32_t size = (uint32_t)__builtin_popcount(mask >> shift);
    return ((uint32_t)c >> (8 - size)) << shift;
}

uint32_t pack_rgb(uint8_t r, uint8_t g, uint8_t b){
    const EFI_GRAPHICS_OUTPUT_MODE_INFORMATION* info = gop->Mode->Info;
    switch (info->PixelFormat){
        case PixelRedGreenBlueReserved8BitPerColor:
            return ((uint32_t)b << 16 | (uint32_t)g << 8) | r;
        case PixelBlueGreenRedReserved8BitPerColor:
            return ((uint32_t)r << 16 | (uint32_t)g << 8) | b;
        case PixelBitMask:
            return pack_color_mask(r, info->PixelInformation.RedMask) |
                   pack_color_mask(g, info->PixelInformation.GreenMask) |
                   pack_color_mask(b, info->PixelInformation.BlueMask);
        default:
            return 0;
        }
}

void gop_test(void){
    if (gop == NULL || gop->Mode == NULL || gop->Mode->Info == NULL)return;
    const uint32_t w = gop->Mode->Info->HorizontalResolution;
    const uint32_t h = gop->Mode->Info->VerticalResolution;

    static const uint8_t bars[8][3] = {
        {255,255,255}, 
        {255,255,0}, 
        {0,255,255}, 
        {0,255,0},
        {255,0,255},
        {255,0,0},
        {0,0,255},
        {0,0,0}
    };

    uint32_t color[8];
    for (int i = 0; i < 8; i++){
        color[i] = pack_rgb(bars[i][0], bars[i][1], bars[i][2]);
    }

    for (uint32_t y = 0; y < h; y++){
        for(uint32_t x = 0; x < w; x++){
            plot_pixel(x, y, color[(uint64_t)x * 8 / w]);
        }
    }
}