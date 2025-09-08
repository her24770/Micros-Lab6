/*
Universidad del Valle de Guatemala
Programación de Mircoprocesadores
Laboratorio 6 - Práctica 3
Autor: Josué David Hernández Morales - 22183
*/
#include <iostream>
#include <pthread.h>
#include <chrono>
#include <vector>
#include <random>
#include <atomic>
#include <cmath>
#include <iomanip>
#include "hash_map.hpp"

// Variables globales
HashMap<int, int> global_map(256);
std::atomic<int> operations_completed{0};
std::atomic<int> reads_completed{0};
std::atomic<int> writes_completed{0};

int total_operations;
int read_percentage;
int num_threads;

struct ThreadData {
    int thread_id;
    bool use_rwlock;
};

void* worker_thread(void* arg) {
    ThreadData* data = static_cast<ThreadData*>(arg);
    
    thread_local std::mt19937 gen(std::random_device{}() + data->thread_id);
    std::uniform_int_distribution<> op_dist(1, 100);
    std::uniform_int_distribution<> key_dist(1, 1000);
    std::uniform_int_distribution<> value_dist(1, 10000);
    
    int local_ops = 0;
    const int ops_per_thread = total_operations / num_threads;
    
    while (local_ops < ops_per_thread && operations_completed.load() < total_operations) {
        bool is_read = op_dist(gen) <= read_percentage;
        int key = key_dist(gen);
        
        if (is_read) {
            int value;
            if (data->use_rwlock) {
                global_map.get(key, value);
            } else {
                global_map.get_mutex(key, value);
            }
            reads_completed.fetch_add(1);
        } else {
            int value = value_dist(gen);
            if (data->use_rwlock) {
                global_map.put(key, value);
            } else {
                global_map.put_mutex(key, value);
            }
            writes_completed.fetch_add(1);
        }
        
        local_ops++;
        operations_completed.fetch_add(1);
    }
    
    return nullptr;
}

double benchmark_sync_type(bool use_rwlock) {
    operations_completed.store(0);
    reads_completed.store(0);
    writes_completed.store(0);
    
    std::vector<pthread_t> threads(num_threads);
    std::vector<ThreadData> thread_data(num_threads);
    
    auto start = std::chrono::high_resolution_clock::now();
    
    for (int i = 0; i < num_threads; i++) {
        thread_data[i] = {i, use_rwlock};
        pthread_create(&threads[i], nullptr, worker_thread, &thread_data[i]);
    }
    
    for (int i = 0; i < num_threads; i++) {
        pthread_join(threads[i], nullptr);
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    
    return static_cast<double>(operations_completed.load()) / (duration.count() / 1000000.0);
}

void print_statistics(const std::string& sync_type, const std::vector<double>& throughputs) {
    double sum = 0.0;
    for (double t : throughputs) {
        sum += t;
    }
    double mean = sum / throughputs.size();
    
    double variance = 0.0;
    for (double t : throughputs) {
        variance += (t - mean) * (t - mean);
    }
    variance /= throughputs.size();
    double stddev = std::sqrt(variance);
    
    std::cout << sync_type << ":\n";
    std::cout << "  Throughput promedio: " << static_cast<int>(mean) << " ops/seg\n";
    std::cout << "  Desviación estándar: " << static_cast<int>(stddev) << " ops/seg\n";
    std::cout << "  Lecturas: " << reads_completed.load() 
              << ", Escrituras: " << writes_completed.load() << "\n\n";
}

int main(int argc, char* argv[]) {
    if (argc != 4) {
        std::cerr << "Uso: " << argv[0] << " <hilos> <% lecturas> <total_ops>\n";
        std::cerr << "Ejemplo: " << argv[0] << " 8 90 1000000\n";
        return 1;
    }
    
    num_threads = std::atoi(argv[1]);
    read_percentage = std::atoi(argv[2]);
    total_operations = std::atoi(argv[3]);
    
    if (num_threads < 1 || read_percentage < 0 || read_percentage > 100 || total_operations < 1) {
        std::cerr << "Parámetros inválidos\n";
        return 1;
    }
    
    std::cout << "=== Benchmark Lectores/Escritores ===\n";
    std::cout << "Hilos: " << num_threads << "\n";
    std::cout << "Lecturas: " << read_percentage << "%, Escrituras: " << (100 - read_percentage) << "%\n";
    std::cout << "Total operaciones: " << total_operations << "\n\n";
    
    // Precalentar el mapa
    for (int i = 1; i <= 100; i++) {
        global_map.put(i, i * 10);
    }
    
    // Benchmark rwlock (5 ejecuciones)
    std::cout << "Ejecutando con pthread_rwlock_t...\n";
    std::vector<double> rwlock_throughputs;
    for (int run = 1; run <= 5; run++) {
        std::cout << "Run " << run << "/5... " << std::flush;
        double throughput = benchmark_sync_type(true);
        rwlock_throughputs.push_back(throughput);
        std::cout << static_cast<int>(throughput) << " ops/seg\n";
    }
    
    std::cout << "\nEjecutando con pthread_mutex_t...\n";
    std::vector<double> mutex_throughputs;
    for (int run = 1; run <= 5; run++) {
        std::cout << "Run " << run << "/5... " << std::flush;
        double throughput = benchmark_sync_type(false);
        mutex_throughputs.push_back(throughput);
        std::cout << static_cast<int>(throughput) << " ops/seg\n";
    }
    
    // Resultados finales
    std::cout << "\n=== RESULTADOS FINALES ===\n";
    print_statistics("pthread_rwlock_t", rwlock_throughputs);
    print_statistics("pthread_mutex_t", mutex_throughputs);
    
    // Mejora
    double rwlock_mean = 0.0, mutex_mean = 0.0;
    for (double t : rwlock_throughputs) rwlock_mean += t;
    for (double t : mutex_throughputs) mutex_mean += t;
    rwlock_mean /= rwlock_throughputs.size();
    mutex_mean /= mutex_throughputs.size();
    
    double improvement = ((rwlock_mean - mutex_mean) / mutex_mean) * 100;
    std::cout << "Mejora con rwlock: " << std::fixed << std::setprecision(1) 
              << improvement << "%\n";
    
    return 0;
}