/*
Universidad del Valle de Guatemala
Programación de Mircoprocesadores
Laboratorio 6 - Práctica 5
Autor: Josué David Hernández Morales - 22183
*/

#include "../include/pipeline.hpp"
#include <iostream>
#include <chrono>
#include <random>
#include <cmath>
#include <iomanip>
#include <unistd.h>
#include <cstdlib>

// Variable global para pthread_once
PipelineState* g_pipeline_state = nullptr;

// Inicialización única con pthread_once
void init_pipeline_once() {
    // Esta función se ejecuta solo una vez por pthread_once_t
    std::cout << "Pipeline initialized once\n";
}

// Etapa 1: Generador de datos
void* stage1_generator(void* arg) {
    PipelineState* state = static_cast<PipelineState*>(arg);
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(1, 1000);
    
    for (int tick = 0; tick < state->config->num_ticks && !state->config->shutdown; ++tick) {
        // Generar lote de datos aleatorios
        RawData batch;
        batch.reserve(state->config->batch_size);
        
        for (int i = 0; i < state->config->batch_size; ++i) {
            batch.push_back(dis(gen));
        }
        
        // Enviar datos a la siguiente etapa
        state->stage1_to_stage2.push(std::move(batch));
        
        // Sincronizar con barrier para este tick
        pthread_barrier_wait(&state->tick_barrier);
    }
    
    return nullptr;
}

// Etapa 2: Filtro (solo números pares)
void* stage2_filter(void* arg) {
    PipelineState* state = static_cast<PipelineState*>(arg);
    
    for (int tick = 0; tick < state->config->num_ticks && !state->config->shutdown; ++tick) {
        RawData batch;
        
        // Esperar datos de la etapa anterior
        while (!state->stage1_to_stage2.try_pop(batch)) {
            if (state->config->shutdown) return nullptr;
            usleep(1); // 1 microsegundo
        }
        
        // Filtrar solo números pares
        FilteredData filtered;
        for (int num : batch) {
            if (num % 2 == 0) {
                filtered.push_back(num);
            }
        }
        
        // Enviar datos filtrados a la siguiente etapa
        state->stage2_to_stage3.push(std::move(filtered));
        
        // Sincronizar con barrier para este tick
        pthread_barrier_wait(&state->tick_barrier);
    }
    
    return nullptr;
}

// Etapa 3: Reductor (suma de valores)
void* stage3_reducer(void* arg) {
    PipelineState* state = static_cast<PipelineState*>(arg);
    
    for (int tick = 0; tick < state->config->num_ticks && !state->config->shutdown; ++tick) {
        FilteredData batch;
        
        // Esperar datos de la etapa anterior
        while (!state->stage2_to_stage3.try_pop(batch)) {
            if (state->config->shutdown) return nullptr;
            usleep(1); // 1 microsegundo
        }
        
        // Reducir: sumar todos los valores
        ReducedData sum = 0;
        for (int num : batch) {
            sum += num;
        }
        
        // Almacenar resultado final
        state->final_results.push(sum);
        __sync_fetch_and_add(&state->completed_ticks, 1);
        
        // Sincronizar con barrier para este tick
        pthread_barrier_wait(&state->tick_barrier);
    }
    
    return nullptr;
}

void cleanup_pipeline(PipelineState& state) {
    pthread_barrier_destroy(&state.tick_barrier);
    pthread_barrier_destroy(&state.completion_barrier);
}

double run_pipeline_benchmark(int num_ticks, int batch_size) {
    PipelineConfig config;
    config.num_ticks = num_ticks;
    config.batch_size = batch_size;
    config.shutdown = false;
    
    PipelineState state;
    state.config = &config;
    state.completed_ticks = 0;
    
    // Inicializar barriers para 3 threads (una por etapa)
    pthread_barrier_init(&state.tick_barrier, nullptr, 3);
    pthread_barrier_init(&state.completion_barrier, nullptr, 3);
    
    // Inicializar pthread_once
    state.init_once = PTHREAD_ONCE_INIT;
    g_pipeline_state = &state;
    
    // Usar pthread_once para inicialización única
    pthread_once(&state.init_once, init_pipeline_once);
    
    // Crear threads para cada etapa del pipeline
    pthread_t stage1_thread, stage2_thread, stage3_thread;
    
    auto start_time = std::chrono::high_resolution_clock::now();
    
    pthread_create(&stage1_thread, nullptr, stage1_generator, &state);
    pthread_create(&stage2_thread, nullptr, stage2_filter, &state);
    pthread_create(&stage3_thread, nullptr, stage3_reducer, &state);
    
    // Esperar que todos los threads terminen
    pthread_join(stage1_thread, nullptr);
    pthread_join(stage2_thread, nullptr);
    pthread_join(stage3_thread, nullptr);
    
    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);
    
    // Calcular throughput (elementos procesados por segundo)
    double total_elements = static_cast<double>(num_ticks * batch_size);
    double seconds = duration.count() / 1000000.0;
    double throughput = total_elements / seconds;
    
    cleanup_pipeline(state);
    
    return throughput;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Uso: " << argv[0] << " <num_ticks> <batch_size>\n";
        return 1;
    }
    
    int num_ticks = std::atoi(argv[1]);
    int batch_size = std::atoi(argv[2]);
    
    if (num_ticks <= 0 || batch_size <= 0) {
        std::cerr << "Error: num_ticks y batch_size deben ser positivos\n";
        return 1;
    }
    
    std::cout << "Pipeline de 3 etapas - Benchmark\n";
    std::cout << "Ticks: " << num_ticks << ", Batch size: " << batch_size << "\n";
    std::cout << "Ejecutando 5 iteraciones...\n\n";
    
    std::vector<double> throughputs;
    
    // Ejecutar 5 veces y recopilar throughputs
    for (int i = 1; i <= 5; ++i) {
        std::cout << "Iteración " << i << "... ";
        double throughput = run_pipeline_benchmark(num_ticks, batch_size);
        throughputs.push_back(throughput);
        std::cout << std::fixed << std::setprecision(2) 
                  << throughput << " elementos/seg\n";
    }
    
    // Calcular estadísticas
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
    double std_dev = std::sqrt(variance);
    
    std::cout << "\n=== RESULTADOS FINALES ===\n";
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Throughput promedio: " << mean << " elementos/seg\n";
    std::cout << "Desviación estándar: " << std_dev << " elementos/seg\n";
    std::cout << "Elementos totales procesados: " << (num_ticks * batch_size) << "\n";
    
    return 0;
}