#define CYCLES_PER_HBLANK	144

#define NES_PAL_BG	64	

enum {
 Y,U,V
};

typedef union {
 unsigned char *b;
 unsigned short *w;
 unsigned int *l;
} l32_t;


typedef struct {
 unsigned char y,u,v;
} yuv_t;

extern yuv_t nes_pal[65];

extern l32_t back;
extern l32_t blank_back;
extern unsigned char blank_back_store[256*240];

extern int raster_effects;

typedef struct {
 unsigned char bg_color;
 unsigned char ctrl_1, ctrl_2;
 unsigned char vblank, hit;
 unsigned char nattrib[0x800];
 unsigned char sram[0x100];
 unsigned char bg_pal[0x10];
 unsigned char sprite_pal[0x10];
 unsigned short scroll_x[262];
 unsigned char ntable[262];
 unsigned short scroll_y;

 unsigned char latch_lo, latch_hi;
 unsigned char flipflop0, flipflop1;
} ppu_t;

extern ppu_t ppu;

extern int scanline;

extern int run_scroll_x;
extern int run_ntable;

extern  byte (*ppu_read[16])(word Addr);
extern  void (*ppu_write[16])(word Addr, byte Value);

extern byte RdPPU(word Addr);
extern void WrPPU(word Addr, byte Value);

extern unsigned char pat[0x2000];

void frame(void);
