#include "../serializer.h"
#include <stddef.h> 
#include "kvserializer_defs.h"
#include <stdlib.h> 
#include <string.h> 



int32_t read_cmd(KVrequest* req, char* msg, int* offset, int* idx) {
    //read len 
    int len = 0;
    if(memmove(&len, msg + (*offset), sizeof(int)) == 0)return -1; 
    (*offset) += sizeof(int);
    //read cmd 
    char cmd[len + 1]; 
    if(memmove(cmd, msg + (*offset), len) == 0)return -1; 
    (*offset) += len;
    cmd[len] = 0; 
    req->commands[*idx] = malloc(len + 1); 
    if(memmove(req->commands[*idx], cmd, len + 1) == 0)return -1;
    (*idx)++; 
    return 0; 
}

int32_t serialize(void* obj, char* msg, size_t* num_msg) {
    KVresponse* resp = (KVresponse*)obj; 
    if(memmove(msg, &resp->status, sizeof(int)) == 0)return -1; 
    if(memmove(msg + sizeof(int), resp->data, resp->data_len) == 0)return -1; 
    (*num_msg) = resp->data_len + sizeof(int); 
    return 0; 
}

int32_t deserialize(char* msg, void* obj) {
    KVrequest* new_req = (KVrequest*)obj; 
    uint32_t len = 0;

    if(memmove(&len, msg, sizeof(uint32_t)) == 0)return -1; 
    
    new_req->num_elems = len; 
    
    new_req->commands = malloc(len*sizeof(char*)); 
    
    int offset = 4, idx = 0; 
    
    while(len--) {
        if(read_cmd(new_req, msg, &offset, &idx) < 0)return -1; 
    }
    return 0; 
} 