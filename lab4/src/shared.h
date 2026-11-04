#ifndef SHARED_H
#define SHARED_H
#include <limits.h>
#include <semaphore.h>
#include <stddef.h>

#define CHUNK 1024
#define CAPACITY (CHUNK * MB_LEN_MAX)

enum message { DATA, END, ERROR };

typedef struct {
    sem_t upper_ready, spaces_ready, result_ready;
    enum message type;
    size_t length;
    unsigned char data[CAPACITY];
} Shared;
#endif
