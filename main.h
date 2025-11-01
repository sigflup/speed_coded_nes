#define WIDTH  	256	
#define HEIGHT	240

#define VFLAG (SDL_RESIZABLE )

#define TARGET_RATE	(1000.0f/ 60.0f)

enum {
 CTRL_A = 1,
 CTRL_B = 1<<1,
 CTRL_SELECT = 1<<2,
 CTRL_RETURN = 1<<3,
 CTRL_UP = 1<<4,
 CTRL_DOWN = 1<<5,
 CTRL_LEFT = 1<<6,
 CTRL_RIGHT = 1<<7
};

extern unsigned char joy1, joy1_shift;
extern unsigned char joy2, joy2_shift;

extern SDL_Surface *d_screen;
extern SDL_Overlay *d_yuv;
extern SDL_Rect blit_rec;

extern M6502 cpu;
extern unsigned char ram[0x800];
extern unsigned char rom0[0x4000];
extern unsigned char rom1[0x4000];

byte null_read(word Addr);
void null_write(word Addr, byte Value);

byte rom0_read(word Addr);
byte rom1_read(word Addr);

void bad_write(word Addr, byte Value);

byte ram_read(word Addr);
void ram_write(word Addr, byte Value);

