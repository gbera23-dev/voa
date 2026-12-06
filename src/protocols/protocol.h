// GENERIC PROTOCOL INTERFACE

#ifndef __PROTOCOL__ 
#define __PROTOCOL__

#include <stdint.h>
#include <stdbool.h> 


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
  size_t incoming_len; 
  size_t incoming_offs; // Batch requests require this addition  
  uint8_t* outgoing; 
  size_t outgoing_len; 
  size_t outgoing_offs; 
} client; 

/*
Tries to parse the data already present inside incoming buffer into a message based on a protocol. 

If message was parsed successfully, returns SUCCESS

If message requires more data to be read, returns EXTEND 

If message is unparsable, returns FAIL 

Third and fourth parameter are optional parameters, if they are not null, 
parser writes appropriate data into them(message and message length) 
*/
parse_status try_parsing(client* clients, int fd, char* msg, size_t* msg_len);

/*
Used to wrap a message into what protocol expects and put it into outgoing buffer 
*/
void handle_response(client* clients, int fd, char* msg, size_t out_msg_len, size_t inc_msg_len); 

static inline void prepare_for_writing(client* clients, int fd) {
    clients[fd].want_read = 0; 
    clients[fd].want_write = 1;  
}

static inline void prepare_for_reading(client* clients, int fd) {
    clients[fd].want_read = 1; 
    clients[fd].want_write = 0; 
}

#endif 