Centro Universitario de Ciencias Exactas e Ingenierías

Materia:
Programación Paralela y Concurrente

Proyecto Final:
Optimización paralela con OpenMP sobre generación de fractales y convolución 2D

Alumno:
Hiram Dalí Chávez Zamudio

Profesor:
Paredes Lopez, Angel Ignacio


1. Introducción

En este proyecto se desarrolló y evaluó una aplicación de cómputo intensivo utilizando C++ y OpenMP. El programa realiza dos tareas principales: la generación de una imagen del conjunto de Mandelbrot y la aplicación de un filtro de convolución 2D pesado sobre la imagen generada.

El objetivo principal fue analizar el impacto del paralelismo en un problema con carga computacional considerable. Para esto se comparó una versión secuencial contra una línea base paralela generada con apoyo de IA y posteriormente contra versiones optimizadas manualmente con OpenMP.

Durante el desarrollo se analizaron diferentes aspectos de programación paralela: balanceo de carga mediante schedulers, sincronización, histogramas, false sharing, vectorización, escalabilidad, Ley de Amdahl y afinidad de hilos.

El proyecto se organizó en un repositorio Git con commits progresivos, comenzando por la versión secuencial, seguido de la línea base paralela de IA y finalmente las optimizaciones manuales.


2. Especificaciones del hardware de prueba

Las pruebas se realizaron en el siguiente equipo.

-Modelo de CPU: 11th Gen Intel(R) Core(TM) i5-1135G7 @ 2.40GHz
-Arquitectura: x86_64
-Número de núcleos físicos: 4
-Número de núcleos lógicos: 8
-Threads por núcleo: 2
-Caché L1: 192 KiB (datos) / 128 KiB (instrucciones)
-Caché L2: 5 MiB
-Caché L3: 8 MiB
-Memoria RAM: 7.6 GiB

Evidencia de hardware

[hardware_lscpu.png]
Figura 1. Salida del comando lscpu utilizada para documentar modelo de CPU, núcleos físicos, núcleos lógicos y memoria caché.

[hardware_free_h.png]
Figura 2. Salida del comando free -h utilizada para documentar la memoria RAM disponible durante las pruebas.


3. Metodología general

El desarrollo del proyecto se dividió en varias etapas:

1.Generación de código secuencial base.
2.Paralelización inicial con OpenMP generada mediante IA.
3.Optimización manual de schedulers.
4.Implementación de histogramas y comparación de sincronización.
5.Análisis de false sharing.
6.Reestructuración del filtro de convolución para favorecer vectorización.
7.Benchmark de escalabilidad por número de hilos.
8.Análisis de Ley de Amdahl.
9.Prueba adicional de afinidad de hilos con variables de entorno OpenMP.

El código fue desarrollado en C++17 y compilado en Linux mediante WSL Ubuntu. Se utilizó OpenMP para la paralelización y Python con pandas/matplotlib para el análisis de resultados y generación de gráficas.


4. Prompts utilizados con IA generativa

Los prompts exactos utilizados durante el desarrollo están guardados en: report/prompts.txt

PROMPT 1 — Generación del código base secuencial

Genera un programa en C++ puramente secuencial para un proyecto de programación paralela.
El programa debe realizar dos tareas principales:

Tarea A:
Generar una imagen de alta resolución del conjunto de Mandelbrot.

Tarea B:
Aplicar un filtro de convolución 2D pesado sobre la imagen generada, preferentemente un desenfoque Gaussiano con radio configurable.

Requisitos:
- El código debe ser completamente secuencial, sin OpenMP ni hilos.
- Debe medir por separado el tiempo de generación del fractal y el tiempo del filtro de convolución.
- Debe guardar la imagen original y la imagen filtrada en formato PPM para evitar dependencias externas.
- Debe aceptar parámetros desde consola: ancho, alto, iteraciones máximas, radio del filtro y prefijo de salida.
- Debe estar escrito en C++17.
- Debe ser claro, comentado y fácil de paralelizar posteriormente con OpenMP.

PROMPT 2 — Línea base paralela generada con IA

A partir del código secuencial en C++ que genera una imagen del conjunto de Mandelbrot y posteriormente aplica un filtro Gaussiano 2D, paraleliza el programa usando OpenMP.

Requisitos:
- Mantener la misma lógica del programa secuencial.
- Paralelizar la generación del Mandelbrot usando #pragma omp parallel for.
- Paralelizar la convolución 2D usando #pragma omp parallel for.
- Medir por separado el tiempo de la Tarea A y la Tarea B.
- Permitir elegir el número de hilos mediante un argumento de consola.
- No aplicar todavía optimizaciones avanzadas como schedulers dinámicos, reducción, histogramas o afinidad.
- El resultado debe servir como línea base paralela inicial generada por IA.

PROMPT 3 — Experimentos de planificación OpenMP

Modifica el programa paralelo con OpenMP para permitir evaluar diferentes planificadores en la tarea de generación del conjunto de Mandelbrot.

Requisitos:
- Permitir seleccionar el scheduler desde línea de comandos.
- Soportar los schedulers: default, static, dynamic y guided.
- Permitir configurar el tamaño de bloque o chunk size.
- Medir de forma separada el tiempo de la Tarea A.
- Mantener la convolución paralela, pero el análisis principal debe enfocarse en Mandelbrot.
- Imprimir una línea CSV con los resultados para poder graficarlos posteriormente.

PROMPT 4 — Histograma, sincronización y false sharing

Extiende el programa OpenMP optimizado para calcular un histograma de colores sobre la imagen final.

Requisitos:
- Implementar un histograma de intensidad de 256 posiciones.
- Comparar una versión usando #pragma omp atomic.
- Comparar una versión usando #pragma omp critical.
- Comparar una versión usando histogramas locales por hilo.
- Agregar una prueba que permita observar posible false sharing usando arreglos compartidos por hilo.
- Agregar una versión con padding para reducir false sharing.
- Medir el tiempo de cada implementación de histograma.
- Imprimir los resultados en formato CSV.

PROMPT 5 — Vectorización / SPMD en convolución

Modifica el filtro de convolución 2D del programa OpenMP para mejorar la vectorización del bucle más interno.

Requisitos:
- Mantener la paralelización OpenMP en el ciclo externo.
- Reestructurar la convolución para que los píxeles interiores eviten el uso de clamp dentro del bucle más interno.
- Agregar #pragma omp simd con reduction para los acumuladores RGB.
- Mantener un caso especial para los bordes de la imagen.
- Compilar con banderas de optimización y reporte de vectorización.
- Guardar evidencia de que el compilador vectorizó al menos un bucle relevante.

PROMPT 6 — Afinidad de hilos OpenMP

Extiende la metodología experimental del proyecto para evaluar el efecto de la afinidad de hilos en OpenMP.

Requisitos:
- Usar las variables de entorno OMP_PROC_BIND y OMP_PLACES.
- Comparar ejecución sin afinidad explícita contra configuraciones con afinidad.
- Probar OMP_PROC_BIND=true, close y spread.
- Probar OMP_PLACES=cores y threads.
- Usar la mejor configuración previa de hilos, scheduler y chunk size.
- Guardar los resultados en CSV.
- Generar una gráfica comparativa.
- Documentar si la afinidad mejoró o no el rendimiento.


5. Código base secuencial

La primera versión implementada fue una versión completamente secuencial. Esta versión no utiliza OpenMP ni hilos. Su propósito fue establecer una línea base para comparar el rendimiento de las versiones paralelas.

Archivo: src/sequential.cpp

La versión secuencial realiza las siguientes tareas:

1.Genera una imagen del conjunto de Mandelbrot.
2.Aplica un filtro de convolución 2D tipo desenfoque Gaussiano.
3.Mide por separado el tiempo de generación del fractal y el tiempo de convolución.
4.Guarda las imágenes generadas en formato PPM.

El uso de PPM permite guardar imágenes sin depender de librerías externas.

Comando de compilación
g++ -O2 -std=c++17 src/sequential.cpp -o sequential

Ejecución de prueba
./sequential 1920 1080 500 3 images/hd

Resultados de la versión secuencial

Prueba pequeña: 512x512
Mandelbrot:   0.0596598 s
Convolución:  0.0142816 s
Guardado:     0.0425087 s
Total:        0.11645 s

Prueba HD: 1920x1080
Mandelbrot:   0.763828 s
Convolución:  0.208698 s
Guardado:     0.258964 s
Total:        1.23149 s

[sequential_hd_run.png]
Figura 3. Ejecución de la versión secuencial con resolución 1920x1080.

[sequential_output_files.png]
Figura 4. Archivos PPM generados por la versión secuencial.


6. Línea base paralela generada con IA

La segunda versión del proyecto fue la línea base paralela generada con apoyo de IA. Esta versión mantiene la lógica del programa secuencial, pero agrega OpenMP para paralelizar los ciclos externos de Mandelbrot y convolución.

Archivo: src/ai_baseline_openmp.cpp

Esta versión utiliza: #pragma omp parallel for 
en la generación del Mandelbrot y en el filtro de convolución.

Comando de compilación
g++ -O2 -std=c++17 -fopenmp src/ai_baseline_openmp.cpp -o ai_baseline_openmp

Resultados

512x512 con 4 hilos
Mandelbrot:   0.0294868 s
Convolución:  0.00433927 s
Guardado:     0.0465232 s
Total:        0.0803492 s

1920x1080 con 4 hilos
Mandelbrot:   0.362765 s
Convolución:  0.0794835 s
Guardado:     0.233883 s
Total:        0.676131 s

1920x1080 con 8 hilos
Mandelbrot:   0.243162 s
Convolución:  0.0553961 s
Guardado:     0.255431 s
Total:        0.553989 s

[openmp_baseline_4threads.png]
Figura 5. Ejecución de la línea base paralela OpenMP con 4 hilos.

[openmp_baseline_8threads.png]
Figura 6. Ejecución de la línea base paralela OpenMP con 8 hilos.

Análisis de la línea base IA

La línea base paralela mostró una mejora clara respecto al código secuencial. Sin embargo, esta versión todavía presenta oportunidades de optimización porque utiliza una paralelización directa. No considera todavía el balanceo irregular de carga del conjunto de Mandelbrot, no implementa histogramas optimizados, no analiza false sharing ni fuerza vectorización en la convolución.

Por esta razón, la versión paralela generada por IA fue tomada como punto de partida, pero no como versión final.


7. Balanceo de carga con schedulers OpenMP

La Tarea A, generación del conjunto de Mandelbrot, presenta carga irregular. Algunos píxeles escapan rápidamente del conjunto, mientras que otros requieren muchas iteraciones. Por lo tanto, diferentes filas o regiones de la imagen pueden tener costos de cómputo distintos.

Para analizar el balanceo de carga se evaluaron los siguientes schedulers:
default
static
dynamic
guided

Para static, dynamic y guided se probaron los siguientes tamaños de bloque: 1, 2, 4, 8, 16, 32, 64

Cada configuración se ejecutó tres veces.

Archivo de resultados: results/csv/scheduler_taskA.csv

Scheduler	Chunk Size	Avg Total Time (s)
default		0		0.626
static		1		0.456
		2		0.486
		4		0.486
		8		0.452
		16		0.466
		32		0.484
		64		0.499
dynamic		1		0.453
		2		0.472
		4		0.444
		8		0.488
		16		0.477
		32		0.478
		64		0.468
guided		1		0.509
		2		0.512
		4		0.469
		8		0.528
		16		0.489
		32		0.497
		64		0.498

Mejor configuración encontrada
Scheduler: dynamic
Chunk size: 1
Average Mandelbrot time: 0.122679 s
Minimum Mandelbrot time: 0.114762 s
Average total time: 0.453621 s

Comparación contra scheduler default
Default avg Mandelbrot time: 0.240590 s
Dynamic chunk 1 avg Mandelbrot time: 0.122679 s

Mejora aproximada: 0.240590 / 0.122679 = 1.96x

Esto significa que dynamic con chunk size 1 fue casi dos veces más rápido que el scheduler por defecto para la generación de Mandelbrot.

[scheduler_best_config.png]
Figura 7. Comparación de schedulers OpenMP y selección de la mejor configuración para la Tarea A.

Interpretación

El scheduler dynamic con chunk size 1 obtuvo el mejor resultado porque permitió redistribuir el trabajo entre hilos de forma más flexible. Cuando un hilo terminaba un bloque, podía tomar otro bloque pendiente. Esto redujo el desbalance causado por la naturaleza irregular del conjunto de Mandelbrot.

El scheduler default fue considerablemente más lento en esta prueba, lo que sugiere que la distribución inicial del trabajo no fue óptima para esta carga.


8. Histograma de colores y sincronización

Después de aplicar el filtro de convolución sobre la imagen final, se agregó una funcionalidad para calcular un histograma de intensidad. La intensidad de cada píxel se calculó a partir de sus canales RGB mediante una aproximación de luminancia.

Se compararon tres implementaciones:

Histograma con #pragma omp atomic.
Histograma con #pragma omp critical.
Histograma local por hilo.

Archivo de resultados: results/csv/histogram_false_sharing.csv

threads	atomic_time	critical_time	local_time	false_sharing_time	padded_time
8	0.0281169	0.235629	0.00278682	0.179172		0.147216

Resultados
Histograma atomic:   0.0281169 s
Histograma critical: 0.235629 s
Histograma local:    0.00278682 s

Todos los métodos generaron el mismo total:

2073600 píxeles = 1920 × 1080

[histogram_false_sharing_results.png]
Figura 8. Resultados de histograma con atomic, critical y variables locales por hilo.

Análisis

La implementación con histogramas locales fue la más rápida. Esto se debe a que cada hilo utiliza su propio arreglo privado para contar intensidades, evitando que todos los hilos compitan constantemente por actualizar el mismo histograma global.

Comparaciones:

Local vs atomic:   0.0281169 / 0.00278682 ≈ 10.09x más rápido
Local vs critical: 0.235629 / 0.00278682 ≈ 84.55x más rápido

La versión con critical fue la más lenta porque serializa completamente la actualización del histograma. Aunque atomic es más ligero que critical, sigue teniendo costo de sincronización en cada actualización. La versión local minimiza este costo y solo combina los resultados al final.


9. False sharing

Además del histograma, se implementó una prueba artificial para observar false sharing. En la primera versión, cada hilo actualiza un contador propio dentro de un arreglo compartido. Aunque cada hilo modifica una posición distinta, los contadores están almacenados de manera contigua en memoria, por lo que pueden compartir la misma línea de caché.

Después se implementó una versión con padding usando: alignas(64)
Esto busca separar cada contador en una línea de caché distinta.

Resultados
Sin padding: 0.179172 s
Con padding: 0.147216 s

Mejora aproximada: (0.179172 - 0.147216) / 0.179172 × 100 ≈ 17.84%

Interpretación

La versión con padding fue más rápida que la versión sin padding. Esto sugiere que sí existió false sharing en la versión sin padding. Al alinear cada contador a 64 bytes, se redujo la probabilidad de que varios hilos modificaran variables ubicadas en la misma línea de caché.

Esto demuestra que en programación paralela no solo importa dividir el trabajo, sino también considerar cómo los datos están organizados en memoria.


10. Vectorización / estructura SPMD en convolución

El filtro de convolución fue modificado para favorecer la vectorización. La versión original utilizaba std::clamp dentro del bucle más interno para manejar bordes, lo cual dificulta que el compilador vectorice el código.

Para mejorar esta parte se aplicaron los siguientes cambios:

1.Separación de canales RGB en arreglos independientes.
2.Procesamiento especial para bordes.
3.Eliminación de clamp dentro del bucle más interno para píxeles interiores.
4.Uso de #pragma omp simd.
5.Uso de reducción sobre acumuladores RGB.

Fragmento conceptual:
#pragma omp simd reduction(+:acc_r, acc_g, acc_b)
for (int k = 0; k < kernel_size; ++k) {
    double weight = kernel_ptr[k];

    acc_r += weight * red_ptr[k];
    acc_g += weight * green_ptr[k];
    acc_b += weight * blue_ptr[k];
}

Comando de compilación con reporte de vectorización
g++ -O3 -march=native -std=c++17 -fopenmp \
    -fopt-info-vec-optimized=results/logs/vectorization_optimized.log \
    src/optimized_openmp.cpp \
    -o optimized_openmp_vec

Evidencia del compilador

Archivo: results/logs/vectorization_optimized.log

src/optimized_openmp.cpp:263:45: optimized: loop vectorized using 32 byte vectors
src/optimized_openmp.cpp:263:45: optimized: loop vectorized using 16 byte vectors
src/optimized_openmp.cpp:303:29: optimized: loop vectorized using 32 byte vectors
src/optimized_openmp.cpp:436:27: optimized: loop vectorized using 32 byte vectors

[vectorization_report.png]
Figura 9. Reporte de GCC confirmando la vectorización de bucles relevantes.

Interpretación

El reporte del compilador muestra líneas con el mensaje optimized: loop vectorized using 32 byte vectors, lo cual confirma que el compilador logró vectorizar bucles del programa. Esto valida que la reestructuración del filtro de convolución ayudó a generar código más adecuado para SIMD.

11. Escalabilidad: tiempo de ejecución vs número de hilos

Para evaluar la escalabilidad del programa se ejecutó la versión optimizada desde 1 hilo hasta el doble del número de núcleos lógicos detectados por el sistema.

Configuración usada:
Scheduler: dynamic
Chunk size: 1

Archivos generados:
results/csv/thread_scaling.csv
results/csv/thread_scaling_summary.csv
results/graphs/time_vs_threads.png

[time_vs_threads.png]
Figura 10. Tiempo promedio de ejecución contra número de hilos.

Resultado principal
Mejor tiempo promedio total: 0.403449 s
Número de hilos: 10

Interpretación

La gráfica muestra que el tiempo de ejecución disminuye conforme aumenta el número de hilos hasta cierto punto. Sin embargo, después de alcanzar el mejor resultado, agregar más hilos ya no reduce el tiempo total y puede incluso empeorarlo.

Esto ocurre porque el paralelismo tiene costos asociados, como creación y planificación de hilos, competencia por memoria, presión sobre la caché y overhead del sistema operativo.


12. Speedup vs número de hilos

El speedup se calculó con la fórmula: Speedup = T1 / Tp

donde:
T1 = tiempo promedio con 1 hilo
Tp = tiempo promedio con p hilos

Archivo generado: results/graphs/speedup_vs_threads.png

[speedup_vs_threads.png]
Figura 11. Speedup medido contra número de hilos, comparado con speedup ideal.

Resultado principal
Mejor speedup medido: 2.722424x
Número de hilos: 10

Interpretación

El speedup aumentó al incrementar el número de hilos, pero no de forma lineal. La línea ideal representa el caso perfecto, donde duplicar los hilos duplicaría el rendimiento. En la práctica, esto no ocurre porque parte del programa permanece serial y porque existen costos de coordinación y memoria.


13. Ley de Amdahl y punto de degradación

Para analizar el límite de aceleración se aplicó la Ley de Amdahl.

Archivo de análisis: results/csv/amdahl_analysis.txt

Amdahl Analysis
================
Base time with 1 thread: 1.098360 s
Best measured speedup: 2.722424x
Best thread count: 10
Best average total time: 0.403449 s
First degradation point after best result:
Threads: 11
Average total time: 0.429213 s
Speedup: 2.559011x
Estimated Amdahl parameters:
Estimated parallel fraction P: 0.702978
Estimated serial fraction 1-P: 0.297022
Theoretical Amdahl speedup limit: 3.366754x
Interpretation:
The measured speedup does not grow linearly because part of the program remains serial and because parallel execution introduces overhead. After the best thread count, additional threads increase scheduling, memory, synchronization, and operating-system overhead, so performance stops improving and may degrade.

Gráfica: results/graphs/amdahl_analysis.png

[amdahl_analysis.png]
Figura 12. Speedup medido comparado contra la curva estimada por la Ley de Amdahl.

Resultados principales
Base time with 1 thread: 1.098360 s
Best speedup: 2.722424x at 10 threads
Best average total time: 0.403449 s
First degradation point: 11 threads
Time at degradation point: 0.429213 s
Speedup at degradation point: 2.559011x
Estimated parallel fraction: 0.702978
Estimated serial fraction: 0.297022
Estimated Amdahl speedup limit: 3.366754x

Interpretación

El mejor speedup se obtuvo con 10 hilos. A partir de 11 hilos el rendimiento comenzó a degradarse, ya que el tiempo promedio aumentó y el speedup disminuyó.

La fracción paralelizable estimada fue aproximadamente 70.30%, mientras que la fracción serial fue aproximadamente 29.70%. De acuerdo con la Ley de Amdahl, esto limita el speedup teórico máximo a aproximadamente 3.37x, incluso si se agregaran más hilos.

Esto explica por qué el programa no logra una aceleración lineal perfecta.


14. Afinidad de hilos OpenMP

Como experimento adicional, se evaluó el uso de afinidad de hilos con:
OMP_PROC_BIND
OMP_PLACES

Configuración base:
Threads: 10
Scheduler: dynamic
Chunk size: 1

Archivos:
results/csv/affinity_results.csv
results/csv/affinity_summary.csv
results/graphs/affinity_comparison.png

Affinity Mode		OMP Proc Bind	OMP Places	Avg Total Time (s)	Min Total Time (s)	Avg Mandelbrot Time (s)	Avg Blur Time (s)
bind_spread_cores	spread		cores		0.3891		0.3703		0.1141		0.0600
bind_spread_threads	spread		threads		0.3927		0.3614		0.1186		0.0615
bind_close_cores	close		cores		0.3964		0.3754		0.1163		0.0587
bind_close_threads	close		threads		0.4068		0.3608		0.1307		0.0645
default			unset		unset		0.4099		0.3949		0.1114		0.0582
bind_true_cores		true		cores		0.4199		0.3948		0.1150		0.0620

[affinity_comparison.png]
Figura 13. Comparación de tiempo promedio total usando diferentes configuraciones de afinidad OpenMP.

[affinity_environment.png]
Figura 14. Verificación de variables de entorno OpenMP con OMP_DISPLAY_ENV.

Resultados principales
Best affinity configuration:
OMP_PROC_BIND=spread
OMP_PLACES=cores

Default average total time: 0.409887 s
Best average total time:    0.389068 s
Improvement vs default:     5.08%

Interpretación

La mejor configuración fue OMP_PROC_BIND=spread con OMP_PLACES=cores. Esta configuración distribuye los hilos entre núcleos, lo cual puede reducir migración de hilos y mejorar el uso de caché.

La mejora observada fue de aproximadamente 5.08%. Aunque no es una mejora enorme, sí indica que la afinidad puede influir en el rendimiento. En un entorno como WSL, estos resultados deben interpretarse empíricamente porque la administración real de núcleos también depende del sistema operativo anfitrión.


15. Historial de Git y control de versiones

El repositorio mantiene una evolución clara del proyecto. El historial inició con el código secuencial, luego se agregó la línea base paralela generada con IA y posteriormente se agregaron optimizaciones manuales.

Comando usado para verificar: git log --oneline

[git_history_step1.png - git_history_step8.png]
Figura 15. Historial de commits del proyecto.

Interpretación

Este historial cumple con el requisito de comenzar con la versión secuencial, continuar con la línea base paralela de IA y después agregar optimizaciones manuales de OpenMP.


16. Archivos principales del proyecto

Los archivos más importantes del repositorio son:
src/sequential.cpp
src/ai_baseline_openmp.cpp
src/optimized_openmp.cpp

scripts/benchmark.sh
scripts/benchmark_threads.sh
scripts/plot_results.py
scripts/amdahl_analysis.py
scripts/benchmark_affinity.sh
scripts/analyze_affinity.py
scripts/build_vectorization.sh

results/csv/scheduler_taskA.csv
results/csv/histogram_false_sharing.csv
results/csv/thread_scaling.csv
results/csv/thread_scaling_summary.csv
results/csv/amdahl_analysis.txt
results/csv/affinity_results.csv
results/csv/affinity_summary.csv

results/graphs/time_vs_threads.png
results/graphs/speedup_vs_threads.png
results/graphs/amdahl_analysis.png
results/graphs/affinity_comparison.png

report/prompts.txt
report/methodology_notes.txt
report/hardware_info.txt


17. Conclusiones

En este proyecto se implementó una aplicación de cómputo intensivo compuesta por la generación del conjunto de Mandelbrot y la aplicación de un filtro de convolución 2D. La versión secuencial permitió establecer una línea base de rendimiento.

La línea base paralela con OpenMP mostró una mejora clara frente a la versión secuencial. Sin embargo, al aplicar optimizaciones manuales se observaron mejoras adicionales. El análisis de schedulers mostró que dynamic con chunk size 1 fue la mejor configuración para la generación del Mandelbrot, logrando casi 1.96x de mejora frente al scheduler por defecto.

En la sección de sincronización, el histograma local fue la implementación más eficiente, superando ampliamente a las versiones con atomic y critical. Además, la prueba de false sharing mostró que el uso de padding mejoró el rendimiento aproximadamente 17.84%, lo cual sugiere que la organización de datos en memoria puede afectar significativamente el rendimiento paralelo.

La reestructuración del filtro de convolución permitió obtener evidencia de vectorización por parte del compilador. Esto confirma que la estructura de los bucles y la disposición de los datos son factores importantes para aprovechar instrucciones SIMD.

Las pruebas de escalabilidad mostraron que el mejor rendimiento se obtuvo con 10 hilos, alcanzando un speedup máximo de 2.722424x. A partir de 11 hilos se observó degradación del rendimiento. El análisis con la Ley de Amdahl estimó una fracción paralelizable de aproximadamente 70.30% y un límite teórico de aceleración de 3.366754x.

Finalmente, la prueba de afinidad de hilos mostró una mejora de 5.08% usando OMP_PROC_BIND=spread y OMP_PLACES=cores, lo cual indica que la asignación de hilos a núcleos puede influir en el rendimiento, aunque el impacto depende del hardware y del entorno de ejecución.

En conclusión, el proyecto permitió comprobar de forma práctica que la programación paralela no se limita a agregar directivas OpenMP. Para obtener buenos resultados es necesario analizar balanceo de carga, sincronización, memoria caché, vectorización, afinidad y límites teóricos de escalabilidad.


18. Anexos
Anexo A — Prompts utilizados
[report/prompts.txt]

Anexo B — Información de hardware
[report/hardware_info.txt]

Anexo C — Fragmentos de código relevantes
-Scheduler dinámico
#pragma omp parallel for schedule(dynamic, chunk_size)

-Histograma atomic
#pragma omp atomic
hist[bin]++;

-Histograma critical
#pragma omp critical
{
    hist[bin]++;

-Histograma local
std::vector<std::vector<long long>> local_hists(
    num_threads,
    std::vector<long long>(256, 0)
);

-Padding para false sharing
struct alignas(64) PaddedThreadCounter {
    volatile long long value;
    char padding[64 - sizeof(long long)];
};

-SIMD en convolución
#pragma omp simd reduction(+:acc_r, acc_g, acc_b)

