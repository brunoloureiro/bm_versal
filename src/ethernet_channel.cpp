#include "ethernet_channel.hpp"

#ifdef __cplusplus
extern "C" {
#endif
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#ifdef __cplusplus
}
#endif


#define DEBUG

#ifdef DEBUG
    #ifdef USE_C_STRING
        #include "b_string.hpp"
    #else
        #include <iostream>
        #include <string>
    #endif
#endif

#ifdef USE_C_STRING
    void EthernetChannel::send(const char* msg){
        #ifdef DEBUG
            printf("[DEBUG] sending via socket: '%s'\n", msg);
        #endif 
        size_t len = strlen(msg);
        sendto(sockfd, msg, len,
            MSG_CONFIRM, (const struct sockaddr *) server_sock_addr,
                sizeof(*server_sock_addr));
    
    }

    void EthernetChannel::send(const SString &msg){
        send(msg.string);
    }

#else        
    void EthernetChannel::send(const std::string &msg){
        socklen_t len = msg.length();

        #ifdef DEBUG
            std::cout << "[DEBUG] sending via socket: '" << msg << "'" << std::endl;
        #endif 
        
        sendto(sockfd, &msg, len,
            MSG_CONFIRM, (const struct sockaddr *) server_sock_addr,
                sizeof(*server_sock_addr));
    }
#endif

EthernetChannel::EthernetChannel(in_addr_t server_ip, in_port_t server_port){
      
    // Creating socket file descriptor 
    if ( (sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0 ) { 
        perror("socket creation failed"); 
        exit(EXIT_FAILURE); 
    } 
  
      
    server_sock_addr = new sockaddr_in();
    // Filling server information 
    server_sock_addr->sin_family = AF_INET; 
    server_sock_addr->sin_port = htons(server_port); 
    server_sock_addr->sin_addr.s_addr = server_ip;
}


EthernetChannel::~EthernetChannel(){
    close(sockfd);
    delete server_sock_addr;
}