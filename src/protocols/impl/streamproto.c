#include <stdio.h> 
#include <unistd.h>
#include <stdlib.h> 
#include <errno.h> 
#include "../../utils.h" 
#include <assert.h> 
#include <string.h> 
#include "../protocol.h"


/**
    :::: PROTOCOL ::::

    Simple echo with simple reads. 
    Whatever comes with a single successful read is written out to the client.
*/

parse_status try_parsing(client* clients, int fd, char* msg, size_t* len) {
    dprintf("incoming buffer: %s\n", clients[fd].incoming);
    if(msg) {
        memmove(msg, clients[fd].incoming, clients[fd].incoming_len);
    }

    if(len) {
        *len = clients[fd].incoming_len; 
    }
    return SUCCESS; 
}

void handle_response(client* clients, int fd, char* msg, size_t out_msg_len, size_t inc_msg_len) {
    
    void* res = memmove(clients[fd].outgoing, msg, out_msg_len);

    clients[fd].outgoing_len += out_msg_len; 
    clients[fd].incoming_offs += inc_msg_len;    
}
