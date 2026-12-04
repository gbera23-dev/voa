#include <stdio.h> 
#include <sys/socket.h>
#include <netinet/in.h> 
#include <unistd.h>
#include <stdlib.h> 
#include <string.h>
#include "utils.h" 
#include <errno.h> 
#include <stdarg.h>

// for debugging purposes 
int debug_on = 0; 

void dprintf(const char* format, ...) {
    va_list args; 
    if (debug_on) {
        printf("voa[DEBUG] ");

        va_start(args, format); 
        vprintf(format, args);
        va_end(args); 
    }
}

void die(char* str) {
    dprintf("error %s\n", str); 
    exit(-1); 
}

int32_t full_read(int fd, char* buffer, size_t n) {
    while(n > 0) {
        int64_t num_read = read(fd, buffer, n);
        if(num_read <= 0) {
            if(errno == EINTR) {
                continue; 
            }
            return -1; 
        }
        n -= num_read; 
        buffer += num_read; 
    }
    return 0;
} 

int32_t full_write(int fd, char* buffer, size_t n) {
    while(n > 0) {
        int64_t num_written = write(fd, buffer, n); 
        if(num_written <= 0) {
            if(errno == EINTR) {
                continue; 
            }
            return -1; 
        } 
        n -= num_written; 
        buffer += num_written; 
    }
    return 0; 
}