/*
Universidad del Valle de Guatemala
Programación de Mircoprocesadores
Laboratorio 6 - Práctica 1
Autor: Josué David Hernández Morales - 22183
*/

#include <iostream>
#include <vector>
#include <pthread.h>
#include <atomic>
#include <cstring>
#include <cstdlib>
#include <time.h>
#include <iomanip>
#include <cmath>

// Obtiene el tiempo actual en segundos con precisión de nanosegundos
double now_s() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

// Variables globales para cada versión del contador
long global_counter_naive = 0;
long global_counter_mutex = 0;
std::atomic<long> global_counter_atomic{0};

// Mutex para proteger el contador
pthread_mutex_t counter_mutex = PTHREAD_MUTEX_INITIALIZER;

// Estructura para pasar argumentos a los hilos
struct thread_args {
    int thread_id;
    long iterations;
};

// Worker naive: incrementa el contador sin sincronización
void* worker_naive(void* arg) {
    thread_args* args = (thread_args*)arg;
    
    for (long i = 0; i < args->iterations; i++) {
        global_counter_naive++;
    }
    
    return nullptr;
}

// Worker con mutex: incrementa el contador usando mutex
void* worker_mutex(void* arg) {
    thread_args* args = (thread_args*)arg;
    
    for (long i = 0; i < args->iterations; i++) {
        pthread_mutex_lock(&counter_mutex);
        global_counter_mutex++;
        pthread_mutex_unlock(&counter_mutex);
    }
    
    return nullptr;
}

// Worker atómico: usa std::atomic para incrementos thread-safe
void* worker_atomic(void* arg) {
    thread_args* args = (thread_args*)arg;
    
    for (long i = 0; i < args->iterations; i++) {
        global_counter_atomic.fetch_add(1, std::memory_order_relaxed);
    }
    
    return nullptr;
}

// Ejecuta una versión específica del benchmark
double run_benchmark(void*(*worker_func)(void*), int num_threads, long iterations, 
                    const std::string& version_name, long expected_value) {
    
    // Reiniciar contadores globales
    global_counter_naive = 0;
    global_counter_mutex = 0;
    global_counter_atomic.store(0);
    
    // Crear vectores para hilos y argumentos
    std::vector<pthread_t> threads(num_threads);
    std::vector<thread_args> args(num_threads);
    
    // Configurar argumentos para cada hilo
    for (int i = 0; i < num_threads; i++) {
        args[i].thread_id = i;
        args[i].iterations = iterations;
    }
    
    // Medir tiempo de inicio
    double start_time = now_s();
    
    // Crear hilos
    for (int i = 0; i < num_threads; i++) {
        int ret = pthread_create(&threads[i], nullptr, worker_func, &args[i]);
        if (ret != 0) {
            std::cerr << "Error creando hilo " << i << ": " << strerror(ret) << std::endl;
            exit(1);
        }
    }
    
    // Esperar que terminen todos los hilos
    for (int i = 0; i < num_threads; i++) {
        int ret = pthread_join(threads[i], nullptr);
        if (ret != 0) {
            std::cerr << "Error esperando hilo " << i << ": " << strerror(ret) << std::endl;
            exit(1);
        }
    }
    
    // Medir tiempo final
    double end_time = now_s();
    double elapsed_time = end_time - start_time;
    
    // Obtener resultado final
    long final_value = 0;
    if (version_name == "Naive") {
        final_value = global_counter_naive;
    } else if (version_name == "Mutex") {
        final_value = global_counter_mutex;
    } else if (version_name == "Atomic") {
        final_value = global_counter_atomic.load();
    }
    
    // Mostrar resultados
    double throughput = (double)(num_threads * iterations) / elapsed_time;
    std::cout << std::setw(8) << version_name 
              << " | Valor: " << std::setw(10) << final_value
              << " | Tiempo: " << std::setw(8) << std::fixed << std::setprecision(6) << elapsed_time << "s"
              << " | Throughput: " << std::setw(12) << std::scientific << std::setprecision(2) << throughput << " ops/s";
    
    // Verificar corrección del resultado
    if (final_value != expected_value && version_name != "Naive") {
        std::cout << " | ERROR";
    } else if (version_name == "Naive" && final_value != expected_value) {
        std::cout << " | RACE CONDITION";
    }
    
    std::cout << std::endl;
    
    return elapsed_time;
}

// Calcula la desviación estándar de un vector de tiempos
double calculate_stddev(const std::vector<double>& times, double mean) {
    if (times.size() <= 1) return 0.0;
    
    double sum_sq_diff = 0.0;
    for (double time : times) {
        double diff = time - mean;
        sum_sq_diff += diff * diff;
    }
    
    return std::sqrt(sum_sq_diff / (times.size() - 1));
}

// Ejecuta múltiples iteraciones del benchmark y calcula estadísticas
void run_multiple_benchmarks(int num_threads, long iterations, int num_runs = 5) {
    long expected_value = (long)num_threads * iterations;
    
    std::cout << "=== BENCHMARK: " << num_threads << " hilos, " << iterations 
              << " iteraciones por hilo (" << num_runs << " ejecuciones) ===" << std::endl;
    
    // Arrays para almacenar tiempos de cada versión
    std::vector<double> naive_times, mutex_times, atomic_times;
    
    for (int run = 0; run < num_runs; run++) {
        std::cout << "\n--- Ejecución " << (run + 1) << " ---" << std::endl;
        
        naive_times.push_back(run_benchmark(worker_naive, num_threads, iterations, "Naive", expected_value));
        mutex_times.push_back(run_benchmark(worker_mutex, num_threads, iterations, "Mutex", expected_value));
        atomic_times.push_back(run_benchmark(worker_atomic, num_threads, iterations, "Atomic", expected_value));
    }
    
    // Calcular estadísticas
    auto calculate_stats = [](const std::vector<double>& times) {
        double sum = 0.0;
        for (double time : times) sum += time;
        double mean = sum / times.size();
        double stddev = calculate_stddev(times, mean);
        return std::make_pair(mean, stddev);
    };
    
    auto naive_stats = calculate_stats(naive_times);
    auto mutex_stats = calculate_stats(mutex_times);
    auto atomic_stats = calculate_stats(atomic_times);
    
    long total_ops = (long)num_threads * iterations;
    
    // Mostrar estadísticas finales
    std::cout << "\n=== ESTADÍSTICAS FINALES ===" << std::endl;
    std::cout << std::setw(8) << "Versión" << " | " 
              << std::setw(12) << "Tiempo (s)" << " | " 
              << std::setw(15) << "Throughput (ops/s)" << " | " 
              << std::setw(12) << "Desv. Std (s)" << std::endl;
    std::cout << std::string(60, '-') << std::endl;
    
    auto print_stats = [&](const std::string& name, const std::pair<double, double>& stats) {
        double mean_time = stats.first;
        double stddev_time = stats.second;
        double throughput = total_ops / mean_time;
        
        std::cout << std::setw(8) << name 
                  << " | " << std::setw(10) << std::fixed << std::setprecision(6) << mean_time
                  << " | " << std::setw(13) << std::scientific << std::setprecision(2) << throughput
                  << " | " << std::setw(10) << std::fixed << std::setprecision(6) << stddev_time
                  << std::endl;
    };
    
    print_stats("Naive", naive_stats);
    print_stats("Mutex", mutex_stats);
    print_stats("Atomic", atomic_stats);
}

void print_usage(const char* program_name) {
    std::cout << "Uso: " << program_name << " <num_hilos> <iteraciones_por_hilo>" << std::endl;
    std::cout << "Ejemplo: " << program_name << " 4 1000000" << std::endl;
}

int main(int argc, char* argv[]) {
    // Verificar argumentos de línea de comandos
    if (argc != 3) {
        print_usage(argv[0]);
        return 1;
    }
    
    int num_threads = std::atoi(argv[1]);
    long iterations = std::atol(argv[2]);
    
    // Validar argumentos
    if (num_threads <= 0) {
        std::cerr << "Error: El número de hilos debe ser mayor que 0" << std::endl;
        return 1;
    }
    
    if (iterations <= 0) {
        std::cerr << "Error: El número de iteraciones debe ser mayor que 0" << std::endl;
        return 1;
    }
    
    // Ejecutar benchmarks
    run_multiple_benchmarks(num_threads, iterations, 5);
    
    // Limpiar recursos
    pthread_mutex_destroy(&counter_mutex);
    
    return 0;
}