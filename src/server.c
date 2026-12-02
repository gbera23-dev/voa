#include <stdio.h> 
#include <sys/socket.h>
#include <netinet/in.h> 
#include <unistd.h>
#include <stdlib.h> 
#include "utils.h"
#include <fcntl.h> 
#include <errno.h> 
#include <stdbool.h>
#include <poll.h> 
#include "utils.h" 
#include <assert.h> 
#include <string.h> 
//for now, it is limited 
#define MAX_CLIENTS 2048
#define MAX_MESSAGE_SIZE 100000
#define SERVER_TIMEOUT 45000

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


void fd_set_nonblock(int fd) {
    int flags = fcntl(fd, F_GETFL, 0); 
    flags |= O_NONBLOCK;
    fcntl(fd, F_SETFL, flags); 
}

void init_client_data(client* c) {
    c->incoming = malloc(MAX_MESSAGE_SIZE); 
    c->incoming_len = 0;
    c->outgoing = malloc(MAX_MESSAGE_SIZE);
    c->outgoing_len = 0; 
    c->outgoing_offs = 0; 
    c->want_close = false; 
    c->want_read = true; 
    c->want_write = false;  
}

void init_pollfd_data(struct pollfd* pfd, int client_sock_fd) {
    pfd->fd = client_sock_fd; 
    pfd->events = POLLIN; 
    pfd->revents = 0; 
}

size_t accumulate_clients(int listening_sock_fd, 
    client* clients, struct pollfd* pollfds, int* offset) {
    int num_clients = 0; 
    while(true) {
        struct sockaddr_in sockaddr = {}; 
        socklen_t len = sizeof(sockaddr); 

        int client_fd = accept(listening_sock_fd, 
            (struct sockaddr*)&sockaddr, &len);

        if(client_fd == -1) {
            break; 
        }

        fd_set_nonblock(client_fd); 
        init_client_data(&clients[client_fd]);
        init_pollfd_data(pollfds+(*offset), client_fd);
        num_clients++; 
        (*offset)++; 
    }
    return num_clients; 
}

int wait_for_clients(struct pollfd* pollfds, int* offset) {
    int num_ready = -1; 
    while(true) {
        num_ready = poll(pollfds, (nfds_t)(*offset), -1);

        if(num_ready < 0) {
            if(errno == EINTR) continue; 
            return -1; 
        } 
        return num_ready;
    }  
}

void prepare_for_writing(client* clients, int fd) {
    clients[fd].want_read = 0; 
    clients[fd].want_write = 1;  
}

void prepare_for_reading(client* clients, int fd) {
    clients[fd].want_read = 1; 
    clients[fd].want_write = 0; 
}

int32_t read_data(client* clients, int fd) {
    int bytes_read = read(fd, clients[fd].incoming + clients[fd].incoming_len, MAX_MESSAGE_SIZE); 
    if(bytes_read == 0) {
        clients[fd].want_close = true; 
        return -1; 
    }

    if(bytes_read < 0) {
        if(errno != EINTR && errno != EAGAIN) {
            clients[fd].want_close = true; 
        }
        return -1; 
    } 

    clients[fd].incoming_len += bytes_read; 
    //Assume single read was enough for now 
    prepare_for_writing(clients, fd);   
    return 0; 
}

int32_t write_data(client* clients, int fd) {
    //this looks redundant, but when we add protocol, we will 
    //see the reason 
    if(clients[fd].incoming_len > 0) {
        dprintf("incoming buffer: %s\n", clients[fd].incoming);
        void* res = memmove(clients[fd].outgoing, clients[fd].incoming, clients[fd].incoming_len);
        assert(res); 
        clients[fd].outgoing_len += clients[fd].incoming_len; 
        clients[fd].incoming_len = 0; 
    }

    //write it directly for now
    int bytes_written = write(fd, clients[fd].outgoing + clients[fd].outgoing_offs, clients[fd].outgoing_len - clients[fd].outgoing_offs);
   
    if (bytes_written < 0) {
        if (errno != EINTR && errno != EAGAIN) {
            clients[fd].want_close = true; 
        }
        return -1; 
    }

    clients[fd].outgoing_offs += bytes_written; 

    //if partial write, wait for POLLOUT event and continue writing 
    if(clients[fd].outgoing_offs < clients[fd].outgoing_len) {
        prepare_for_writing(clients, fd); 
        return 0; 
    }

    if(clients[fd].outgoing_offs == clients[fd].outgoing_len) {
        clients[fd].outgoing_offs = 0; 
        clients[fd].outgoing_len = 0;  
    } 

    prepare_for_reading(clients, fd); 
    return 0; 
}


int32_t work_on_requests(struct pollfd* pollfds, int* offset, client* clients) {
    for(int i = 1; i < (*offset); i++) {
        int fd = pollfds[i].fd; 
        short ready  = pollfds[i].revents;

        //make socket close eligible if POLLERR pops up  
        if((ready & (POLLERR)) != 0) {
            clients[fd].want_close = true; 
            continue; 
        }
        
        if((ready & (POLLIN)) != 0) {
            int32_t err = read_data(clients, fd); 
            if(err < 0) continue; 
        }
        
        if((ready & (POLLOUT)) != 0) {
            int32_t err = write_data(clients, fd); 
            if(err < 0) continue; 
        }
    }
    return 0; 
}

int32_t satisfy_client_needs(struct pollfd* pollfds, int* offset, client* clients) {
    for(int i = 1; i < (*offset); i++) {
        int fd = pollfds[i].fd; 
        client cl = clients[fd];  

        if(cl.want_close) {
            dprintf("clean up of socket fd %d initiated\n", fd);        
            close(fd); 
            free(clients[fd].incoming); 
            free(clients[fd].outgoing); 
            clients[fd].incoming = 0; 
            clients[fd].outgoing = 0; 
            clients[fd].outgoing_len = 0; 
            clients[fd].incoming_len = 0; 
            clients[fd].outgoing_offs = 0; 
            clients[fd].want_close = clients[fd].want_read = clients[fd].want_write = 0;
            pollfds[i] = pollfds[(*offset) - 1];
            (*offset)--; i--; 
        } 
        else if(cl.want_read) {
            dprintf("setting up events for reading. socket fd %d\n", fd);
            pollfds[i].revents = 0; 
            pollfds[i].events = POLLIN; 
        }
        else {
            dprintf("setting up events for writing. socket fd %d\n", fd); 
            pollfds[i].revents = 0; 
            pollfds[i].events = POLLOUT; 
        }
    }
    return 0; 
}

void accept_requests(int listening_sock_fd) {
    //client map, fd -> client struct 
    client clients[MAX_CLIENTS];
    struct pollfd pollfds[MAX_CLIENTS]; 
    int offset = 1; 
    //pollfds[0] is our listening socket 
    pollfds[0].fd = listening_sock_fd; 
    pollfds[0].events = POLLIN; 
    pollfds[0].revents = 0; 

    while(true) {
        dprintf("waiting for clients...\n"); 

        int num_ready = wait_for_clients(pollfds, &offset);
        
        // for now, this is enough 
        assert(num_ready >= 0);

        accumulate_clients(listening_sock_fd,
            clients, pollfds, &offset); 

        //read data from ready sockets 
        work_on_requests(pollfds, &offset, clients);

        satisfy_client_needs(pollfds, &offset, clients); 
    }
}


void display_logo() {
    printf("         /////////////////////////////////////////////////////\n");
    printf("        // //////////// ////////       ///////////// ////////\n");
    printf("       /// ////////// /////// ///////// //////////   ///////\n");
    printf("      //// //////// ///////  /////////  ////////     //////\n");  
    printf("     ///// ////// ////////  /////////  ///////////////////\n");
    printf("    ////// //// /////////  /////////  //////         ////\n");  	
    printf("   /////// / //////////// ///////// //////           ///\n");      
    printf("  //////// ///////////////       ///////             //\n");
    printf(" /////////////////////////////////////////////////////\n");
    printf("-----------------------------------------------------\n");
}

int main() {
    display_logo();
    // create raw socket  
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    fd_set_nonblock(fd); // make listening socket non - blocking
    int val = 1; 
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &val, sizeof(val));
    struct sockaddr_in addr = {};
    addr.sin_family = AF_INET; 
    addr.sin_port = htons(1234); 
    addr.sin_addr.s_addr = htonl(0);
    // bind socket to address 0.0.0.0/1234
    int rv = bind(fd, 
        (const struct sockaddr*)&addr, sizeof(addr)); 
    if (rv) {
        die("bind()"); 
    } 

    // socket is now listening for packets on port 1234 
    rv = listen(fd, SOMAXCONN); 
    
    if (rv) {
        die("listen()");
    }
    dprintf("starting listening for requests\n");
    accept_requests(fd); 
    printf("goodbye!\n");
    return 0; 
}