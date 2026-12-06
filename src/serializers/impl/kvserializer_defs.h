// File defines structs used by key-val serializer and server  

#ifndef  __KVSERIALIZERDEFS__
#define __KVSERIALIZERDEFS__

#include <stdint.h> 
#include <stddef.h> 

typedef struct {
    size_t num_elems; 
    char** commands; 
} KVrequest; 


typedef struct {
    uint32_t status; 
    size_t data_len; 
    char* data; 
} KVresponse; 



#endif 