#include <stdio.h> 
#include <unistd.h>
#include <stdlib.h> 
#include <errno.h> 
#include "../../utils.h" 
#include <assert.h> 
#include <string.h> 
#include "../protocol.h"
#define MSG_LEN 6 
#define BUFF_LEN 1024
/**
    :::: PROTOCOL ::::

    Single message is defined as [len -> 4 bytes][len bytes]. 
*/

parse_status try_parsing(client* clients, int fd) {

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

    // message is as expected, for now, answer with hardcoded string 
    char msg[BUFF_LEN]; 

    memmove(msg, clients[fd].incoming + clients[fd].incoming_offs + sizeof(int), msg_len); 
    
    char ans[sizeof(int) + MSG_LEN];
    int len = MSG_LEN; 
    memmove(ans, &len, sizeof(int)); 

    memcpy(ans + sizeof(int), "hello", len);  

    void* res = memmove(clients[fd].outgoing + clients[fd].outgoing_len, ans, len + sizeof(int));
    
    assert(res); 
    
    clients[fd].outgoing_len += len + sizeof(int); 

    clients[fd].incoming_offs += msg_len + sizeof(int); 

    dprintf("Results are len %d and message \"%s\"\n", msg_len, msg);
    return SUCCESS;     
}
