#include <stdio.h> 
#include <unistd.h>
#include <stdlib.h> 
#include <errno.h> 
#include "../../utils.h" 
#include <assert.h> 
#include <string.h> 
#include "../protocol.h"
#define BUFF_LEN 1024
/**
    :::: PROTOCOL ::::

    Single message is defined as [len -> 4 bytes][len bytes]. 
*/

parse_status try_parsing(client* clients, int fd, char* msg, size_t* len) {

    uint32_t leftover_len = clients[fd].incoming_len - clients[fd].incoming_offs;
    if (leftover_len < sizeof(int)) {
        return EXTEND; 
    }

    uint32_t msg_len; 

    if(memcpy(&msg_len, clients[fd].incoming + clients[fd].incoming_offs, sizeof(int)) == 0) {
        return FAIL; 
    } 

    if(msg_len == 0) {
        return FAIL; 
    }

    if((leftover_len-sizeof(int)) < msg_len) {
        return EXTEND; 
    } 

    if(msg) {
        memmove(msg, clients[fd].incoming + clients[fd].incoming_offs + sizeof(int), msg_len); 
    }

    if(len) {
        *len = msg_len; 
    }
    
    return SUCCESS;     
}


void handle_response(client* clients, int fd, char* msg, size_t out_msg_len, size_t inc_msg_len) {
    
    char ans[sizeof(int) + out_msg_len];

    memmove(ans, &out_msg_len, sizeof(int)); 

    memmove(ans + sizeof(int), msg, out_msg_len);  

    void* res = memmove(clients[fd].outgoing + clients[fd].outgoing_len, ans, out_msg_len + sizeof(int));
    
    assert(res); 
    
    clients[fd].outgoing_len += out_msg_len + sizeof(int); 

    clients[fd].incoming_offs += inc_msg_len + sizeof(int); 

    dprintf("Results are len %d and message \"%s\"\n", out_msg_len, msg);
}

