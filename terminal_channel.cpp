#include "terminal_channel.hpp"

#ifdef USE_C_STRING
    #include "b_string.hpp"
#else
    #include <iostream>
    #include <string>
    #include <sstream>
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
    ){
        std::ostringstream msg_stream;

        msg_stream << msg;
        if (newline){
            msg_stream << std::endl;
        }

        // this is not a true lock
        // but it works in our setting (single-core + interruptions)
        // "lock" is free
        if (!printing){
            printing = true;
            // empty queue first
            while(!message_queue.empty()){
                send_message(message_queue.front());
                message_queue.pop();
            }
            send_message(msg_stream.str());
            printing = false;
        }else{
            message_queue.push(msg_stream.str());
        }
    }

    void TerminalChannel::send_message(const std::string &msg){
        std::cout << msg;
    }

#endif