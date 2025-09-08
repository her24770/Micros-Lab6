
import pandas as pd
import matplotlib.pyplot as plt
import numpy as np
import os
import sys

def load_data(csv_file):
    """Carga los datos del archivo CSV de la versión fixed"""
    try:
        data = pd.read_csv(csv_file)
        print(f"Datos cargados exitosamente desde {csv_file}")
        print(f"Ejecuciones encontradas: {len(data)} filas")
        return data
    except FileNotFoundError:
        print(f"Error: No se encontró el archivo {csv_file}")
        sys.exit(1)
    except Exception as e:
        print(f"Error al cargar los datos: {e}")
        sys.exit(1)

def plot_fixed_performance(data, output_dir="results"):
    """Gráfica de tiempo de ejecución de la versión fixed"""
    plt.figure(figsize=(10, 6))
    
    ejecuciones = data['ejecucion']
    tiempos = data['tiempo_ms']
    
    # Crear gráfica con líneas y marcadores circulares
    plt.plot(ejecuciones, tiempos, 'go-', linewidth=2.5, markersize=8, 
             markerfacecolor='lightgreen', markeredgecolor='darkgreen', 
             markeredgewidth=2, label='Tiempo de ejecución')
    
    # Añadir valores en cada punto
    for i, (x, y) in enumerate(zip(ejecuciones, tiempos)):
        plt.annotate(f'{y:.1f} ms', 
                    xy=(x, y), 
                    xytext=(0, 15), 
                    textcoords='offset points',
                    ha='center', va='bottom',
                    fontsize=10, fontweight='bold',
                    bbox=dict(boxstyle='round,pad=0.3', 
                             facecolor='white', 
                             edgecolor='green', 
                             alpha=0.8))
    
    # Línea de tendencia para mostrar consistencia
    z = np.polyfit(ejecuciones, tiempos, 1)
    p = np.poly1d(z)
    plt.plot(ejecuciones, p(ejecuciones), 'r--', alpha=0.7, linewidth=1.5, 
             label=f'Tendencia (pendiente: {z[0]:.2f} ms/ejecución)')
    
    # Configuración de la gráfica
    plt.xlabel('Número de Ejecución', fontsize=12, fontweight='bold')
    plt.ylabel('Tiempo de Ejecución (milisegundos)', fontsize=12, fontweight='bold')
    plt.title('Consistencia - Versión Fixed (Deadlock)', fontsize=14, fontweight='bold')
    
    # Grid suave de fondo
    plt.grid(True, alpha=0.3, linestyle='-', linewidth=0.5)
    plt.grid(True, alpha=0.1, linestyle='-', linewidth=0.2, which='minor')
    
    # Configurar ejes
    plt.xlim(0.5, 5.5)
    plt.xticks(ejecuciones, [f'Ejecución {i}' for i in ejecuciones])
    
    # Añadir estadísticas básicas
    media = tiempos.mean()
    desviacion = tiempos.std()
    plt.axhline(y=media, color='blue', linestyle=':', alpha=0.7, linewidth=2, 
                label=f'Media: {media:.1f} ms (σ={desviacion:.1f})')
    
    plt.legend(fontsize=10, loc='upper right')
    plt.tight_layout()
    
    # Crear directorio de salida si no existe
    os.makedirs(output_dir, exist_ok=True)
    
    # Guardar con alta resolución
    output_path = f'{output_dir}/actividad4_fixed_performance.png'
    plt.savefig(output_path, dpi=300, bbox_inches='tight', facecolor='white', 
                edgecolor='none')
    plt.show()
    print(f"Gráfica guardada: {output_path}")
    
    return media, desviacion

def print_performance_stats(data):
    """Imprime estadísticas de rendimiento"""
    print("\n" + "="*60)
    print("ANÁLISIS DE RENDIMIENTO - VERSIÓN FIXED")
    print("="*60)
    
    tiempos = data['tiempo_ms']
    
    print(f"Estadísticas de tiempo de ejecución:")
    print(f"  Media:     {tiempos.mean():.3f} ms")
    print(f"  Mediana:   {tiempos.median():.3f} ms")
    print(f"  Mínimo:    {tiempos.min():.3f} ms")
    print(f"  Máximo:    {tiempos.max():.3f} ms")
    print(f"  Desv. Est: {tiempos.std():.3f} ms")
    print(f"  Varianza:  {tiempos.var():.3f} ms²")
    
    # Coeficiente de variación (estabilidad)
    cv = (tiempos.std() / tiempos.mean()) * 100
    print(f"  Coef. Variación: {cv:.2f}%")
    
    # Rango
    rango = tiempos.max() - tiempos.min()
    print(f"  Rango:     {rango:.3f} ms")
    
    # Interpretación de consistencia
    print(f"\nInterpretación:")
    if cv < 5:
        print(f"  ✅ Muy consistente (CV < 5%)")
    elif cv < 10:
        print(f"  ✅ Consistente (CV < 10%)")
    elif cv < 20:
        print(f"  ⚠️  Moderadamente consistente (CV < 20%)")
    else:
        print(f"  ❌ Inconsistente (CV ≥ 20%)")
    
    print(f"  La versión fixed muestra un rendimiento {'estable' if cv < 10 else 'variable'}")

def main():
    """Función principal"""
    # Definir rutas siguiendo la estructura del proyecto
    script_dir = os.path.dirname(os.path.abspath(__file__))
    project_root = os.path.dirname(script_dir)
    csv_file = os.path.join(project_root, 'data', 'data_actividad4_fixed.csv')
    output_dir = os.path.join(project_root, 'results')
    
    print("=== GENERADOR DE GRÁFICAS - PRÁCTICA 4 (DEADLOCK FIXED) ===")
    print(f"Buscando datos en: {csv_file}")
    
    # Verificar si existe el archivo CSV
    if not os.path.exists(csv_file):
        print(f"❌ Archivo no encontrado: {csv_file}")
        print(f"Creando archivo de ejemplo con los datos proporcionados...")
        
        # Crear directorio data si no existe
        os.makedirs(os.path.dirname(csv_file), exist_ok=True)
        
        # Crear CSV con los datos proporcionados
        sample_data = {
            'ejecucion': [1, 2, 3, 4, 5],
            'tiempo_ms': [203.984, 224.114, 210.18, 212.585, 208.849]
        }
        df_sample = pd.DataFrame(sample_data)
        df_sample.to_csv(csv_file, index=False)
        print(f"✅ Archivo creado: {csv_file}")
    
    # Cargar datos
    data = load_data(csv_file)
    
    # Mostrar vista previa de los datos
    print(f"\nVista previa de los datos:")
    print(data.head())
    
    # Generar gráfica
    print(f"\nGenerando gráfica...")
    media, desviacion = plot_fixed_performance(data, output_dir)
    
    # Mostrar estadísticas
    print_performance_stats(data)
    
    print(f"\n✅ Proceso completado. Gráfica guardada en: {output_dir}/fixed_performance.png")
    print(f"📊 Resumen: Media={media:.1f}ms, Desviación={desviacion:.1f}ms")

if __name__ == "__main__":
    main()