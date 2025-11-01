
#include "M6502.h"
#include <stdio.h>

#include <SDL.h>

#include "main.h"
#include "mmap.h"
#include "io.h"

#include "ppu.h"

ppu_t ppu;


int raster_effects = 1;

int scanline;
int run_scroll_x;
int run_ntable;

/* nes_pal {{{ */
yuv_t nes_pal[65] = {

 { 0x7c, 0x82, 0x7b},
 { 0x28, 0xf7, 0x6c},
 { 0x23, 0xdd, 0x70},
 { 0x47, 0xc5, 0x7e},
 { 0x43, 0xaa, 0xbb},
 { 0x40, 0x77, 0xce},
 { 0x44, 0x5e, 0xca},
 { 0x40, 0x61, 0xb8},
 { 0x3c, 0x63, 0x92},
 { 0x4c, 0x5a, 0x4f},
 { 0x44, 0x5e, 0x55},
 { 0x3c, 0x63, 0x5c},
 { 0x38, 0x95, 0x5f},
 { 0x10, 0x80, 0x80},
 { 0x10, 0x80, 0x80},
 { 0x10, 0x80, 0x80},
 { 0xb4, 0x82, 0x7c},
 { 0x65, 0xd1, 0x3b},
 { 0x6d, 0xcd, 0x36},
 { 0x67, 0xd0, 0x81},
 { 0x5d, 0xc0, 0xd8},
 { 0x54, 0x88, 0xe5},
 { 0x6c, 0x45, 0xe1},
 { 0x7d, 0x47, 0xc4},
 { 0x7c, 0x3b, 0x9e},
 { 0x6c, 0x45, 0x36},
 { 0x64, 0x4a, 0x3c},
 { 0x6b, 0x6c, 0x37},
 { 0x63, 0x9b, 0x3d},
 { 0x2a, 0x80, 0x80},
 { 0x17, 0x80, 0x80},
 { 0x17, 0x80, 0x80},
 { 0xe6, 0x81, 0x81},
 { 0x97, 0xb1, 0x3a},
 { 0x87, 0xbb, 0x67},
 { 0x8d, 0xb8, 0x86},
 { 0xa5, 0xa9, 0xb3},
 { 0x8c, 0x85, 0xc8},
 { 0x95, 0x5b, 0xc0},
 { 0xa8, 0x46, 0xb1},
 { 0xad, 0x1d, 0xad},
 { 0xbf, 0x1e, 0x73},
 { 0x9c, 0x56, 0x4c},
 { 0xb2, 0x6d, 0x3a},
 { 0x9b, 0xa2, 0x11},
 { 0x58, 0x80, 0x80},
 { 0x1b, 0x80, 0x80},
 { 0x1b, 0x80, 0x80},
 { 0xeb, 0x80, 0x80},
 { 0xc7, 0x93, 0x5d},
 { 0xb5, 0x9f, 0x7b},
 { 0xbd, 0x9a, 0x8a},
 { 0xc6, 0x94, 0x9b},
 { 0xc5, 0x86, 0x95},
 { 0xc9, 0x6c, 0x92},
 { 0xd3, 0x65, 0x90},
 { 0xca, 0x51, 0x96},
 { 0xd1, 0x46, 0x7b},
 { 0xc8, 0x4c, 0x6a},
 { 0xcb, 0x7d, 0x62},
 { 0xa5, 0xa9, 0x08},
 { 0xba, 0x7d, 0x83},
 { 0x1e, 0x80, 0x80},
 { 0x1e, 0x80, 0x80},
 { 0x00, 0x00, 0x00}, // NES BG PLACE

};
/* }}} */


int vram_dirt = 1;
int dirtmap[32*30*4];

unsigned char nt[256*240*2];

unsigned char pat[0x2000];

l32_t back;
l32_t blank_back;

unsigned char blank_back_store[256*240] = { NES_PAL_BG };

unsigned char nattrib[0x800];

unsigned char bg_pal[0x10];
unsigned char sprite_pal[0x10];

byte pat_read(word Addr) {

}

byte pal_read(word Addr) {
 if((Addr<0x3f00) || (Addr>0x3f1f)) return;
 Addr-=0x3f00;
 Addr&=0x1f;

 if(Addr>0x10)
  return sprite_pal[Addr-0x10];
 else
  return bg_pal[Addr];


}

void pal_write(word Addr, byte Value) {
 if((Addr<0x3f00) || (Addr>0x3f1f)) return;
 Addr-=0x3f00;
 Addr&=0x1f;

 if(Addr>0x10)
  sprite_pal[Addr-0x10] = Value;
 else
  bg_pal[Addr] = Value;

 if(((Addr&0xf)==0) && (Addr>0xf)) {
  ppu.bg_color = Value;
  nes_pal[NES_PAL_BG].y = nes_pal[Value].y;
  nes_pal[NES_PAL_BG].u = nes_pal[Value].u;
  nes_pal[NES_PAL_BG].v = nes_pal[Value].v;
 }


}

byte nattrib_read(word Addr) {
 if(Addr>=0x4000) return 0;
 if((Addr >= 0x2800) && (Addr < 0x3000))
  Addr-=0x800;
 Addr-=0x2000;

 return nattrib[Addr%0x800];

}

void nattrib_write(word Addr, byte Value) {
 int i, x, y, X, Y;
 if(Addr>=0x4000) return;
 if((Addr >= 0x2800) && (Addr < 0x3000))
  Addr-=0x800;
 Addr-=0x2000;

 nattrib[Addr%0x800] = Value;
 vram_dirt = 1;
#define NT (((Addr%0x800)/0x400)*(32*30))

 if((Addr%0x400)<0x3c0) 
  dirtmap[NT + (Addr%0x400)] = 1;
 else {
  i = (Addr%0x400) - 0x3c0;
  x = (i%8)*4;
  y = (i/8)*4;
  for(Y=y;Y<y+4;Y++)
   for(X=x;X<x+4;X++)
    dirtmap[NT + X + (Y*32)] = 1;
 }

#undef NT

}

/* ppu memory map {{{ */
byte (*ppu_read[16])(word Addr) = {
 pat_read,
 pat_read,
 pat_read,
 pat_read,

 pat_read,
 pat_read,
 pat_read,
 pat_read,

 nattrib_read,
 nattrib_read,
 nattrib_read,
 nattrib_read,

 pal_read,
 pal_read,
 pal_read,
 pal_read
};

void (*ppu_write[16])(word Addr, byte Value) = {
 null_write, 
 null_write,
 null_write,
 null_write,

 null_write, 
 null_write,
 null_write,
 null_write,

 nattrib_write,
 nattrib_write,
 nattrib_write,
 nattrib_write,

 pal_write,
 pal_write,
 pal_write,
 pal_write
};
/* }}} */

byte RdPPU(word Addr) {
 return ppu_read[(Addr%0x4000)/0x400](Addr);
}

void WrPPU(word Addr, byte Value) {
 ppu_write[(Addr%0x4000)/0x400](Addr, Value);
}

void draw_nt(unsigned int ntable, unsigned char tile_x,
                                  unsigned char tile_y) {

 unsigned int p, c;
 unsigned int table;
 unsigned int name_x, name_y;

 unsigned short addr;

 int x, y;
 int sx, sy, rx, ry;

 table = (ppu.ctrl_1>>4)&1;


 for(y=(tile_y*8);y<(tile_y*8)+8;y++)
  for(x=(tile_x*8);x<(tile_x*8)+8;x++) {
 
   rx = x;
   ry = y;
 
   name_x = rx/8;
   name_y = ry/8;

   sx = rx%8;
   sy = ry%8;

   addr = ((name_x%32) + ((name_y%30) * 32));
   addr+=  ntable * 0x400;

   p = nattrib[ addr ];

   c = ((pat[(table*0x1000)+(p*16)+sy]>>(7-sx))&1) |
       (((pat[(table*0x1000)+(p*16)+sy+8]>>(7-sx))&1)<<1);

   name_x = rx/32;
   name_y = ry/32;
   addr = ((name_x%8)+((name_y%8) * 8)) + 0x3c0;
   addr += ntable * 0x400;

   p = nattrib[addr];

   name_x = (rx/16)%2;
   name_y = (ry/16)%2;

   c|=((p>>2*(name_x + (name_y<<1))) &3)<<2;

   nt[ x+ (y*256) + (ntable * (256*240))] = c;
  }
}



void draw_back(void) {

 unsigned int c;
 unsigned int ntable;
 unsigned int nnot;
 unsigned int name_x, name_y;
 int q = 0;
 int x, y;
 int rx, ry;
 unsigned int store, load;

 for(y=0;y<240;y++) {
  ntable = ppu.ntable[y];
  ry = ppu.scroll_y + y;
  name_y = ry%240;

  rx = ppu.scroll_x[y];

  for(x=0;x<256/4;x++) {

   nnot = (rx/256)&1;
   name_x = rx%256;
   c = nt[name_x + (256*name_y) + ((256 * 240) * (ntable^nnot))];
#ifdef LSB_FIRST
   store = (c&3) == 0 ? NES_PAL_BG : bg_pal[c];
#else
   store = ((c&3) == 0 ? NES_PAL_BG : bg_pal[c])<<24;
#endif
   rx++;

   nnot = (rx/256)&1;
   name_x = rx%256;
   c = nt[name_x + (256*name_y) + ((256 * 240) * (ntable^nnot))];

#ifdef LSB_FIRST
   store |= ((c&3) == 0 ? NES_PAL_BG : bg_pal[c])<<8;
#else
   store |= ((c&3) == 0 ? NES_PAL_BG : bg_pal[c])<<16;
#endif
   rx++;

   nnot = (rx/256)&1;
   name_x = rx%256;
   c = nt[name_x + (256*name_y) + ((256 * 240) * (ntable^nnot))];
#ifdef LSB_FIRST
   store |= ((c&3) == 0 ? NES_PAL_BG : bg_pal[c])<<16;
#else
   store |= ((c&3) == 0 ? NES_PAL_BG : bg_pal[c])<<8;
#endif
   rx++;

   nnot = (rx/256)&1;
   name_x = rx%256;
   c = nt[name_x + (256*name_y) + ((256 * 240) * (ntable^nnot))];
#ifdef LSB_FIRST
   store |= ((c&3) == 0 ? NES_PAL_BG : bg_pal[c])<<24;
#else
   store |= (c&3) == 0 ? NES_PAL_BG : bg_pal[c];
#endif
   rx++;

   back.l[q++] = store;
  }
 }
}

void draw_sprite(void) {
 int i;
 unsigned int x,y,sx,sy;
 unsigned char fx,fy, prio, hi_bits;

 unsigned char p;
 unsigned char c,dat;

 unsigned char vo, ho;
 unsigned char table;

 table = (ppu.ctrl_1>>3)&1;

 for(i=0;i<64;i++) {
  sy =     ppu.sram[i*4];
  sx =     ppu.sram[(i*4)+3];
  fy =    (ppu.sram[(i*4)+2]>>7)&1;
  fx =    (ppu.sram[(i*4)+2]>>6)&1;
  prio=   (ppu.sram[(i*4)+2]>>5)&1;
  hi_bits= ppu.sram[(i*4)+2]&3;
  p =      ppu.sram[(i*4)+1];

  for(y=sy;y<sy+8;y++)
   for(x=sx;x<sx+8;x++) 
    if( (x>0) && (x<256) && (y>0) && (y<240)) {
     if(fx == 0)
      ho = (7-(x-sx));
     else
      ho = (x-sx);

     if(fy==0)
      vo = y-sy;
     else
      vo = 7-(y-sy);

     c = ((pat[(table*0x1000)+(p*16)+vo]>>ho)&1) |
        (((pat[(table*0x1000)+(p*16)+vo+8]>>ho)&1)<<1);
     
     c|= (hi_bits<<2);

     dat = (c&3)==0 ? 0 : sprite_pal[c];
     
     if(prio == 1) {
      if(back.b[x+(y*256)] == NES_PAL_BG) {
       if(dat !=0)
	back.b[x+(y*256)] = dat;
      }
     } else
      if(dat != 0)
       back.b[x+(y*256)] = dat;

    }
 } 

}

int progression = 0;

void frame(void) {
 int i, x,y;
 l32_t rback;
 l32_t addr0, addr1;
 unsigned int store, load;
 unsigned char c;
 int do_back=0, do_sprite=0, cut8_back=0, cut8_sprite = 0;

 unsigned int ghost, luma;


 cut8_back = ((ppu.ctrl_2>>1)&1);
 cut8_sprite = ((ppu.ctrl_2>>2)&1);
 
 do_back = ((ppu.ctrl_2>>3)&1);
 do_sprite = ((ppu.ctrl_2>>4)&1);

 if(do_back ==1 ) {
  draw_back();
  rback = back;
 } else
  rback = blank_back;

 if(do_sprite==1)
  draw_sprite();

 if((vram_dirt ==1) && (do_back==1) ) {
  for(i=0;i<(32*30*2);i++) {
   if(dirtmap[i] == 1) {
    draw_nt(i/(32*30), i%32, (i%(32*30))/32);
    dirtmap[i] = 0;
   }
  }
 }

 SDL_LockYUVOverlay(d_yuv);

 addr0.b = (unsigned char *)d_yuv->pixels[U];
 addr1.b = (unsigned char *)d_yuv->pixels[V];

 i = 0;
 for(y=0;y<(240/2);y++) {
  for(x=0;x<(256/4);x++) {
   load = rback.l[i];

   store = nes_pal[(load>>8)&0xff].u;
   store|= nes_pal[(load>>24)&0xff].u << 8;
   addr0.w[ (((i/128)*128) + ((i%128)*2))/2] = store&0xffff;

   store = nes_pal[(load>>8)&0xff].v;
   store|= nes_pal[(load>>24)&0xff].v << 8;
   addr1.w[ (((i/128)*128) + ((i%128)*2))/2] = store&0xffff;

   i++;
  }
  i+=(256/4);
 }

 addr0.b = (unsigned char *)d_yuv->pixels[Y];

 if(raster_effects == 0) {
  for(i=0;i<(256*240)/4;i++) {
   load = rback.l[i];

   store = nes_pal[load&0xff].y;
   store|= nes_pal[(load>>8)&0xff].y << 8;
   store|= nes_pal[(load>>16)&0xff].y << 16;
   store|= nes_pal[(load>>24)&0xff].y << 24;

   addr0.l[i] = store;
  } 

 } else {
  for(i=0;i<(256*240)/4;i++) {
   load = rback.l[i];

#define DO_RASTER \
   ghost+=luma; \
   ghost/=2; \
   luma += ghost + (5*(progression + (i/(256/4))&1)); 

#ifdef LSB_FIRST
   luma = nes_pal[load&0xff].y;
   DO_RASTER;
   store = luma/2;

   luma = nes_pal[(load>>8)&0xff].y;
   DO_RASTER;
   store |= (luma/2)<<8;

   luma = nes_pal[(load>>16)&0xff].y;
   DO_RASTER;
   store |= (luma/2)<<16;

   luma = nes_pal[(load>>24)&0xff].y;
   DO_RASTER;
   store |= (luma/2)<<24;
#else
   luma = nes_pal[(load>>24)&0xff].y;
   DO_RASTER;
   store = (luma/2)<<24;

   luma = nes_pal[(load>>16)&0xff].y;
   DO_RASTER;
   store |= (luma/2)<<16;

   luma = nes_pal[(load>>8)&0xff].y;
   DO_RASTER;
   store |= (luma/2)<<8;

   luma = nes_pal[load&0xff].y;
   DO_RASTER;
   store |= luma/2;
#endif


   addr0.l[i] = store + (random()&0x07070707);

#undef DO_RASTER

   addr0.l[i] = store;
  } 

 }

 progression^=1;

 SDL_UnlockYUVOverlay(d_yuv);
 
 SDL_DisplayYUVOverlay(d_yuv, &blit_rec);
}
