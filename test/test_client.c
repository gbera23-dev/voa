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
#define NUM_MSG_IN_BATCH 5

int32_t send_req(int sock_fd, char* req) {
    char msg[BUFF_LEN]; 
    size_t len = strlen(req) + 1; 
    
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

    char buffer[BUFF_LEN]; 
    char buffer1[BUFF_LEN]; 

    snprintf(buffer, BUFF_LEN, "hello from socket %d", sock_fd);  

    int len = strlen(buffer) + 1; 

    assert(send_req(sock_fd, buffer) > 0);  

    assert(full_read(sock_fd, (char*)&len, sizeof(int)) == 0);  

    assert(full_read(sock_fd, buffer1, len) == 0);  
    printf("socket fd: %d. read: %s\n", sock_fd, buffer1); 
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
    size_t req_lens[NUM_MSG_IN_BATCH];

    for(int i = 0; i < NUM_MSG_IN_BATCH; i++) {

        snprintf(buffer, BUFF_LEN, "socket %d, req num %d\n", sock_fd, i);
        req_lens[i] = strlen(buffer) + 1;
        
        //do a partial writes 
        if(i % 2 == 0) {
            //let's write 2 bytes, then 2 bytes again, then some of the len bytes, then full 
            assert(full_write(sock_fd, (char*)&req_lens, 2) == 0); 
            sleep(2);
            assert(full_write(sock_fd, ((char*)&req_lens) + 2, 2) == 0); 
            sleep(2);
            assert(full_write(sock_fd, buffer, req_lens[i] - 3) == 0); 
            sleep(2);
            assert(full_write(sock_fd, buffer + req_lens[i] - 3, 3) == 0);
        } else {  
            assert(send_req(sock_fd, buffer) > 0); 
        }
    }

    for(int i = 0; i < NUM_MSG_IN_BATCH; i++) {
        int len = req_lens[i]; 
        assert(full_read(sock_fd, (char*)&len, sizeof(int)) == 0);  
        assert(full_read(sock_fd, buffer1, len) == 0);  
        printf("socket fd: %d. read: %s, req num %d\n", sock_fd, buffer1, i);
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
    test_lenmsg(1000);
    // test_batch_req_lenmsg(1); 
    return 0; 
}

