#include "M6502.h"
#include <stdio.h>

#include <SDL.h>

#include "main.h"
#include "mmap.h"
#include "io.h"

#include "ppu.h"

#define AVERAGE_DEPTH	1000

M6502 cpu;

SDL_Surface *d_screen;
SDL_Overlay *d_yuv;
SDL_Rect blit_rec;

int rate_control =0;
float nes_rate=0.0f, max_rate = 0.0f, min_rate = 100000.0f;
float anes_rate[AVERAGE_DEPTH] = {0.0f};
int drop_frames = 0;

unsigned char ram[0x800];
unsigned char rom0[0x4000];
unsigned char rom1[0x4000];

unsigned char joy1 = 0, joy1_shift;
unsigned char joy2 = 0, joy2_shift;

unsigned char joy_mask[8] = {
 CTRL_A, CTRL_B, CTRL_SELECT, CTRL_RETURN,
 CTRL_UP, CTRL_DOWN,CTRL_LEFT, CTRL_RIGHT
};

unsigned int joy1_keys[8] = {
 's','a',SDLK_TAB, SDLK_RETURN,
 SDLK_UP, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT
};

byte Rd6502(word Addr) {
 return mem_read[Addr/0x800](Addr);
}

void Wr6502(word Addr, byte Value) {
 mem_write[Addr/0x800](Addr, Value); 
}

byte rom0_read(word Addr) {
 return rom0[Addr%0x4000]; 
}

byte rom1_read(word Addr) {
 return rom1[Addr%0x4000]; 
}


byte ram_read(word Addr) {
 return ram[Addr%0x800];
}

void ram_write(word Addr, byte Value) {
 ram[Addr%0x800] = Value;
}

void bad_write(word Addr, byte Value) {
 printf("illegal write %04X:%02X\n", Addr, Value); 
}


byte null_read(word Addr) {

}

void null_write(word Addr, byte Value) {

}


byte Op6502(word Addr) {
 return Rd6502(Addr);
}

byte Patch6502(byte Op, M6502 *R) {
 printf("illegal opcode %02X at %04X\n", Op, R->PC.W);
}

byte Loop6502(M6502 *R) {
 return INT_NONE;
}

void q_input(void) {
 int i;
 SDL_Event event;
 while(SDL_PollEvent(&event)) {
  switch(event.type) {
   case SDL_VIDEORESIZE:
    SDL_SetVideoMode(event.resize.w, event.resize.h, 0, VFLAG);
    blit_rec.w = event.resize.w;
    blit_rec.h = event.resize.h;
    break;
   case SDL_KEYDOWN:
    switch(event.key.keysym.sym) {
     case 'q':
      raster_effects^=1;
      break;
     case 'w':
      rate_control^=1;
      if(rate_control == 0)
       drop_frames = 0;
      break;
     case SDLK_ESCAPE:
      SDL_Quit();
      exit(-1);
      break;
     default:
      for(i=0;i<8;i++)
       if(event.key.keysym.sym == joy1_keys[i]) {
        joy1 |= joy_mask[i];
	break;
       }	
      break;
    }
    break;
   case SDL_KEYUP:
    for(i=0;i<8;i++)
     if(event.key.keysym.sym == joy1_keys[i]) {
      joy1 &= ~joy_mask[i];
      break;
     }	
    break;
  }
 }
}


int main(void) {
 FILE *fp;
 int i;
 Uint32 j, time;

 Uint32 tiny_rate;
 Uint32 last_frame;

 SDL_Event event;
 SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER);

 if((d_screen = SDL_SetVideoMode(WIDTH,HEIGHT,0, VFLAG))<=0) {
  printf("can't get window %s\n", SDL_GetError());
  exit(-1);
 }

 if((d_yuv = SDL_CreateYUVOverlay(256,240,SDL_IYUV_OVERLAY,d_screen))<=0) {
  printf("can't get overlay %s\n", SDL_GetError());
  exit(-1);
 }

 if(d_yuv->planes != 3) {
  printf("uhh... dunno?! %d\n", d_yuv->planes);
  exit(-1);
 }
 blit_rec.x = blit_rec.y = 0;
 event.type = SDL_VIDEORESIZE;
 event.resize.w = d_screen->w;
 event.resize.h = d_screen->h;
 SDL_PushEvent(&event);

 if((fp = fopen("mario.nes", "rb"))<=0) {
  perror("mario.nes");
  exit(-1);
 }

 fseek(fp, 16, SEEK_SET);
 fread(rom1, 1, 0x4000, fp);
 fread(rom0, 1, 0x4000, fp);
 fread(pat, 1, 0x2000, fp);
 fclose(fp);

 Reset6502(&cpu);

 back.b = (unsigned char *)malloc(256*240);
 blank_back.b = blank_back_store;

 time = SDL_GetTicks();
 last_frame = time;

 for(i=0;;i++) {
  if((i%4)==0) q_input();
  ppu.vblank = 0;
  ppu.hit = 0;
  run_ntable = 0;
  for(scanline=0;scanline<262;scanline++) {
   Exec6502(&cpu, CYCLES_PER_HBLANK);
   if(scanline == (ppu.sram[0]+7))
    ppu.hit = 1;
 
   ppu.ntable[scanline] = run_ntable;
   ppu.scroll_x[scanline] = run_scroll_x;
   if(scanline == 239) {
    ppu.vblank = 1;
    if((ppu.ctrl_1>>7)==1) 
     Int6502(&cpu, INT_NMI); 
   }
  }
  if(drop_frames == 0) {
   if(rate_control == 0) {
    if((SDL_GetTicks() - last_frame) > 10) {
     frame();
     last_frame = SDL_GetTicks();
    }
   } else 
    frame();
  }

  if(rate_control == 1) {
   if(tiny_rate > TARGET_RATE)
    drop_frames++;
   if(tiny_rate < TARGET_RATE) {
    if(drop_frames == 0)
     SDL_Delay(TARGET_RATE - tiny_rate);
    drop_frames = 0;
   }
  }

  if((i%8)==0) {
   printf("\33[H\33[J"
          "%03d%% nes time\n", 
	  (int)( (TARGET_RATE/ nes_rate)*100));
   printf("rate control: %s\n", rate_control ==0 ? "OFF" : "ON");
   printf("raster effects: %s\n", raster_effects == 0? "OFF" : "ON");
  }

  j = SDL_GetTicks();
  anes_rate[i%AVERAGE_DEPTH] = j - time;
  tiny_rate = j - time;
  time = j;
  nes_rate = 0.0f;
  for(j=0;j<AVERAGE_DEPTH;j++)
   nes_rate+=anes_rate[j];
  nes_rate/=(float)AVERAGE_DEPTH;
 }
}
