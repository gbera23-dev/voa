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

parse_status try_parsing(client* clients, int fd) {
    dprintf("incoming buffer: %s\n", clients[fd].incoming);
    void* res = memmove(clients[fd].outgoing, clients[fd].incoming, clients[fd].incoming_len);
    assert(res); 
    clients[fd].outgoing_len += clients[fd].incoming_len; 
    clients[fd].incoming_offs += clients[fd].incoming_len;
    return SUCCESS; 
}
