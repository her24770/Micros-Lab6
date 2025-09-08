
import pandas as pd
import matplotlib.pyplot as plt
import numpy as np
import os
import sys

def load_data(csv_file):
    """Carga los datos del archivo CSV"""
    try:
        data = pd.read_csv(csv_file)
        print(f"Datos cargados exitosamente desde {csv_file}")
        print(f"Configuraciones encontradas: {len(data)} filas")
        return data
    except FileNotFoundError:
        print(f"Error: No se encontró el archivo {csv_file}")
        sys.exit(1)
    except Exception as e:
        print(f"Error al cargar los datos: {e}")
        sys.exit(1)

def plot_throughput_comparison(data, output_dir="results"):
    """Gráfica principal de comparación de throughput RWLock vs Mutex"""
    plt.figure(figsize=(12, 8))
    
    # Convertir throughput a Mops/s para mejor legibilidad
    ratio = data['ratio']
    rwlock_mops = data['rwlock_throughput'] / 1e6
    mutex_mops = data['mutex_throughput'] / 1e6
    
    # Crear gráfica con líneas y marcadores
    plt.plot(ratio, rwlock_mops, 'go-', linewidth=3, markersize=10, label='RWLock')
    plt.plot(ratio, mutex_mops, 'bs-', linewidth=3, markersize=10, label='Mutex')
    
    plt.xlabel('% Lecturas', fontsize=12)
    plt.ylabel('Throughput (Millones de ops/segundo)', fontsize=12)
    plt.title('Throughput vs % Lecturas - Práctica 3', fontsize=14, fontweight='bold')
    plt.legend(fontsize=12)
    plt.grid(True, alpha=0.3)
    
    # Configurar ticks del eje X
    plt.xticks(ratio)
    
    # Añadir valores en los puntos
    for i, (r, rw, m) in enumerate(zip(ratio, rwlock_mops, mutex_mops)):
        plt.annotate(f'{rw:.1f}M', 
                    xy=(r, rw), 
                    xytext=(5, 10), 
                    textcoords='offset points',
                    fontsize=9, 
                    color='green')
        plt.annotate(f'{m:.1f}M', 
                    xy=(r, m), 
                    xytext=(5, -15), 
                    textcoords='offset points',
                    fontsize=9, 
                    color='blue')
    
    plt.tight_layout()
    os.makedirs(output_dir, exist_ok=True)
    plt.savefig(f'{output_dir}/actividad3_rwlock_vs_mutex.png', dpi=300, bbox_inches='tight')
    plt.show()
    print(f"Gráfica guardada: {output_dir}/rwlock_vs_mutex.png")

def plot_speedup_analysis(data, output_dir="results"):
    """Gráfica de speedup de RWLock vs Mutex"""
    plt.figure(figsize=(12, 8))
    
    ratio = data['ratio']
    speedup = (data['rwlock_throughput'] / data['mutex_throughput'] - 1) * 100
    
    # Colores según si es mejora o degradación
    colors = ['red' if s < 0 else 'green' for s in speedup]
    
    plt.bar(ratio, speedup, color=colors, alpha=0.7, width=8)
    plt.axhline(y=0, color='black', linestyle='-', alpha=0.5)
    
    plt.xlabel('% Lecturas', fontsize=12)
    plt.ylabel('Mejora de RWLock vs Mutex (%)', fontsize=12)
    plt.title('Speedup RWLock vs Mutex por % Lecturas', fontsize=14, fontweight='bold')
    plt.grid(True, alpha=0.3)
    
    # Añadir valores en las barras
    for i, (r, s) in enumerate(zip(ratio, speedup)):
        plt.annotate(f'{s:.1f}%', 
                    xy=(r, s), 
                    xytext=(0, 10 if s >= 0 else -20), 
                    textcoords='offset points',
                    ha='center',
                    fontsize=11, 
                    fontweight='bold')
    
    plt.tight_layout()
    plt.savefig(f'{output_dir}/actividad3_rwlock_speedup.png', dpi=300, bbox_inches='tight')
    plt.show()
    print(f"Gráfica guardada: {output_dir}/rwlock_speedup.png")

def print_summary_stats(data):
    """Imprime estadísticas resumidas"""
    print("\n" + "="*60)
    print("ANÁLISIS ESTADÍSTICO - PRÁCTICA 3")
    print("="*60)
    
    print("Throughput por configuración:")
    for _, row in data.iterrows():
        ratio = row['ratio']
        rwlock = row['rwlock_throughput'] / 1e6
        mutex = row['mutex_throughput'] / 1e6
        speedup = row['speedup']
        
        print(f"  {ratio}% lecturas:")
        print(f"    RWLock: {rwlock:.1f} Mops/s")
        print(f"    Mutex:  {mutex:.1f} Mops/s")
        print(f"    Speedup: {speedup:.1f}%")
        print()
    
    # Encontrar mejor configuración para RWLock
    best_rwlock_idx = data['rwlock_throughput'].idxmax()
    best_ratio = data.loc[best_rwlock_idx, 'ratio']
    best_throughput = data.loc[best_rwlock_idx, 'rwlock_throughput'] / 1e6
    
    print(f"Mejor rendimiento RWLock: {best_throughput:.1f} Mops/s con {best_ratio}% lecturas")
    
    # Punto de equilibrio (donde RWLock supera a Mutex)
    positive_speedup = data[data['speedup'] > 0]
    if not positive_speedup.empty:
        min_ratio_positive = positive_speedup['ratio'].min()
        print(f"RWLock supera a Mutex a partir de {min_ratio_positive}% lecturas")
    else:
        print("RWLock no supera a Mutex en ninguna configuración")

def main():
    """Función principal"""
    # Definir rutas usando la misma estructura del script original
    script_dir = os.path.dirname(os.path.abspath(__file__))
    project_root = os.path.dirname(script_dir)
    csv_file = os.path.join(project_root, 'data', 'data_actividad3.csv')
    output_dir = os.path.join(project_root, 'results')
    
    print("=== GENERADOR DE GRÁFICAS - PRÁCTICA 3 ===")
    print(f"Buscando datos en: {csv_file}")
    
    # Cargar datos
    data = load_data(csv_file)
    
    # Mostrar vista previa de los datos
    print(f"\nVista previa de los datos:")
    print(data)
    
    # Generar gráficas
    print(f"\nGenerando gráficas...")
    plot_throughput_comparison(data, output_dir)
    plot_speedup_analysis(data, output_dir)
    
    # Mostrar estadísticas
    print_summary_stats(data)
    
    print(f"\n✅ Proceso completado. Gráficas guardadas en: {output_dir}/")

if __name__ == "__main__":
    main()