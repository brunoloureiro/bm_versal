#pragma once

//#include "settings.hpp"

#include "common.hpp"

#ifdef USE_C_STRING
    #include "b_string.hpp"
#else
    #include <string>
#endif

#ifdef __cplusplus
extern "C" {
#endif

#include <sys/types.h> 
#include <sys/socket.h> 
#include <arpa/inet.h> 
#include <netinet/in.h> 

#ifdef __cplusplus
}
#endif

class EthernetChannel{
public:
    #ifdef USE_C_STRING
        void send(const char* msg);
        void send(const SString &msg);
    #else
        void send(const std::string &msg);
    #endif
    EthernetChannel(in_addr_t server_ip, in_port_t server_port);
    ~EthernetChannel();

private:
    struct sockaddr_in *server_sock_addr;

    int sockfd;
    int buffer_size = 1024;

    //in_addr_t server_ip;// = settings::server_address;
    //in_port_t server_port;// = settings::server_port;
};
