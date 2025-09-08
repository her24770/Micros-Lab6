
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

def plot_throughput_vs_buffer_size(data, output_dir="results"):
    """Gráfica principal de throughput vs tamaño de buffer"""
    # Configuración de matplotlib para mejor calidad
    plt.rcParams['figure.figsize'] = (12, 8)
    plt.rcParams['font.size'] = 12
    plt.rcParams['lines.linewidth'] = 2.5
    plt.rcParams['lines.markersize'] = 8
    
    fig, ax = plt.subplots(figsize=(12, 8))

    # Graficar línea principal
    line = ax.plot(data['buffer_size'], data['throughput'], 
                   color='#2E86AB', marker='o', linewidth=3, 
                   markersize=10, markerfacecolor='#A23B72', 
                   markeredgewidth=2, markeredgecolor='white',
                   label='Throughput', zorder=3)

    # Configurar ejes logarítmicos
    ax.set_xscale('log', base=2)
    ax.set_yscale('linear')

    # Configurar etiquetas y títulos
    ax.set_xlabel('Tamaño del buffer', fontsize=14, fontweight='bold')
    ax.set_ylabel('Throughput (elementos/segundo)', fontsize=14, fontweight='bold')
    ax.set_title('Throughput vs Buffer Size - Práctica 2', 
                 fontsize=18, fontweight='bold', pad=20)

    # Configurar grid
    ax.grid(True, alpha=0.3, linestyle='--', linewidth=1)
    ax.set_axisbelow(True)

    # Anotar valores en cada punto
    for i, row in data.iterrows():
        ax.annotate(f'{row["throughput"]:,.0f}', 
                    xy=(row['buffer_size'], row['throughput']),
                    xytext=(0, 15), textcoords='offset points',
                    ha='center', va='bottom', fontsize=10,
                    bbox=dict(boxstyle='round,pad=0.3', 
                             facecolor='white', alpha=0.8, 
                             edgecolor='gray', linewidth=0.5),
                    arrowprops=dict(arrowstyle='->', 
                                  connectionstyle='arc3,rad=0',
                                  color='gray', alpha=0.7))

    # Configurar ticks del eje X
    x_ticks = [16, 32, 64, 128, 256, 512, 1024, 2048, 4096]
    ax.set_xticks([x for x in x_ticks if x >= data['buffer_size'].min() and x <= data['buffer_size'].max()])
    ax.set_xticklabels([str(x) for x in ax.get_xticks()])

    # Formatear eje Y con separadores de miles
    ax.yaxis.set_major_formatter(plt.FuncFormatter(lambda x, p: f'{x:,.0f}'))

    # Configurar leyenda
    ax.legend(loc='lower right', frameon=True, fancybox=True, 
              shadow=True, framealpha=0.9, fontsize=12)

    # Ajustar límites para mejor visualización
    x_margin = 0.1 * (np.log2(data['buffer_size'].max()) - np.log2(data['buffer_size'].min()))
    y_margin = 0.1 * (data['throughput'].max() - data['throughput'].min())

    ax.set_xlim(data['buffer_size'].min() / (2**x_margin), 
                data['buffer_size'].max() * (2**x_margin))
    ax.set_ylim(data['throughput'].min() - y_margin, 
                data['throughput'].max() + y_margin)

    # Mejorar apariencia general
    ax.spines['top'].set_visible(False)
    ax.spines['right'].set_visible(False)
    ax.spines['left'].set_linewidth(1.5)
    ax.spines['bottom'].set_linewidth(1.5)

    # Ajustar layout
    plt.tight_layout(pad=2.0)

    # Guardar imagen en alta calidad
    os.makedirs(output_dir, exist_ok=True)
    output_path = os.path.join(output_dir, 'actividad2_throughput.png')
    plt.savefig(output_path, dpi=300, 
                bbox_inches='tight', facecolor='white', 
                edgecolor='none', format='png')
    
    plt.show()
    print(f"Gráfica guardada: {output_path}")

def print_summary_stats(data):
    """Imprime estadísticas resumidas"""
    print("\n" + "="*60)
    print("ANÁLISIS ESTADÍSTICO - PRÁCTICA 2")
    print("="*60)
    
    # Estadísticas básicas
    print(f"Throughput mínimo: {data['throughput'].min():,.0f} elementos/seg")
    print(f"Throughput máximo: {data['throughput'].max():,.0f} elementos/seg")
    print(f"Mejora total: {data['throughput'].max()/data['throughput'].min():.1f}x")
    
    # Buffer size óptimo
    max_idx = data['throughput'].idxmax()
    print(f"Buffer size óptimo: {data.loc[max_idx, 'buffer_size']} elementos")
    print(f"Throughput óptimo: {data.loc[max_idx, 'throughput']:,.0f} elementos/seg")
    
    # Análisis de eficiencia marginal
    data_sorted = data.sort_values('buffer_size')
    improvements = []
    for i in range(1, len(data_sorted)):
        prev_throughput = data_sorted.iloc[i-1]['throughput']
        curr_throughput = data_sorted.iloc[i]['throughput']
        improvement = (curr_throughput - prev_throughput) / prev_throughput * 100
        improvements.append(improvement)
        prev_size = data_sorted.iloc[i-1]['buffer_size']
        curr_size = data_sorted.iloc[i]['buffer_size']
        print(f"Mejora {prev_size} -> {curr_size}: {improvement:.1f}%")

def main():
    """Función principal"""
    # Definir rutas
    script_dir = os.path.dirname(os.path.abspath(__file__))
    project_root = os.path.dirname(script_dir)
    csv_file = os.path.join(project_root, 'data', 'data_actividad2.csv')
    output_dir = os.path.join(project_root, 'results')
    
    print("=== GENERADOR DE GRÁFICAS - PRÁCTICA 2 ===")
    print(f"Buscando datos en: {csv_file}")
    
    # Cargar datos
    data = load_data(csv_file)
    
    # Mostrar vista previa de los datos
    print(f"\nVista previa de los datos:")
    print(data.head())
    
    # Generar gráfica
    print(f"\nGenerando gráfica...")
    plot_throughput_vs_buffer_size(data, output_dir)
    
    # Mostrar estadísticas
    print_summary_stats(data)
    
    print(f"\n✅ Proceso completado. Gráfica guardada en: {output_dir}/")

if __name__ == "__main__":
    main()