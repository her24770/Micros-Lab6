/*
Universidad del Valle de Guatemala
Programación de Mircoprocesadores
Laboratorio 6 - Práctica 4
Autor: Josué David Hernández Morales - 22183
*/
#include "../include/deadlock_demo.hpp"
#include <signal.h>
#include <sys/wait.h>

// Mutex globales
pthread_mutex_t mutexA = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutexB = PTHREAD_MUTEX_INITIALIZER;

void init_mutexes() {
    pthread_mutex_init(&mutexA, nullptr);
    pthread_mutex_init(&mutexB, nullptr);
}

void destroy_mutexes() {
    pthread_mutex_destroy(&mutexA);
    pthread_mutex_destroy(&mutexB);
}

double get_time_diff(const std::chrono::high_resolution_clock::time_point& start,
                    const std::chrono::high_resolution_clock::time_point& end) {
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    return duration.count() / 1000.0; // milisegundos
}

// Hilo 1: En modo deadlock (A→B), en modo fixed (A→B)
void* thread1_func(void* arg) {
    ThreadData* data = static_cast<ThreadData*>(arg);
    
    std::cout << "Thread " << data->thread_id << " iniciando..." << std::endl;
    
    if (!data->use_fixed_order) {
        // DEADLOCK: Thread 1 toma A primero, luego B
        std::cout << "Thread " << data->thread_id << " intentando lock A..." << std::endl;
        pthread_mutex_lock(&mutexA);
        std::cout << "Thread " << data->thread_id << " obtuvo lock A" << std::endl;
        
        usleep(100000); // 100ms delay para forzar interleaving
        
        std::cout << "Thread " << data->thread_id << " intentando lock B..." << std::endl;
        pthread_mutex_lock(&mutexB);
        std::cout << "Thread " << data->thread_id << " obtuvo lock B" << std::endl;
        
        // Trabajo simulado
        usleep(50000);
        
        pthread_mutex_unlock(&mutexB);
        pthread_mutex_unlock(&mutexA);
    } else {
        // FIXED: Orden total - siempre A primero, luego B
        std::cout << "Thread " << data->thread_id << " intentando lock A (orden fijo)..." << std::endl;
        pthread_mutex_lock(&mutexA);
        std::cout << "Thread " << data->thread_id << " obtuvo lock A" << std::endl;
        
        usleep(50000); // Delay menor para demostrar que funciona
        
        std::cout << "Thread " << data->thread_id << " intentando lock B (orden fijo)..." << std::endl;
        pthread_mutex_lock(&mutexB);
        std::cout << "Thread " << data->thread_id << " obtuvo lock B" << std::endl;
        
        // Trabajo simulado
        usleep(50000);
        
        pthread_mutex_unlock(&mutexB);
        pthread_mutex_unlock(&mutexA);
    }
    
    std::cout << "Thread " << data->thread_id << " terminando" << std::endl;
    return nullptr;
}

// Hilo 2: En modo deadlock (B→A), en modo fixed (A→B)
void* thread2_func(void* arg) {
    ThreadData* data = static_cast<ThreadData*>(arg);
    
    std::cout << "Thread " << data->thread_id << " iniciando..." << std::endl;
    
    if (!data->use_fixed_order) {
        // DEADLOCK: Thread 2 toma B primero, luego A (orden opuesto)
        std::cout << "Thread " << data->thread_id << " intentando lock B..." << std::endl;
        pthread_mutex_lock(&mutexB);
        std::cout << "Thread " << data->thread_id << " obtuvo lock B" << std::endl;
        
        usleep(100000); // 100ms delay para forzar interleaving
        
        std::cout << "Thread " << data->thread_id << " intentando lock A..." << std::endl;
        pthread_mutex_lock(&mutexA);
        std::cout << "Thread " << data->thread_id << " obtuvo lock A" << std::endl;
        
        // Trabajo simulado
        usleep(50000);
        
        pthread_mutex_unlock(&mutexA);
        pthread_mutex_unlock(&mutexB);
    } else {
        // FIXED: Mismo orden total que Thread 1 - A primero, luego B
        std::cout << "Thread " << data->thread_id << " intentando lock A (orden fijo)..." << std::endl;
        pthread_mutex_lock(&mutexA);
        std::cout << "Thread " << data->thread_id << " obtuvo lock A" << std::endl;
        
        usleep(50000); // Delay menor para demostrar que funciona
        
        std::cout << "Thread " << data->thread_id << " intentando lock B (orden fijo)..." << std::endl;
        pthread_mutex_lock(&mutexB);
        std::cout << "Thread " << data->thread_id << " obtuvo lock B" << std::endl;
        
        // Trabajo simulado
        usleep(50000);
        
        pthread_mutex_unlock(&mutexB);
        pthread_mutex_unlock(&mutexA);
    }
    
    std::cout << "Thread " << data->thread_id << " terminando" << std::endl;
    return nullptr;
}

void run_deadlock_demo() {
    std::cout << "\n=== DEMOSTRACIÓN DE DEADLOCK ===" << std::endl;
    std::cout << "Thread 1: lock A → lock B" << std::endl;
    std::cout << "Thread 2: lock B → lock A (orden opuesto)" << std::endl;
    
    pthread_t thread1, thread2;
    ThreadData data1 = {1, false}; // false = usar orden que causa deadlock
    ThreadData data2 = {2, false};
    
    init_mutexes();
    
    pthread_create(&thread1, nullptr, thread1_func, &data1);
    pthread_create(&thread2, nullptr, thread2_func, &data2);
    
    pthread_join(thread1, nullptr);
    pthread_join(thread2, nullptr);
    
    destroy_mutexes();
    std::cout << "=== DEMO DEADLOCK COMPLETADO ===" << std::endl;
}

void run_fixed_demo() {
    std::cout << "\n=== DEMOSTRACIÓN DE VERSIÓN CORREGIDA ===" << std::endl;
    std::cout << "Thread 1: lock A → lock B (orden total)" << std::endl;
    std::cout << "Thread 2: lock A → lock B (mismo orden total)" << std::endl;
    
    pthread_t thread1, thread2;
    ThreadData data1 = {1, true}; // true = usar orden fijo
    ThreadData data2 = {2, true};
    
    init_mutexes();
    
    pthread_create(&thread1, nullptr, thread1_func, &data1);
    pthread_create(&thread2, nullptr, thread2_func, &data2);
    
    pthread_join(thread1, nullptr);
    pthread_join(thread2, nullptr);
    
    destroy_mutexes();
    std::cout << "=== DEMO VERSIÓN CORREGIDA COMPLETADO ===" << std::endl;
}

void benchmark_execution(const std::string& mode, int timeout_seconds) {
    auto start = std::chrono::high_resolution_clock::now();
    
    if (timeout_seconds > 0) {
        // Usar fork para manejar timeout
        pid_t pid = fork();
        if (pid == 0) {
            // Proceso hijo ejecuta la demo
            if (mode == "deadlock") {
                run_deadlock_demo();
            } else {
                run_fixed_demo();
            }
            exit(0);
        } else {
            // Proceso padre maneja timeout
            int status;
            alarm(timeout_seconds);
            
            signal(SIGALRM, [](int sig) {
                std::cout << "\n!!! TIMEOUT - DEADLOCK DETECTADO !!!" << std::endl;
                kill(0, SIGKILL);
            });
            
            waitpid(pid, &status, 0);
            alarm(0);
        }
    } else {
        // Sin timeout
        if (mode == "deadlock") {
            run_deadlock_demo();
        } else {
            run_fixed_demo();
        }
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    double execution_time = get_time_diff(start, end);
    std::cout << "Tiempo de ejecución: " << execution_time << " ms" << std::endl;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "Uso: " << argv[0] << " <modo> [timeout]" << std::endl;
        std::cout << "Modos: deadlock, fixed" << std::endl;
        std::cout << "Timeout: segundos (opcional, solo para modo deadlock)" << std::endl;
        return 1;
    }
    
    std::string mode = argv[1];
    int timeout = (argc > 2) ? std::atoi(argv[2]) : 0;
    
    std::cout << "=== PRÁCTICA 4: DEADLOCK INTENCIONAL Y CORRECCIÓN ===" << std::endl;
    std::cout << "Modo: " << mode << std::endl;
    if (timeout > 0) {
        std::cout << "Timeout: " << timeout << " segundos" << std::endl;
    }
    
    // Ejecutar 5 veces para demostrar consistencia
    for (int i = 1; i <= 5; i++) {
        std::cout << "\n--- EJECUCIÓN " << i << "/5 ---" << std::endl;
        benchmark_execution(mode, timeout);
        
        if (mode == "fixed") {
            usleep(500000); // Pausa entre ejecuciones exitosas
        }
    }
    
    return 0;
}