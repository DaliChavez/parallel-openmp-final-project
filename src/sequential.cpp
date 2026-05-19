#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

// ============================================================
// Proyecto Final - Programación Paralela y Concurrente
// Versión 1: Código base puramente secuencial
//
// Tarea A:
// Generación de una imagen del conjunto de Mandelbrot.
//
// Tarea B:
// Aplicación de un filtro de convolución 2D pesado
// usando un kernel Gaussiano de radio configurable.
//
// Esta versión NO usa OpenMP.
// Sirve como línea base secuencial para comparar las versiones
// paralelas posteriores.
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
    std::string output_prefix = "output";
};

// ------------------------------------------------------------
// Convierte el número de iteraciones de Mandelbrot a color.
// Esto genera una paleta simple pero visible.
// ------------------------------------------------------------
Pixel color_from_iterations(int iter, int max_iter) {
    if (iter >= max_iter) {
        return Pixel{0, 0, 0}; // negro para puntos dentro del conjunto
    }

    double t = static_cast<double>(iter) / max_iter;

    uint8_t r = static_cast<uint8_t>(9 * (1 - t) * t * t * t * 255);
    uint8_t g = static_cast<uint8_t>(15 * (1 - t) * (1 - t) * t * t * 255);
    uint8_t b = static_cast<uint8_t>(8.5 * (1 - t) * (1 - t) * (1 - t) * t * 255);

    return Pixel{r, g, b};
}

// ------------------------------------------------------------
// Tarea A: Generación secuencial del conjunto de Mandelbrot.
// Cada píxel se calcula de forma independiente.
// ------------------------------------------------------------
Image generate_mandelbrot(int width, int height, int max_iter) {
    Image image(width * height);

    const double min_real = -2.0;
    const double max_real = 1.0;
    const double min_imag = -1.2;
    const double max_imag = 1.2;

    for (int y = 0; y < height; ++y) {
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

    return image;
}

// ------------------------------------------------------------
// Genera un kernel Gaussiano 2D.
// El tamaño será (2 * radius + 1) x (2 * radius + 1).
// ------------------------------------------------------------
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
// Tarea B: Convolución 2D secuencial.
// Aplica un desenfoque Gaussiano sobre la imagen.
// ------------------------------------------------------------
Image apply_gaussian_blur_2d(
    const Image& input,
    int width,
    int height,
    int radius
) {
    Image output(width * height);
    std::vector<double> kernel = create_gaussian_kernel(radius);

    int kernel_size = 2 * radius + 1;

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {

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

            output[y * width + x] = Pixel{
                static_cast<uint8_t>(std::clamp(acc_r, 0.0, 255.0)),
                static_cast<uint8_t>(std::clamp(acc_g, 0.0, 255.0)),
                static_cast<uint8_t>(std::clamp(acc_b, 0.0, 255.0))
            };
        }
    }

    return output;
}

// ------------------------------------------------------------
// Guarda una imagen en formato PPM P6.
// Este formato es simple y no requiere librerías externas.
// ------------------------------------------------------------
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
// Lectura simple de argumentos.
// Uso:
// ./sequential width height max_iter blur_radius output_prefix
//
// Ejemplo:
// ./sequential 1920 1080 500 3 output/test
// ------------------------------------------------------------
Config parse_args(int argc, char* argv[]) {
    Config cfg;

    if (argc >= 2) cfg.width = std::stoi(argv[1]);
    if (argc >= 3) cfg.height = std::stoi(argv[2]);
    if (argc >= 4) cfg.max_iter = std::stoi(argv[3]);
    if (argc >= 5) cfg.blur_radius = std::stoi(argv[4]);
    if (argc >= 6) cfg.output_prefix = argv[5];

    if (cfg.width <= 0 || cfg.height <= 0) {
        throw std::runtime_error("El ancho y alto deben ser mayores que cero.");
    }

    if (cfg.max_iter <= 0) {
        throw std::runtime_error("Las iteraciones máximas deben ser mayores que cero.");
    }

    if (cfg.blur_radius < 1) {
        throw std::runtime_error("El radio del filtro debe ser al menos 1.");
    }

    return cfg;
}

int main(int argc, char* argv[]) {
    try {
        Config cfg = parse_args(argc, argv);

        std::cout << "========================================\n";
        std::cout << "Proyecto Final - Version Secuencial\n";
        std::cout << "========================================\n";
        std::cout << "Width:       " << cfg.width << "\n";
        std::cout << "Height:      " << cfg.height << "\n";
        std::cout << "Max iter:    " << cfg.max_iter << "\n";
        std::cout << "Blur radius: " << cfg.blur_radius << "\n";
        std::cout << "Output:      " << cfg.output_prefix << "\n\n";

        auto t1 = std::chrono::high_resolution_clock::now();

        Image fractal = generate_mandelbrot(
            cfg.width,
            cfg.height,
            cfg.max_iter
        );

        auto t2 = std::chrono::high_resolution_clock::now();

        Image blurred = apply_gaussian_blur_2d(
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

        std::cout << "Archivos generados:\n";
        std::cout << original_file << "\n";
        std::cout << blurred_file << "\n";

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}