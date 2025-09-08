/*
Universidad del Valle de Guatemala
Programación de Mircoprocesadores
Laboratorio 6 - Práctica 2
Autor: Josué David Hernández Morales - 22183
*/

#include <iostream>
#include <pthread.h>
#include <cstdlib>
#include <chrono>
#include <cmath>
#include <unistd.h>
#include "../include/ring_buffer.hpp"

using namespace std;
using namespace std::chrono;

// Constructor
Ring::Ring(int buffer_size) : head(0), tail(0), count(0), size(buffer_size), stop(false) {
    buffer = new int[size];
    pthread_mutex_init(&mutex, nullptr);
    pthread_cond_init(&cond_not_full, nullptr);
    pthread_cond_init(&cond_not_empty, nullptr);
}

// Destructor
Ring::~Ring() {
    delete[] buffer;
    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&cond_not_full);
    pthread_cond_destroy(&cond_not_empty);
}

// Push element to ring (blocks if full)
void ring_push(Ring* ring, int value) {
    pthread_mutex_lock(&ring->mutex);
    
    // Wait while buffer is full and not shutting down
    while (ring->count == ring->size && !ring->stop) {
        pthread_cond_wait(&ring->cond_not_full, &ring->mutex);
    }
    
    if (!ring->stop) {
        ring->buffer[ring->tail] = value;
        ring->tail = (ring->tail + 1) % ring->size;
        ring->count++;
        pthread_cond_signal(&ring->cond_not_empty);
    }
    
    pthread_mutex_unlock(&ring->mutex);
}

// Pop element from ring (blocks if empty)
int ring_pop(Ring* ring, bool* stopped) {
    pthread_mutex_lock(&ring->mutex);
    
    // Wait while buffer is empty and not shutting down
    while (ring->count == 0 && !ring->stop) {
        pthread_cond_wait(&ring->cond_not_empty, &ring->mutex);
    }
    
    int value = -1;
    *stopped = ring->stop && ring->count == 0;
    
    if (!*stopped) {
        value = ring->buffer[ring->head];
        ring->head = (ring->head + 1) % ring->size;
        ring->count--;
        pthread_cond_signal(&ring->cond_not_full);
    }
    
    pthread_mutex_unlock(&ring->mutex);
    return value;
}

// Shutdown ring buffer and wake up blocked threads
void ring_shutdown(Ring* ring) {
    pthread_mutex_lock(&ring->mutex);
    ring->stop = true;
    pthread_cond_broadcast(&ring->cond_not_full);
    pthread_cond_broadcast(&ring->cond_not_empty);
    pthread_mutex_unlock(&ring->mutex);
}

// Producer thread function
void* producer_thread(void* arg) {
    ThreadData* data = (ThreadData*)arg;
    
    for (int i = 1; i <= data->elements; i++) {
        ring_push(data->ring, i);
    }
    
    return nullptr;
}

// Consumer thread function
void* consumer_thread(void* arg) {
    ThreadData* data = (ThreadData*)arg;
    bool stopped;
    int consumed = 0;
    
    while (consumed < data->elements) {
        int value = ring_pop(data->ring, &stopped);
        if (stopped) break;
        consumed++;
    }
    
    return nullptr;
}

// Run single benchmark
double run_benchmark(int buffer_size, int elements) {
    Ring ring(buffer_size);
    
    ThreadData prod_data = {&ring, elements, 0};
    ThreadData cons_data = {&ring, elements, 1};
    
    pthread_t producer, consumer;
    
    auto start = high_resolution_clock::now();
    
    pthread_create(&producer, nullptr, producer_thread, &prod_data);
    pthread_create(&consumer, nullptr, consumer_thread, &cons_data);
    
    pthread_join(producer, nullptr);
    pthread_join(consumer, nullptr);
    
    auto end = high_resolution_clock::now();
    
    ring_shutdown(&ring);
    
    auto duration = duration_cast<microseconds>(end - start);
    return (double)elements / (duration.count() / 1000000.0);
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        cerr << "Uso: " << argv[0] << " <buffer_size> <elements>\n";
        return 1;
    }
    
    int buffer_size = atoi(argv[1]);
    int elements = atoi(argv[2]);
    
    if (buffer_size <= 0 || elements <= 0) {
        cerr << "Error: buffer_size y elements deben ser > 0\n";
        return 1;
    }
    
    cout << "=== Ring Buffer Producer-Consumer Benchmark ===\n";
    cout << "Buffer size: " << buffer_size << "\n";
    cout << "Elements: " << elements << "\n";
    cout << "Running 5 iterations...\n\n";
    
    double throughputs[5];
    double sum = 0.0;
    
    // Run 5 benchmarks
    for (int i = 0; i < 5; i++) {
        throughputs[i] = run_benchmark(buffer_size, elements);
        sum += throughputs[i];
        cout << "Run " << (i+1) << ": " << throughputs[i] << " elements/sec\n";
        
        if (i < 4) usleep(100000); // Brief pause between runs
    }
    
    // Calculate statistics
    double mean = sum / 5.0;
    double variance = 0.0;
    
    for (int i = 0; i < 5; i++) {
        variance += (throughputs[i] - mean) * (throughputs[i] - mean);
    }
    variance /= 5.0;
    double stddev = sqrt(variance);
    
    cout << "\n=== Results ===\n";
    cout << "Mean throughput: " << mean << " elements/sec\n";
    cout << "Standard deviation: " << stddev << " elements/sec\n";
    cout << "Coefficient of variation: " << (stddev/mean)*100 << "%\n";
    
    return 0;
}