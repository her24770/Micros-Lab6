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

def plot_pipeline_throughput(data, output_dir="results"):
    """Gráfica de barras del throughput del pipeline por configuración"""
    plt.figure(figsize=(12, 8))
    
    # Crear etiquetas de configuración
    config_labels = []
    throughput_mops = []
    
    for _, row in data.iterrows():
        ticks = int(row['ticks'])
        batch_size = int(row['batch_size'])
        throughput = row['throughput']
        
        config_labels.append(f"{ticks}x{batch_size}")
        throughput_mops.append(throughput / 1e6)  # Convertir a millones
    
    # Colores diferentes para cada barra
    colors = ['#2E86AB', '#A23B72', '#F18F01', '#C73E1D']
    
    # Crear gráfica de barras
    bars = plt.bar(range(len(config_labels)), throughput_mops, 
                   color=colors[:len(config_labels)], 
                   alpha=0.8, edgecolor='black', linewidth=1.2)
    
    # Configurar ejes
    plt.xlabel('Configuraciones (Ticks x Batch Size)', fontsize=12, fontweight='bold')
    plt.ylabel('Throughput (Millones de ops/segundo)', fontsize=12, fontweight='bold')
    plt.title('Throughput Pipeline - Diferentes Configuraciones', fontsize=14, fontweight='bold')
    
    # Configurar etiquetas del eje X
    plt.xticks(range(len(config_labels)), config_labels, fontsize=11)
    
    # Añadir valores sobre las barras
    for i, bar in enumerate(bars):
        height = bar.get_height()
        plt.text(bar.get_x() + bar.get_width()/2., height + height*0.01,
                f'{height:.2f}M', ha='center', va='bottom', 
                fontsize=11, fontweight='bold')
    
    # Configurar grilla
    plt.grid(True, axis='y', alpha=0.3, linestyle='--')
    
    # Ajustar límites del eje Y para mejor visualización
    max_val = max(throughput_mops)
    plt.ylim(0, max_val * 1.15)
    
    # Mejorar el diseño
    plt.tight_layout()
    
    # Crear directorio de salida si no existe
    os.makedirs(output_dir, exist_ok=True)
    
    # Guardar la gráfica
    output_path = os.path.join(output_dir, 'actividad5_pipeline_4configs.png')
    plt.savefig(output_path, dpi=300, bbox_inches='tight', facecolor='white')
    plt.show()
    
    print(f"Gráfica guardada: {output_path}")

def print_pipeline_stats(data):
    """Imprime estadísticas del pipeline"""
    print("\n" + "="*50)
    print("ESTADÍSTICAS DEL PIPELINE")
    print("="*50)
    
    for i, row in data.iterrows():
        ticks = int(row['ticks'])
        batch_size = int(row['batch_size'])
        throughput = row['throughput']
        
        print(f"Configuración {ticks}x{batch_size}:")
        print(f"  Throughput: {throughput/1e6:.2f} Mops/s")
        print(f"  Total elementos: {ticks * batch_size:,}")
        print(f"  Eficiencia: {throughput/(ticks*batch_size):.2f} ops/elemento/s")
        print()
    
    # Mejor configuración
    max_idx = data['throughput'].idxmax()
    best_config = data.iloc[max_idx]
    print(f"🏆 Mejor configuración: {int(best_config['ticks'])}x{int(best_config['batch_size'])}")
    print(f"   Throughput máximo: {best_config['throughput']/1e6:.2f} Mops/s")

def main():
    """Función principal"""
    # Definir rutas basándose en la estructura del proyecto
    script_dir = os.path.dirname(os.path.abspath(__file__))
    project_root = os.path.dirname(script_dir)
    csv_file = os.path.join(project_root, 'data', 'data_actividad5.csv')
    output_dir = os.path.join(project_root, 'results')
    
    print("=== GENERADOR DE GRÁFICAS - PIPELINE PRÁCTICA 5 ===")
    print(f"Buscando datos en: {csv_file}")
    
    # Cargar datos
    data = load_data(csv_file)
    
    # Mostrar vista previa de los datos
    print(f"\nVista previa de los datos:")
    print(data.head())
    print(f"\nColumnas: {list(data.columns)}")
    
    # Verificar que tenemos las columnas correctas
    required_columns = ['ticks', 'batch_size', 'throughput']
    missing_columns = [col for col in required_columns if col not in data.columns]
    
    if missing_columns:
        print(f"Error: Faltan las columnas: {missing_columns}")
        sys.exit(1)
    
    # Generar gráfica del pipeline
    print(f"\nGenerando gráfica del pipeline...")
    plot_pipeline_throughput(data, output_dir)
    
    # Mostrar estadísticas
    print_pipeline_stats(data)
    
    print(f"\n✅ Proceso completado. Gráfica guardada en: {output_dir}/pipeline_4configs.png")

if __name__ == "__main__":
    main()