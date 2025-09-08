#pragma once
#include <pthread.h>
#include <stdint.h>

// Ring buffer structure for producer-consumer
struct Ring {
    int *buffer;
    int head;
    int tail;
    int count;
    int size;
    bool stop;  // Shutdown flag
    
    pthread_mutex_t mutex;
    pthread_cond_t cond_not_full;
    pthread_cond_t cond_not_empty;
    
    Ring(int buffer_size);
    ~Ring();
};

// Core ring buffer operations
void ring_push(Ring* ring, int value);
int ring_pop(Ring* ring, bool* stopped);
void ring_shutdown(Ring* ring);

// Producer/Consumer thread functions
void* producer_thread(void* arg);
void* consumer_thread(void* arg);

// Thread data structure
struct ThreadData {
    Ring* ring;
    int elements;
    int thread_id;
};