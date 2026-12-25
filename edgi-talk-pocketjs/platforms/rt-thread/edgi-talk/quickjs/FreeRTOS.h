#ifndef POCKET_QJS_FREERTOS_COMPAT_H
#define POCKET_QJS_FREERTOS_COMPAT_H

#include <stdint.h>

typedef uint32_t TickType_t;
typedef uint32_t UBaseType_t;
typedef struct {
    UBaseType_t xOverflowCount;
    TickType_t xTimeOnEntering;
} TimeOut_t;

#define configTICK_RATE_HZ 1000u
#define portMAX_DELAY ((TickType_t)0xffffffffu)

#endif
