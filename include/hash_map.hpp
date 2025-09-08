#ifndef HASH_MAP_HPP
#define HASH_MAP_HPP

#include <pthread.h>
#include <vector>
#include <list>
#include <functional>

template<typename K, typename V>
class HashMap {
private:
    struct Node {
        K key;
        V value;
        Node(const K& k, const V& v) : key(k), value(v) {}
    };
    
    std::vector<std::list<Node>> buckets;
    size_t bucket_count;
    pthread_rwlock_t rwlock;
    pthread_mutex_t mutex;
    
    size_t hash_func(const K& key) const {
        return std::hash<K>{}(key) % bucket_count;
    }

public:
    HashMap(size_t size = 256) : bucket_count(size), buckets(size) {
        pthread_rwlock_init(&rwlock, nullptr);
        pthread_mutex_init(&mutex, nullptr);
    }
    
    ~HashMap() {
        pthread_rwlock_destroy(&rwlock);
        pthread_mutex_destroy(&mutex);
    }
    
    HashMap(const HashMap&) = delete;
    HashMap& operator=(const HashMap&) = delete;
    
    // Con rwlock
    bool get(const K& key, V& value) {
        pthread_rwlock_rdlock(&rwlock);  // Lock de lectura
        
        size_t bucket_idx = hash_func(key);
        for (const auto& node : buckets[bucket_idx]) {
            if (node.key == key) {
                value = node.value;
                pthread_rwlock_unlock(&rwlock);
                return true;
            }
        }
        
        pthread_rwlock_unlock(&rwlock);
        return false;
    }
    
    void put(const K& key, const V& value) {
        pthread_rwlock_wrlock(&rwlock);  // Lock de escritura
        
        size_t bucket_idx = hash_func(key);
        
        for (auto& node : buckets[bucket_idx]) {
            if (node.key == key) {
                node.value = value;
                pthread_rwlock_unlock(&rwlock);
                return;
            }
        }
        
        buckets[bucket_idx].emplace_back(key, value);
        pthread_rwlock_unlock(&rwlock);
    }
    
    // Con mutex para comparación
    bool get_mutex(const K& key, V& value) {
        pthread_mutex_lock(&mutex);
        
        size_t bucket_idx = hash_func(key);
        for (const auto& node : buckets[bucket_idx]) {
            if (node.key == key) {
                value = node.value;
                pthread_mutex_unlock(&mutex);
                return true;
            }
        }
        
        pthread_mutex_unlock(&mutex);
        return false;
    }
    
    void put_mutex(const K& key, const V& value) {
        pthread_mutex_lock(&mutex);
        
        size_t bucket_idx = hash_func(key);
        
        for (auto& node : buckets[bucket_idx]) {
            if (node.key == key) {
                node.value = value;
                pthread_mutex_unlock(&mutex);
                return;
            }
        }
        
        buckets[bucket_idx].emplace_back(key, value);
        pthread_mutex_unlock(&mutex);
    }
};

#endif