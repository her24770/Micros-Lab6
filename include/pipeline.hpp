#ifndef PIPELINE_HPP
#define PIPELINE_HPP

#include <pthread.h>
#include <vector>
#include <queue>
#include <mutex>

// Configuración del pipeline
struct PipelineConfig {
    int num_ticks;
    int batch_size;
    volatile bool shutdown;
};

// Buffer compartido entre etapas
template<typename T>
class ThreadSafeQueue {
private:
    std::queue<T> queue_;
    mutable std::mutex mutex_;
    
public:
    void push(const T& item) {
        std::lock_guard<std::mutex> lock(mutex_);
        queue_.push(item);
    }
    
    bool try_pop(T& item) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (queue_.empty()) return false;
        item = queue_.front();
        queue_.pop();
        return true;
    }
    
    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.size();
    }
    
    bool empty() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.empty();
    }
};

// Estructuras de datos del pipeline
using RawData = std::vector<int>;
using FilteredData = std::vector<int>;
using ReducedData = long long;

// Estado compartido del pipeline
struct PipelineState {
    ThreadSafeQueue<RawData> stage1_to_stage2;
    ThreadSafeQueue<FilteredData> stage2_to_stage3;
    ThreadSafeQueue<ReducedData> final_results;
    
    // Sincronización con barriers
    pthread_barrier_t tick_barrier;
    pthread_barrier_t completion_barrier;
    
    // Inicialización única
    pthread_once_t init_once;
    
    PipelineConfig* config;
    volatile int completed_ticks;
};

// Prototipos de funciones
void* stage1_generator(void* arg);
void* stage2_filter(void* arg);
void* stage3_reducer(void* arg);
void init_pipeline_once();
void cleanup_pipeline(PipelineState& state);

// Variables globales para pthread_once
extern PipelineState* g_pipeline_state;

#endif // PIPELINE_HPP