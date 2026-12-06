#include <stdio.h> 
#include <sys/socket.h>
#include <netinet/in.h> 
#include <stdlib.h>
#include <string.h>  
#include <unistd.h> 
#include "../src/utils.h"
#include <pthread.h> 
#include <assert.h> 
#include <errno.h>

#define BUFF_LEN 2048
#define NUM_MSG_IN_BATCH 1

int32_t send_req(int sock_fd, char* req, size_t len) {
    char msg[BUFF_LEN]; 
    
    memmove(msg, &len, sizeof(int)); 
    memmove(msg + sizeof(int), req, len);
        
    assert(full_write(sock_fd, msg, len + sizeof(int)) == 0);
    printf("socket fd: %d. written: %s. size %ld\n", sock_fd, msg, len + sizeof(int));
    return len + sizeof(int); 
}


void* bytestream_run() {
   int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
        struct sockaddr_in addr = {};
    addr.sin_family = AF_INET; 
    addr.sin_port = htons(1234); 
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    // connect socket to address localhost:1234
    int rv = connect(sock_fd, (const struct sockaddr*)&addr, sizeof(addr));

    if(rv < 0) {
        printf("client: connection refused. errno %d\n", errno); 
        exit(-1); 
    }

    char buffer[BUFF_LEN]; 
    char buffer1[BUFF_LEN]; 

    snprintf(buffer, BUFF_LEN, "hello from socket with fd %d", sock_fd);  

    int num_written = write(sock_fd, buffer, strlen(buffer) + 1);

    printf("socket fd: %d. written: %s. size %d\n", sock_fd, buffer, num_written);
    assert(full_read(sock_fd, buffer1, strlen(buffer) + 1) == 0);  
    printf("socket fd: %d. read: %s\n", sock_fd, buffer1); 
    return NULL;      
}


int send_kv_req(int sock_fd, char* buffer, char** cmds, int cmds_len, int delayed, int timeout) {

    int curr_offs = 0;
    
    int len = 0; 

    memmove(buffer + curr_offs, &cmds_len, sizeof(int)); 
    curr_offs += sizeof(int); 
    len += sizeof(int); 

    int l = 0; 

    for(int i = 0; i < cmds_len; i++) {
        char* cmd = cmds[i];
        l = (strlen(cmd));
        memmove(buffer + curr_offs, &l, sizeof(int)); 
        curr_offs += sizeof(int); 
        memmove(buffer + curr_offs, cmd, l);
        curr_offs += l; 
        len += l + sizeof(int);
    }
    
    if(delayed) {
        char msg[BUFF_LEN]; 
    
        memmove(msg, &len, sizeof(int)); 
        memmove(msg + sizeof(int), buffer, len);
        int to_send = len + sizeof(int), already_sent = 0;

        while(already_sent < to_send) {
            assert(full_write(sock_fd, msg + already_sent, 2) == 0);        
            already_sent += 2; 
            sleep(timeout); 
        }
    } else {
        assert(send_req(sock_fd, buffer, len) > 0);
    }
    return len;       
}

void test_once(int sock_fd) {
    char buffer[BUFF_LEN]; 
    char buffer1[BUFF_LEN]; 

    char* cmds[] = {"print", "I", "love", "chess"};

    int len = send_kv_req(sock_fd, buffer, cmds, 4, 0, 0);

    assert(full_read(sock_fd, (char*)&len, sizeof(int)) == 0);  

    assert(full_read(sock_fd, buffer1, len) == 0);  

    int status = 0; 
    memmove(&status, buffer1, sizeof(int)); 
    char msg[1000]; 
    memmove(msg, buffer1 + sizeof(int), len - sizeof(int));
    msg[len - sizeof(int)] = 0; 
    printf("socket fd: %d. read msg %s. len %d. status %d\n", sock_fd, msg, len, status); 
}


void* lenmsg_run() {
    int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
        struct sockaddr_in addr = {};
    addr.sin_family = AF_INET; 
    addr.sin_port = htons(1234); 
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    int rv = connect(sock_fd, (const struct sockaddr*)&addr, sizeof(addr));

    if(rv < 0) {
        printf("client: connection refused. errno %d\n", errno); 
        exit(-1); 
    }
    test_once(sock_fd);
    return NULL;        
}

void* batch_lenmsg_run() {
    int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
        struct sockaddr_in addr = {};
    addr.sin_family = AF_INET; 
    addr.sin_port = htons(1234); 
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    int rv = connect(sock_fd, (const struct sockaddr*)&addr, sizeof(addr));

    if(rv < 0) {
        printf("client: connection refused. errno %d\n", errno); 
        exit(-1); 
    }        
    

    char buffer[BUFF_LEN];
    char buffer1[BUFF_LEN]; 
    char* cmds[] = {"Hello", "World"}; 
    int cmds_len = 2; 

    for(int i = 0; i < NUM_MSG_IN_BATCH; i++) {
        int delayed = 1, timeout = 0; 
        assert(send_kv_req(sock_fd, buffer, cmds, cmds_len, delayed, timeout)); 
    }

    for(int i = 0; i < NUM_MSG_IN_BATCH; i++) {
        int len = 0; 
        assert(full_read(sock_fd, (char*)&len, sizeof(int)) == 0);  
        assert(full_read(sock_fd, buffer1, len) == 0);  
        int status = 0; 
        memmove(&status, buffer1, sizeof(int)); 
        char msg[1000]; 
        memmove(msg, buffer1 + sizeof(int), len - sizeof(int));
        msg[len - sizeof(int)] = 0; 
        printf("socket fd: %d. read msg %s. len %d. status %d\n", sock_fd, msg, len, status);     
    } 
    return NULL;            
}



void test_bytestream(int load) {
    pthread_t threads[load]; 
    for(int i = 0; i < load; i++) {
        pthread_create(&threads[i], NULL, bytestream_run, NULL);
    }
    for(int i = 0; i < load; i++) {
        pthread_join(threads[i], NULL); 
    }    
}


void test_lenmsg(int load) {
    pthread_t threads[load]; 
    for(int i = 0; i < load; i++) {
        pthread_create(&threads[i], NULL, lenmsg_run, NULL);
    }
    for(int i = 0; i < load; i++) {
        pthread_join(threads[i], NULL); 
    }    
}


void test_batch_req_lenmsg(int load) {
    pthread_t threads[load]; 
    for(int i = 0; i < load; i++) {
        pthread_create(&threads[i], NULL, batch_lenmsg_run, NULL);
    }
    for(int i = 0; i < load; i++) {
        pthread_join(threads[i], NULL); 
    }    
}


int main() { 
    test_batch_req_lenmsg(1); 
    return 0; 
}

