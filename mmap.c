#include "M6502.h"
#include <stdio.h>

#include <SDL.h>

#include "main.h"
#include "mmap.h"
#include "io.h"

byte (*mem_read[0x20])(word Addr) = {
 ram_read, 
 ram_read,
 ram_read,
 ram_read,

 io_read,
 io_read,
 io_read, 
 io_read,

 io_read,
 null_read,
 null_read, 
 null_read,
 null_read,
 null_read,
 null_read, 
 null_read,

 rom1_read, 
 rom1_read,
 rom1_read,
 rom1_read,
 rom1_read, 
 rom1_read,
 rom1_read,
 rom1_read,

 rom0_read, 
 rom0_read,
 rom0_read,
 rom0_read,
 rom0_read, 
 rom0_read,
 rom0_read,
 rom0_read,

};


void (*mem_write[0x20])(word Addr, byte Value) = {
 ram_write, 
 ram_write,
 ram_write,
 ram_write,

 io_write,
 io_write,
 io_write, 
 io_write,

 io_write,
 null_write,
 null_write, 
 null_write,

 null_write,
 null_write,
 null_write, 
 null_write,

 bad_write, 
 bad_write,
 bad_write,
 bad_write,
 bad_write, 
 bad_write,
 bad_write,
 bad_write,

 bad_write, 
 bad_write,
 bad_write,
 bad_write,
 bad_write, 
 bad_write,
 bad_write,
 bad_write,


};
