#pragma once

#include "common.hpp"

#include <cstring>

#ifdef __cplusplus
extern "C" {
#endif
#include <stdio.h>
#ifdef __cplusplus
}
#endif

// I am not sure if this is needed
// I know, in C, if I declare char string[n] in a function, I cannot return *string
// but, in C++, doing that with a structure/class *should* work
struct SString{
    char string[BUFFER_SIZE];
};