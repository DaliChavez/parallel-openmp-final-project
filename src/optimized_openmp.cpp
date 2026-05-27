#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <omp.h>
#include <string>
#include <vector>

// ============================================================
// Proyecto Final - Programación Paralela y Concurrente
// Versión 3: OpenMP Optimizado - Experimentos de Scheduler
//
// Objetivo de esta versión:
// Comparar el rendimiento de la Tarea A, generación del
// conjunto de Mandelbrot, usando diferentes planificadores:
//
// - default
// - static
// - dynamic
// - guided
//
// También permite configurar el chunk size desde consola.
// ============================================================

struct Pixel {
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

using Image = std::vector<Pixel>;

struct Config {
    int width = 1920;
    int height = 1080;
    int max_iter = 500;
    int blur_radius = 3;
    int num_threads = 4;
    std::string scheduler = "default";
    int chunk_size = 0;
    std::string output_prefix = "output_optimized";
    bool run_extra_tests = false;
};

Pixel color_from_iterations(int iter, int max_iter) {
    if (iter >= max_iter) {
        return Pixel{0, 0, 0};
    }

    double t = static_cast<double>(iter) / max_iter;

    uint8_t r = static_cast<uint8_t>(9 * (1 - t) * t * t * t * 255);
    uint8_t g = static_cast<uint8_t>(15 * (1 - t) * (1 - t) * t * t * 255);
    uint8_t b = static_cast<uint8_t>(8.5 * (1 - t) * (1 - t) * (1 - t) * t * 255);

    return Pixel{r, g, b};
}

void compute_mandelbrot_row(
    Image& image,
    int y,
    int width,
    int height,
    int max_iter
) {
    const double min_real = -2.0;
    const double max_real = 1.0;
    const double min_imag = -1.2;
    const double max_imag = 1.2;

    double c_imag = min_imag + (max_imag - min_imag) * y / (height - 1);

    for (int x = 0; x < width; ++x) {
        double c_real = min_real + (max_real - min_real) * x / (width - 1);

        double z_real = 0.0;
        double z_imag = 0.0;

        int iter = 0;

        while (z_real * z_real + z_imag * z_imag <= 4.0 && iter < max_iter) {
            double z_real_temp = z_real * z_real - z_imag * z_imag + c_real;
            z_imag = 2.0 * z_real * z_imag + c_imag;
            z_real = z_real_temp;
            ++iter;
        }

        image[y * width + x] = color_from_iterations(iter, max_iter);
    }
}

// ------------------------------------------------------------
// Tarea A con selección de scheduler.
//
// Nota:
// En Mandelbrot no todos los píxeles tienen el mismo costo.
// Algunas zonas escapan rápido y otras requieren muchas
// iteraciones. Por eso el scheduler puede afectar el balanceo
// de carga entre hilos.
// ------------------------------------------------------------
Image generate_mandelbrot_scheduled(
    int width,
    int height,
    int max_iter,
    const std::string& scheduler,
    int chunk_size
) {
    Image image(width * height);

    if (scheduler == "default") {
        #pragma omp parallel for
        for (int y = 0; y < height; ++y) {
            compute_mandelbrot_row(image, y, width, height, max_iter);
        }
    }
    else if (scheduler == "static") {
        if (chunk_size > 0) {
            #pragma omp parallel for schedule(static, chunk_size)
            for (int y = 0; y < height; ++y) {
                compute_mandelbrot_row(image, y, width, height, max_iter);
            }
        } else {
            #pragma omp parallel for schedule(static)
            for (int y = 0; y < height; ++y) {
                compute_mandelbrot_row(image, y, width, height, max_iter);
            }
        }
    }
    else if (scheduler == "dynamic") {
        if (chunk_size <= 0) {
            chunk_size = 1;
        }

        #pragma omp parallel for schedule(dynamic, chunk_size)
        for (int y = 0; y < height; ++y) {
            compute_mandelbrot_row(image, y, width, height, max_iter);
        }
    }
    else if (scheduler == "guided") {
        if (chunk_size <= 0) {
            chunk_size = 1;
        }

        #pragma omp parallel for schedule(guided, chunk_size)
        for (int y = 0; y < height; ++y) {
            compute_mandelbrot_row(image, y, width, height, max_iter);
        }
    }
    else {
        throw std::runtime_error(
            "Scheduler invalido. Usa: default, static, dynamic o guided."
        );
    }

    return image;
}

std::vector<double> create_gaussian_kernel(int radius) {
    int size = 2 * radius + 1;
    std::vector<double> kernel(size * size);

    double sigma = std::max(1.0, radius / 2.0);
    double two_sigma_sq = 2.0 * sigma * sigma;
    double sum = 0.0;

    for (int ky = -radius; ky <= radius; ++ky) {
        for (int kx = -radius; kx <= radius; ++kx) {
            double distance_sq = static_cast<double>(kx * kx + ky * ky);
            double value = std::exp(-distance_sq / two_sigma_sq);

            int index = (ky + radius) * size + (kx + radius);
            kernel[index] = value;
            sum += value;
        }
    }

    for (double& value : kernel) {
        value /= sum;
    }

    return kernel;
}

// ------------------------------------------------------------
// Convolución para bordes usando clamp.
//
// Esta función se usa solo para los bordes, donde el kernel
// puede salirse de los límites de la imagen.
// ------------------------------------------------------------
Pixel convolve_pixel_clamped(
    const Image& input,
    int width,
    int height,
    int x,
    int y,
    int radius,
    const std::vector<double>& kernel
) {
    int kernel_size = 2 * radius + 1;

    double acc_r = 0.0;
    double acc_g = 0.0;
    double acc_b = 0.0;

    for (int ky = -radius; ky <= radius; ++ky) {
        int sample_y = std::clamp(y + ky, 0, height - 1);

        for (int kx = -radius; kx <= radius; ++kx) {
            int sample_x = std::clamp(x + kx, 0, width - 1);

            int kernel_index = (ky + radius) * kernel_size + (kx + radius);
            double weight = kernel[kernel_index];

            const Pixel& p = input[sample_y * width + sample_x];

            acc_r += weight * p.r;
            acc_g += weight * p.g;
            acc_b += weight * p.b;
        }
    }

    return Pixel{
        static_cast<uint8_t>(std::clamp(acc_r, 0.0, 255.0)),
        static_cast<uint8_t>(std::clamp(acc_g, 0.0, 255.0)),
        static_cast<uint8_t>(std::clamp(acc_b, 0.0, 255.0))
    };
}

// ------------------------------------------------------------
// Tarea B: Convolución 2D OpenMP + SIMD.
//
// Mejora aplicada:
// 1. Se separan los canales RGB en arreglos independientes.
//    Esto transforma la memoria de AoS a SoA:
//
//    AoS: RGB RGB RGB
//    SoA: RRR GGG BBB
//
// 2. Los píxeles interiores se procesan sin clamp.
// 3. El bucle más interno usa #pragma omp simd reduction.
// 4. Los bordes se procesan aparte con clamp.
// ------------------------------------------------------------
Image apply_gaussian_blur_2d_openmp(
    const Image& input,
    int width,
    int height,
    int radius
) {
    Image output(width * height);
    std::vector<double> kernel = create_gaussian_kernel(radius);

    int kernel_size = 2 * radius + 1;
    int total_pixels = width * height;

    std::vector<double> red(total_pixels);
    std::vector<double> green(total_pixels);
    std::vector<double> blue(total_pixels);

    // Separación de canales para facilitar vectorización.
    #pragma omp parallel for schedule(static)
    for (int i = 0; i < total_pixels; ++i) {
        red[i] = static_cast<double>(input[i].r);
        green[i] = static_cast<double>(input[i].g);
        blue[i] = static_cast<double>(input[i].b);
    }

    #pragma omp parallel for schedule(static)
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {

            bool is_border =
                x < radius ||
                x >= width - radius ||
                y < radius ||
                y >= height - radius;

            if (is_border) {
                output[y * width + x] = convolve_pixel_clamped(
                    input,
                    width,
                    height,
                    x,
                    y,
                    radius,
                    kernel
                );
            }
            else {
                double acc_r = 0.0;
                double acc_g = 0.0;
                double acc_b = 0.0;

                for (int ky = -radius; ky <= radius; ++ky) {
                    int image_base = (y + ky) * width + (x - radius);
                    int kernel_base = (ky + radius) * kernel_size;

                    const double* red_ptr = red.data() + image_base;
                    const double* green_ptr = green.data() + image_base;
                    const double* blue_ptr = blue.data() + image_base;
                    const double* kernel_ptr = kernel.data() + kernel_base;

                    #pragma omp simd reduction(+:acc_r, acc_g, acc_b)
                    for (int k = 0; k < kernel_size; ++k) {
                        double weight = kernel_ptr[k];

                        acc_r += weight * red_ptr[k];
                        acc_g += weight * green_ptr[k];
                        acc_b += weight * blue_ptr[k];
                    }
                }

                output[y * width + x] = Pixel{
                    static_cast<uint8_t>(std::clamp(acc_r, 0.0, 255.0)),
                    static_cast<uint8_t>(std::clamp(acc_g, 0.0, 255.0)),
                    static_cast<uint8_t>(std::clamp(acc_b, 0.0, 255.0))
                };
            }
        }
    }

    return output;
}


void save_ppm(const std::string& filename, const Image& image, int width, int height) {
    std::ofstream file(filename, std::ios::binary);

    if (!file) {
        throw std::runtime_error("No se pudo abrir el archivo de salida: " + filename);
    }

    file << "P6\n" << width << " " << height << "\n255\n";

    for (const Pixel& p : image) {
        file.write(reinterpret_cast<const char*>(&p), 3);
    }
}

// ------------------------------------------------------------
// Convierte un pixel RGB a una intensidad entre 0 y 255.
// Se usa una aproximación clásica de luminancia.
// ------------------------------------------------------------
int pixel_intensity(const Pixel& p) {
    int intensity = static_cast<int>(
        0.299 * p.r + 0.587 * p.g + 0.114 * p.b
    );

    return std::clamp(intensity, 0, 255);
}

// ------------------------------------------------------------
// Histograma usando #pragma omp atomic.
//
// Ventaja:
// - Correcto.
// - Fácil de implementar.
//
// Desventaja:
// - Puede ser lento porque muchos hilos actualizan las mismas
//   posiciones del histograma compartido.
// ------------------------------------------------------------
std::vector<long long> histogram_atomic(const Image& image) {
    std::vector<long long> hist(256, 0);

    #pragma omp parallel for schedule(static)
    for (int i = 0; i < static_cast<int>(image.size()); ++i) {
        int bin = pixel_intensity(image[i]);

        #pragma omp atomic
        hist[bin]++;
    }

    return hist;
}

// ------------------------------------------------------------
// Histograma usando #pragma omp critical.
//
// Ventaja:
// - Correcto.
//
// Desventaja:
// - Generalmente más lento que atomic porque la sección crítica
//   serializa completamente las actualizaciones.
// ------------------------------------------------------------
std::vector<long long> histogram_critical(const Image& image) {
    std::vector<long long> hist(256, 0);

    #pragma omp parallel for schedule(static)
    for (int i = 0; i < static_cast<int>(image.size()); ++i) {
        int bin = pixel_intensity(image[i]);

        #pragma omp critical
        {
            hist[bin]++;
        }
    }

    return hist;
}

// ------------------------------------------------------------
// Histograma con variables locales por hilo.
//
// Cada hilo acumula su propio histograma privado.
// Al final, los histogramas locales se combinan en un único
// histograma global.
//
// Esta versión reduce la sincronización durante el procesamiento
// principal de píxeles.
// ------------------------------------------------------------
std::vector<long long> histogram_local(const Image& image) {
    int num_threads = omp_get_max_threads();

    std::vector<std::vector<long long>> local_hists(
        num_threads,
        std::vector<long long>(256, 0)
    );

    #pragma omp parallel
    {
        int tid = omp_get_thread_num();
        std::vector<long long>& local = local_hists[tid];

        #pragma omp for schedule(static)
        for (int i = 0; i < static_cast<int>(image.size()); ++i) {
            int bin = pixel_intensity(image[i]);
            local[bin]++;
        }
    }

    std::vector<long long> hist(256, 0);

    for (int t = 0; t < num_threads; ++t) {
        for (int b = 0; b < 256; ++b) {
            hist[b] += local_hists[t][b];
        }
    }

    return hist;
}

// ------------------------------------------------------------
// Estructura sin padding.
// Puede provocar false sharing si varios hilos escriben en
// posiciones cercanas dentro de la misma línea de caché.
// ------------------------------------------------------------
struct ThreadCounter {
    volatile long long value;
};

// ------------------------------------------------------------
// Estructura con padding.
// Se alinea a 64 bytes para reducir la probabilidad de que
// varios contadores compartan la misma línea de caché.
// ------------------------------------------------------------
struct alignas(64) PaddedThreadCounter {
    volatile long long value;
    char padding[64 - sizeof(long long)];
};

// ------------------------------------------------------------
// Prueba artificial de false sharing.
//
// Cada hilo escribe repetidamente en su propio contador.
// Como los contadores están contiguos, varios pueden caer en la
// misma línea de caché, generando invalidaciones frecuentes.
// ------------------------------------------------------------
long long false_sharing_test(int iterations) {
    int num_threads = omp_get_max_threads();
    std::vector<ThreadCounter> counters(num_threads);

    for (int i = 0; i < num_threads; ++i) {
        counters[i].value = 0;
    }

    #pragma omp parallel
    {
        int tid = omp_get_thread_num();

        for (int i = 0; i < iterations; ++i) {
            counters[tid].value++;
        }
    }

    long long total = 0;
    for (const auto& c : counters) {
        total += c.value;
    }

    return total;
}

// ------------------------------------------------------------
// Prueba con padding para reducir false sharing.
// ------------------------------------------------------------
long long padded_false_sharing_test(int iterations) {
    int num_threads = omp_get_max_threads();
    std::vector<PaddedThreadCounter> counters(num_threads);

    for (int i = 0; i < num_threads; ++i) {
        counters[i].value = 0;
    }

    #pragma omp parallel
    {
        int tid = omp_get_thread_num();

        for (int i = 0; i < iterations; ++i) {
            counters[tid].value++;
        }
    }

    long long total = 0;
    for (const auto& c : counters) {
        total += c.value;
    }

    return total;
}

// ------------------------------------------------------------
// Ejecuta y mide todos los métodos de histograma y false sharing.
// ------------------------------------------------------------
void run_histogram_and_false_sharing_tests(
    const Image& image,
    int num_threads
) {
    std::cout << "\nPruebas de histograma y sincronizacion:\n";

    auto h1 = std::chrono::high_resolution_clock::now();
    auto hist_atomic = histogram_atomic(image);
    auto h2 = std::chrono::high_resolution_clock::now();

    auto hist_critical = histogram_critical(image);
    auto h3 = std::chrono::high_resolution_clock::now();

    auto hist_local = histogram_local(image);
    auto h4 = std::chrono::high_resolution_clock::now();

    double atomic_time = std::chrono::duration<double>(h2 - h1).count();
    double critical_time = std::chrono::duration<double>(h3 - h2).count();
    double local_time = std::chrono::duration<double>(h4 - h3).count();

    long long sum_atomic = 0;
    long long sum_critical = 0;
    long long sum_local = 0;

    for (int i = 0; i < 256; ++i) {
        sum_atomic += hist_atomic[i];
        sum_critical += hist_critical[i];
        sum_local += hist_local[i];
    }

    std::cout << "Histograma atomic:   " << atomic_time << " s, total=" << sum_atomic << "\n";
    std::cout << "Histograma critical: " << critical_time << " s, total=" << sum_critical << "\n";
    std::cout << "Histograma local:    " << local_time << " s, total=" << sum_local << "\n";

    int false_sharing_iterations = 50000000;

    auto f1 = std::chrono::high_resolution_clock::now();
    long long total_false = false_sharing_test(false_sharing_iterations);
    auto f2 = std::chrono::high_resolution_clock::now();

    long long total_padded = padded_false_sharing_test(false_sharing_iterations);
    auto f3 = std::chrono::high_resolution_clock::now();

    double false_time = std::chrono::duration<double>(f2 - f1).count();
    double padded_time = std::chrono::duration<double>(f3 - f2).count();

    std::cout << "\nPrueba artificial de false sharing:\n";
    std::cout << "Sin padding: " << false_time << " s, total=" << total_false << "\n";
    std::cout << "Con padding: " << padded_time << " s, total=" << total_padded << "\n";

    std::cout << "\nCSV_HIST:\n";
    std::cout << num_threads << ","
              << atomic_time << ","
              << critical_time << ","
              << local_time << ","
              << false_time << ","
              << padded_time
              << "\n";
}

Config parse_args(int argc, char* argv[]) {
    Config cfg;

    if (argc >= 2) cfg.width = std::stoi(argv[1]);
    if (argc >= 3) cfg.height = std::stoi(argv[2]);
    if (argc >= 4) cfg.max_iter = std::stoi(argv[3]);
    if (argc >= 5) cfg.blur_radius = std::stoi(argv[4]);
    if (argc >= 6) cfg.num_threads = std::stoi(argv[5]);
    if (argc >= 7) cfg.scheduler = argv[6];
    if (argc >= 8) cfg.chunk_size = std::stoi(argv[7]);
    if (argc >= 9) cfg.output_prefix = argv[8];
    if (argc >= 10) {
        std::string extra_mode = argv[9];
        cfg.run_extra_tests = extra_mode == "hist";
    }

    if (cfg.width <= 0 || cfg.height <= 0) {
        throw std::runtime_error("El ancho y alto deben ser mayores que cero.");
    }

    if (cfg.max_iter <= 0) {
        throw std::runtime_error("Las iteraciones maximas deben ser mayores que cero.");
    }

    if (cfg.blur_radius < 1) {
        throw std::runtime_error("El radio del filtro debe ser al menos 1.");
    }

    if (cfg.num_threads <= 0) {
        throw std::runtime_error("El numero de hilos debe ser mayor que cero.");
    }

    return cfg;
}

int main(int argc, char* argv[]) {
    try {
        Config cfg = parse_args(argc, argv);

        omp_set_num_threads(cfg.num_threads);

        std::cout << "========================================\n";
        std::cout << "Proyecto Final - OpenMP Scheduler Test\n";
        std::cout << "========================================\n";
        std::cout << "Width:       " << cfg.width << "\n";
        std::cout << "Height:      " << cfg.height << "\n";
        std::cout << "Max iter:    " << cfg.max_iter << "\n";
        std::cout << "Blur radius: " << cfg.blur_radius << "\n";
        std::cout << "Threads:     " << cfg.num_threads << "\n";
        std::cout << "Scheduler:   " << cfg.scheduler << "\n";
        std::cout << "Chunk size:  " << cfg.chunk_size << "\n";
        std::cout << "Output:      " << cfg.output_prefix << "\n\n";

        auto t1 = std::chrono::high_resolution_clock::now();

        Image fractal = generate_mandelbrot_scheduled(
            cfg.width,
            cfg.height,
            cfg.max_iter,
            cfg.scheduler,
            cfg.chunk_size
        );

        auto t2 = std::chrono::high_resolution_clock::now();

        Image blurred = apply_gaussian_blur_2d_openmp(
            fractal,
            cfg.width,
            cfg.height,
            cfg.blur_radius
        );

        auto t3 = std::chrono::high_resolution_clock::now();

        std::string original_file = cfg.output_prefix + "_mandelbrot.ppm";
        std::string blurred_file = cfg.output_prefix + "_blurred.ppm";

        save_ppm(original_file, fractal, cfg.width, cfg.height);
        save_ppm(blurred_file, blurred, cfg.width, cfg.height);

        auto t4 = std::chrono::high_resolution_clock::now();

        double mandelbrot_time =
            std::chrono::duration<double>(t2 - t1).count();

        double blur_time =
            std::chrono::duration<double>(t3 - t2).count();

        double save_time =
            std::chrono::duration<double>(t4 - t3).count();

        double total_time =
            std::chrono::duration<double>(t4 - t1).count();

        std::cout << "Resultados de tiempo:\n";
        std::cout << "Tarea A - Mandelbrot: " << mandelbrot_time << " s\n";
        std::cout << "Tarea B - Convolucion: " << blur_time << " s\n";
        std::cout << "Guardado de imagenes: " << save_time << " s\n";
        std::cout << "Tiempo total: " << total_time << " s\n\n";

        std::cout << "CSV:\n";
        std::cout << cfg.width << ","
                  << cfg.height << ","
                  << cfg.max_iter << ","
                  << cfg.blur_radius << ","
                  << cfg.num_threads << ","
                  << cfg.scheduler << ","
                  << cfg.chunk_size << ","
                  << mandelbrot_time << ","
                  << blur_time << ","
                  << save_time << ","
                  << total_time
                  << "\n\n";

        if (cfg.run_extra_tests) {
            run_histogram_and_false_sharing_tests(blurred, cfg.num_threads);
        }

        std::cout << "Archivos generados:\n";
        std::cout << original_file << "\n";
        std::cout << blurred_file << "\n";

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}