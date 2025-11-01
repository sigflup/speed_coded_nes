#include "M6502.h"
#include <stdio.h>

#include <SDL.h>

#include "main.h"
#include "mmap.h"
#include "io.h"

#include "ppu.h"

unsigned char ljoy1=0, ljoy2=0;

byte io_read(word Addr) {
 unsigned short store;
 byte ret;
 switch(Addr) {
  case 0x2000: // PPU ctrl 1
   ret = ppu.ctrl_1;
  
   break;
  case 0x2001: // PPU ctrl 2
   ret =  ppu.ctrl_2;
   break;
  case 0x2002: // PPU_status
   ret = (ppu.vblank == 1 ? (1<<7) : 0) |
         (ppu.hit == 1    ? (1<<6) : 0);
   ppu.vblank = 0;
   ppu.flipflop0 = ppu.flipflop1 = 0;
   break;
  case 0x2003: // Sprite latch
   break;
  case 0x2004: // sprite data
   break;
  case 0x2005: // VRAM latch_lo
   break;
  case 0x2006: // VRAM latch_hi
   break;
  case 0x2007: // VRAM data
   store = ppu.latch_lo | (ppu.latch_hi<<8);
   ret = RdPPU(store);
   store += ((((ppu.ctrl_1>>2)&1)==1) ? 32 : 1);
   ppu.latch_lo = store & 0xff;
   ppu.latch_hi = (store>>8) &0xff;
   break;
  case 0x4014: // Sprite DMA
   break;
  case 0x4016: // controller 1
   ret = (joy1>>(joy1_shift&7))&1;
   joy1_shift++;
   break;
  case 0x4017: // controller 2
   ret = (joy2>>(joy2_shift&7))&1;
   joy2_shift++;
   break;
 }
 return ret;
}

void io_write(word Addr, byte Value) {
 unsigned short store;
 switch(Addr) {
  case 0x2000: // PPU ctrl 1
   ppu.ctrl_1 = Value;
   run_ntable = Value&1;
   break;
  case 0x2001: // PPU ctrl 2
   ppu.ctrl_2 = Value;
   break;
  case 0x2002: // PPU_status
   break;
  case 0x2003: // Sprite latch
   ppu.latch_lo = Value;
   ppu.flipflop1 = 0;
   break;
  case 0x2004: // sprite data
   ppu.sram[ppu.latch_lo++] = Value; 
   break;
  case 0x2005: // VRAM scroll yx 
   if(ppu.flipflop0 == 0) {
//    if(Value<=239)
     run_scroll_x = Value;
   } else 
    ppu.scroll_y = Value;
   ppu.flipflop0 ^=1;
   break;
  case 0x2006: // VRAM latch lo hi
   if(ppu.flipflop1 == 1)
    ppu.latch_lo = Value;
   else
    ppu.latch_hi = Value;
   ppu.flipflop1 ^= 1;
   break;
  case 0x2007: // VRAM dat
   store = ppu.latch_lo | (ppu.latch_hi<<8);
   WrPPU(store, Value);
   store += ((((ppu.ctrl_1>>2)&1)==1) ? 32 : 1);
   ppu.latch_lo = store & 0xff;
   ppu.latch_hi = (store>>8) &0xff;
   break;
  case 0x4014: // Sprite DMA
   for(store=0;store<0x100;store++) 
    ppu.sram[store] = Rd6502((Value*0x100)+store);
   break;
  case 0x4016: // controller 1
   if((ljoy1 == 1) &&((Value&1)==0))
    joy1_shift = 0;
   ljoy1 = Value&1;
   break;
  case 0x4017: // controller 2
   if((ljoy2 == 1) &&((Value&1)==0))
    joy2_shift = 0;
   ljoy2 = Value&1;
   break;
 }
}

