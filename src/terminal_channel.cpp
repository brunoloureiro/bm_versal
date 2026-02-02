#include "terminal_channel.hpp"

#ifdef USE_C_STRING
    #include "b_string.hpp"
#else
    #include <iostream>
    #include <string>
#endif


#ifdef USE_C_STRING
    void TerminalChannel::send(
        const SString &msg,
        bool newline
    ){
        if (newline){
            printf("%s\n", msg.string);
        }else{
            printf("%s", msg.string);
        }
    }

    void TerminalChannel::send(
        const char* msg,
        bool newline
    ){
        if (newline){
            printf("%s\n", msg);
        }else{
            printf("%s", msg);
        }
    }
#else
    void TerminalChannel::send(
        const std::string &msg,
        bool newline
    ) {
        if (newline){
            std::cout << msg << std::endl;
        }else{
            std::cout << msg;
        }
    }

#endif