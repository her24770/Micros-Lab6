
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
    """Gráfica principal de comparación de throughput"""
    plt.figure(figsize=(12, 8))
    
    # Convertir throughput de ops/s a Mops/s para mejor legibilidad
    hilos = data['hilos']
    naive_mops = data['naive_throughput'] / 1e6
    mutex_mops = data['mutex_throughput'] / 1e6  
    atomic_mops = data['atomic_throughput'] / 1e6
    
    # Crear gráfica con líneas y marcadores
    plt.plot(hilos, naive_mops, 'ro-', linewidth=2, markersize=8, label='Naive (Race Conditions)')
    plt.plot(hilos, mutex_mops, 'bs-', linewidth=2, markersize=8, label='Mutex')
    plt.plot(hilos, atomic_mops, 'g^-', linewidth=2, markersize=8, label='Atomic')
    
    plt.xlabel('Número de Hilos', fontsize=12)
    plt.ylabel('Throughput (Millones de ops/segundo)', fontsize=12)
    plt.title('Comparación de Rendimiento: Throughput vs Número de Hilos', fontsize=14, fontweight='bold')
    plt.legend(fontsize=11)
    plt.grid(True, alpha=0.3)
    plt.yscale('log')
    plt.xscale('log', base=2)
    
    # Configurar ticks del eje X
    plt.xticks(hilos, hilos)
    
    # Añadir anotaciones para valores máximos
    max_naive_idx = naive_mops.idxmax()
    max_atomic_idx = atomic_mops.idxmax()
    
    plt.annotate(f'Pico Naive: {naive_mops.iloc[max_naive_idx]:.0f} Mops/s', 
                xy=(hilos.iloc[max_naive_idx], naive_mops.iloc[max_naive_idx]),
                xytext=(10, 10), textcoords='offset points',
                bbox=dict(boxstyle='round,pad=0.3', facecolor='red', alpha=0.7),
                arrowprops=dict(arrowstyle='->', connectionstyle='arc3,rad=0'))
    
    plt.tight_layout()
    os.makedirs(output_dir, exist_ok=True)
    plt.savefig(f'{output_dir}/actividad1_throughput_comparison.png', dpi=300, bbox_inches='tight')
    plt.show()
    print(f"Gráfica guardada: {output_dir}/throughput_comparison.png")

def plot_speedup_analysis(data, output_dir="results"):
    """Gráfica de speedup relativo usando mutex como baseline"""
    plt.figure(figsize=(12, 8))
    
    hilos = data['hilos']
    speedup_naive = data['naive_throughput'] / data['mutex_throughput']
    speedup_atomic = data['atomic_throughput'] / data['mutex_throughput']
    baseline = np.ones(len(hilos))  # Mutex baseline = 1x
    
    plt.plot(hilos, speedup_naive, 'ro-', linewidth=2, markersize=8, label='Naive vs Mutex')
    plt.plot(hilos, speedup_atomic, 'g^-', linewidth=2, markersize=8, label='Atomic vs Mutex') 
    plt.plot(hilos, baseline, 'bs--', linewidth=2, markersize=8, label='Mutex (Baseline)')
    
    plt.xlabel('Número de Hilos', fontsize=12)
    plt.ylabel('Speedup (veces más rápido que Mutex)', fontsize=12)
    plt.title('Análisis de Speedup Relativo vs Mutex', fontsize=14, fontweight='bold')
    plt.legend(fontsize=11)
    plt.grid(True, alpha=0.3)
    plt.xscale('log', base=2)
    plt.xticks(hilos, hilos)
    
    # Línea horizontal en y=1 para referencia
    plt.axhline(y=1, color='black', linestyle=':', alpha=0.5, label='Paridad con Mutex')
    
    plt.tight_layout()
    plt.savefig(f'{output_dir}/actividad1_speedup_analysis.png', dpi=300, bbox_inches='tight')
    plt.show()
    print(f"Gráfica guardada: {output_dir}/speedup_analysis.png")

def plot_scalability_analysis(data, output_dir="results"):
    """Análisis de escalabilidad ideal vs real"""
    plt.figure(figsize=(12, 8))
    
    hilos = data['hilos']
    
    # Calcular escalabilidad relativa (normalizada al valor con 1 hilo)
    naive_scale = data['naive_throughput'] / data['naive_throughput'].iloc[0]
    mutex_scale = data['mutex_throughput'] / data['mutex_throughput'].iloc[0]
    atomic_scale = data['atomic_throughput'] / data['atomic_throughput'].iloc[0]
    
    # Escalabilidad ideal (lineal)
    ideal_scale = hilos / hilos.iloc[0]
    
    plt.plot(hilos, ideal_scale, 'k--', linewidth=2, label='Escalabilidad Ideal (Lineal)')
    plt.plot(hilos, naive_scale, 'ro-', linewidth=2, markersize=8, label='Naive')
    plt.plot(hilos, mutex_scale, 'bs-', linewidth=2, markersize=8, label='Mutex')
    plt.plot(hilos, atomic_scale, 'g^-', linewidth=2, markersize=8, label='Atomic')
    
    plt.xlabel('Número de Hilos', fontsize=12)
    plt.ylabel('Escalabilidad (relativa a 1 hilo)', fontsize=12)
    plt.title('Análisis de Escalabilidad: Real vs Ideal', fontsize=14, fontweight='bold')
    plt.legend(fontsize=11)
    plt.grid(True, alpha=0.3)
    plt.xscale('log', base=2)
    plt.yscale('log', base=2)
    plt.xticks(hilos, hilos)
    
    plt.tight_layout()
    plt.savefig(f'{output_dir}/actividad1_scalability_analysis.png', dpi=300, bbox_inches='tight')
    plt.show()
    print(f"Gráfica guardada: {output_dir}/scalability_analysis.png")

def print_summary_stats(data):
    """Imprime estadísticas resumidas"""
    print("\n" + "="*60)
    print("ANÁLISIS ESTADÍSTICO")
    print("="*60)
    
    # Throughput máximo por versión
    max_naive = data['naive_throughput'].max()
    max_mutex = data['mutex_throughput'].max()
    max_atomic = data['atomic_throughput'].max()
    
    print(f"Throughput máximo:")
    print(f"  Naive:  {max_naive/1e6:.0f} Mops/s (con {data.loc[data['naive_throughput'].idxmax(), 'hilos']} hilos)")
    print(f"  Mutex:  {max_mutex/1e6:.0f} Mops/s (con {data.loc[data['mutex_throughput'].idxmax(), 'hilos']} hilos)")
    print(f"  Atomic: {max_atomic/1e6:.0f} Mops/s (con {data.loc[data['atomic_throughput'].idxmax(), 'hilos']} hilos)")
    
    # Speedup máximo
    speedup_data = data.copy()
    speedup_data['speedup_naive'] = data['naive_throughput'] / data['mutex_throughput']
    speedup_data['speedup_atomic'] = data['atomic_throughput'] / data['mutex_throughput']
    
    max_speedup_naive = speedup_data['speedup_naive'].max()
    max_speedup_atomic = speedup_data['speedup_atomic'].max()
    
    print(f"\nSpeedup máximo vs Mutex:")
    print(f"  Naive:  {max_speedup_naive:.1f}x")
    print(f"  Atomic: {max_speedup_atomic:.1f}x")
    
    # Eficiencia con muchos hilos (64 hilos)
    if 64 in data['hilos'].values:
        idx_64 = data[data['hilos'] == 64].index[0]
        print(f"\nRendimiento con 64 hilos:")
        print(f"  Naive:  {data.loc[idx_64, 'naive_throughput']/1e6:.0f} Mops/s")
        print(f"  Mutex:  {data.loc[idx_64, 'mutex_throughput']/1e6:.0f} Mops/s") 
        print(f"  Atomic: {data.loc[idx_64, 'atomic_throughput']/1e6:.0f} Mops/s")

def main():
    """Función principal"""
    # Definir rutas
    script_dir = os.path.dirname(os.path.abspath(__file__))
    project_root = os.path.dirname(script_dir)
    csv_file = os.path.join(project_root, 'data', 'data_actividad1.csv')
    output_dir = os.path.join(project_root, 'results')
    
    print("=== GENERADOR DE GRÁFICAS - PRÁCTICA 1 ===")
    print(f"Buscando datos en: {csv_file}")
    
    # Cargar datos
    data = load_data(csv_file)
    
    # Mostrar vista previa de los datos
    print(f"\nVista previa de los datos:")
    print(data.head())
    
    # Generar todas las gráficas
    print(f"\nGenerando gráficas...")
    plot_throughput_comparison(data, output_dir)
    plot_speedup_analysis(data, output_dir)  
    plot_scalability_analysis(data, output_dir)
    
    # Mostrar estadísticas
    print_summary_stats(data)
    
    print(f"\n✅ Proceso completado. Gráficas guardadas en: {output_dir}/")

if __name__ == "__main__":
    main()