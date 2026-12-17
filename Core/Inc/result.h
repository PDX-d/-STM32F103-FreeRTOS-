#ifndef RESULT_H
#define RESULT_H

#include <stdint.h>
#include <stddef.h>

typedef enum
{
    RESULT_OK,
    RESULT_NULL,
    RESULT_RANGE,
    RESULT_STATE,
    RESULT_BUSY,
    RESULT_NO_DATA,
    RESULT_NO_MEMORY,
    RESULT_IO
} ResultT;

#endif
