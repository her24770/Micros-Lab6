#ifndef DEADLOCK_DEMO_HPP
#define DEADLOCK_DEMO_HPP

#include <pthread.h>
#include <iostream>
#include <unistd.h>
#include <chrono>
#include <string>

// Mutex globales para demostración de deadlock
extern pthread_mutex_t mutexA;
extern pthread_mutex_t mutexB;

// Estructura para pasar datos a los hilos
struct ThreadData {
    int thread_id;
    bool use_fixed_order;
};

// Funciones de los hilos
void* thread1_func(void* arg);
void* thread2_func(void* arg);

// Funciones principales
void run_deadlock_demo();
void run_fixed_demo();
void benchmark_execution(const std::string& mode, int timeout_seconds = 0);

// Utilidades
void init_mutexes();
void destroy_mutexes();
double get_time_diff(const std::chrono::high_resolution_clock::time_point& start,
                    const std::chrono::high_resolution_clock::time_point& end);

#endif // DEADLOCK_DEMO_HPP