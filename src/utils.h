
#ifndef __UTILS__ 
#define __UTILS__

#include <stdint.h> 


extern int debug_on;

void die(char* str);
int32_t full_read(int fd, char* buffer, size_t n);
int32_t full_write(int fd, char* buffer, size_t n);
void dprintf(const char* format, ...);

#endif 