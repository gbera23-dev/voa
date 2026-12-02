// GENERIC PROTOCOL INTERFACE

#ifndef __PROTOCOL__ 
#define __PROTOCOL__

#include <stdint.h>
#include <stdbool.h> 
//for now, it is limited 
#define MAX_CLIENTS 2048
#define MAX_MESSAGE_SIZE 100000
#define SERVER_TIMEOUT 45000


typedef enum { 
  SUCCESS, 
  FAIL, 
  EXTEND
} parse_status;


typedef struct {
  bool want_read; 
  bool want_write; 
  bool want_close; 

  uint8_t* incoming; 
  int incoming_len; 
  uint8_t* outgoing; 
  int outgoing_len; 
  int outgoing_offs; 
} client; 

/*
Tries to parse the data already present inside incoming buffer into a message based on a protocol. 

If message was parsed successfully, returns SUCCESS

If message requires more data to be read, returns EXTEND 

If message is unparsable, returns FAIL 
*/
parse_status try_parsing(client* clients, int fd);

static inline void prepare_for_writing(client* clients, int fd) {
    clients[fd].want_read = 0; 
    clients[fd].want_write = 1;  
}

static inline void prepare_for_reading(client* clients, int fd) {
    clients[fd].want_read = 1; 
    clients[fd].want_write = 0; 
}

#endif 