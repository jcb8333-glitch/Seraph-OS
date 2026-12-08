#include "boot.h"
#include "os/font.h"
#include "libc/string.h"

extern EFI_GRAPHICS_OUTPUT_PROTOCOL* gop;

static struct {
    int ready;
    uint32_t row, col;
    uint32_t numRows, numCols;
    uint32_t scale;
    uint32_t fg, bg;
    uint32_t c_ok, c_fail, c_frame;
} con;

static inline void plot_pixel(uint32_t x, uint32_t y, uint32_t pixel){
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

void init_boot_log(void){
    if (gop == NULL || gop->Mode == NULL || gop->Mode->Info == NULL)return;
    const EFI_GRAPHICS_OUTPUT_MODE_INFORMATION* info = gop->Mode->Info;

    con.scale = info->HorizontalResolution >= 1600 ? 4 : 1;
    con.numCols = info->HorizontalResolution / (FONT_W * con.scale);
    con.numRows = info->VerticalResolution / (FONT_H * con.scale);

    con.fg = pack_rgb(192,192,192);
    con.bg = pack_rgb(0,0,0);
    con.c_ok = pack_rgb(0,192,0);
    con.c_fail = pack_rgb(192,0,0);
    con.c_frame = pack_rgb(192,192,192);
    con.col = con.row = 0;
    con.ready = 1;
}

static void console_write_glyph(uint32_t col, uint32_t row, char c, uint32_t fg){
    const unsigned char* glyph = font8x8[c];
    const uint32_t x0 = col * FONT_W * con.scale;
    const uint32_t y0 = row * FONT_H * con.scale;

    for (uint32_t gy = 0; gy < FONT_H; gy++){
        for (uint32_t gx = 0; gx < FONT_W; gx++){
            uint32_t color = (glyph[gy] >> gx) & 1 ? fg : con.bg;
            for (uint32_t sy = 0; sy < con.scale; sy++){
                for (uint32_t sx = 0; sx < con.scale; sx++){
                    plot_pixel(x0 + gx * con.scale + sx, y0 + gy * con.scale + sy, color);
                }
            }
        }
    }
}

void clear_console(void){
    const EFI_GRAPHICS_OUTPUT_MODE_INFORMATION* info = gop->Mode->Info;
    for (uint32_t y = 0; y < info->VerticalResolution; y++){
        for (uint32_t x = 0; x < info->HorizontalResolution; x++){
            plot_pixel(x,y,con.bg);
        }
    }
}

static void console_scroll(void){
    const EFI_GRAPHICS_OUTPUT_MODE_INFORMATION* info = gop->Mode->Info;
    const uint32_t cellHeight = 8 * con.scale;
    uint32_t* fb = (uint32_t*)(uintptr_t)gop->Mode->FrameBufferBase;
    memmove(fb, fb + (uint64_t)cellHeight * info->PixelPerScanLine, 
        (uint64_t)(info->VerticalResolution - cellHeight) * info->PixelPerScanLine * 4);

    for (uint32_t y = info->VerticalResolution - cellHeight; y < info->VerticalResolution; y++){
        for (uint32_t x = 0; x < info->HorizontalResolution; x++){
            plot_pixel(x, y, con.bg);
        }
    }
}

static void console_newline(void){
    con.col = 0;
    if ( ++con.row >= con.numRows){
        con.row = con.numRows -1;
        console_scroll();
    }
}

static void console_put_c(char c, uint32_t color){
    if (c == '\n') {console_newline(); return;}
    if (c == '\r') {con.col = 0; return;}
    if (con.col >= con.numCols) console_newline();
    console_write_glyph(con.col++, con.row, c, color);
}

void console_put_s(const char* str, uint32_t color){
    while (*str) console_put_c(*str++, color);
}

void console_print_status(EFI_STATUS status){
    if (EFI_ERROR(status)){
        console_put_c('[', GOP_WHITE);
        console_put_s(" FAIL ", GOP_RED);
        console_put_c(']', GOP_WHITE);
    } else {
        console_put_c('[', GOP_WHITE);
        console_put_s(" OK ", GOP_GREEN);
        console_put_c(']', GOP_WHITE);
    }
}