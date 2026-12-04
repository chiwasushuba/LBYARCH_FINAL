#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { RUNS = 30, VECTOR_COUNT = 6, INPUT_SIZE = 256 };

extern void distance_asm(int n, const double* x1, const double* x2,
    const double* y1, const double* y2, double* z);

static __declspec(noinline)
void distance_c(int n, const double* x1, const double* x2,
    const double* y1, const double* y2, double* z)
{
    for (int i = 0; i < n; ++i) {
        double dx = x1[i] - x2[i];
        double dy = y1[i] - y2[i];
        z[i] = sqrt(dx * dx + dy * dy);
    }
}

static void print_results(int n, const double* z_c, const double* z_asm)
{
    puts("Index               C             x86-64");

    for (int i = 0; i < n; ++i) {
        printf("%5d %15.9f %18.9f\n", i, z_c[i], z_asm[i]);
    }
}

static int check_results(const char* label, int n,
    const double* actual, const double* expected)
{
    int mismatches = 0;
    int first_mismatch = 0;
    for (int i = 0; i < n; ++i) {
        double tolerance = 1e-12 * fmax(1.0, fabs(expected[i]));

        if (!(fabs(actual[i] - expected[i]) <= tolerance)) {
            if (mismatches == 0) {
                first_mismatch = i;
            }
            ++mismatches;
        }
    }

    if (mismatches > 0) {
        printf("%s: FAIL (%d of %d elements). First mismatch at index %d "
            "(got %.12f, expected %.12f)\n", label, mismatches, n,
            first_mismatch, actual[first_mismatch], expected[first_mismatch]);
        return 0;
    }

    printf("%s: PASS (%d %s)\n", label, n, n == 1 ? "element" : "elements");
    return 1;
}

static int check_example(void)
{
    const double x1[] = { 1.5, 4.0, 3.5, 2.0 };
    const double x2[] = { 3.0, 2.5, 2.5, 1.0 };
    const double y1[] = { 4.0, 3.0, 3.5, 3.0 };
    const double y2[] = { 2.0, 2.5, 1.0, 1.5 };
    const double expected[] = {
        2.5, 1.5811388300841898, 2.692582403567252, 1.8027756377319946
    };
    double z_c[4];
    double z_asm[4];

    distance_c(4, x1, x2, y1, y2, z_c);
    distance_asm(4, x1, x2, y1, y2, z_asm);

    puts("Assignment example");
    print_results(4, z_c, z_asm);

    int c_ok = check_results("C vs. expected", 4, z_c, expected);
    int asm_ok = check_results("x86-64 vs. expected", 4, z_asm, expected);
    return c_ok && asm_ok;
}

static int read_input(char line[INPUT_SIZE])
{
    fflush(stdout);
    if (fgets(line, INPUT_SIZE, stdin) == NULL) {
        return 0;
    }

    if (strchr(line, '\n') == NULL && !feof(stdin)) {
        int next;
        do {
            next = getchar();
        } while (next != '\n' && next != EOF);
        line[0] = '\0';
    }
    return 1;
}

static int read_integer(const char* prompt, int maximum)
{
    char line[INPUT_SIZE];
    for (;;) {
        fputs(prompt, stdout);
        if (!read_input(line)) {
            return 0;
        }

        char* end;
        errno = 0;
        long value = strtol(line, &end, 10);
        if (errno != ERANGE && end != line && value >= 1 && value <= maximum &&
            end[strspn(end, " \t\r\n\v\f")] == '\0') {
            return (int)value;
        }
        printf("Enter a whole number from 1 to %d.\n", maximum);
    }
}

static int read_coordinates(int index, double values[4])
{
    char line[INPUT_SIZE];
    for (;;) {
        printf("Index %d, X1 X2 Y1 Y2 (example: 0 3 0 4): ", index);
        if (!read_input(line)) {
            return 0;
        }

        const char* next = line;
        int count = 0;
        for (; count < 4; ++count) {
            char* end;
            values[count] = strtod(next, &end);
            if (end == next || !isfinite(values[count]) ||
                (*end != '\0' && !isspace((unsigned char)*end))) {
                break;
            }
            next = end;
        }
        if (count == 4 && next[strspn(next, " \t\r\n\v\f")] == '\0') {
            return 1;
        }
        puts("Enter four finite numbers separated by spaces.");
    }
}

static int run_manual(void)
{
    puts("\nManual input\n"
        "Example: enter 1 for the row count, then 0 3 0 4 to get a distance of 5.");
    int n = read_integer("Number of rows (n, example: 1): ", INT_MAX);
    if (n == 0) {
        fputs("Input ended before the row count was entered.\n", stderr);
        return EXIT_FAILURE;
    }

    double* buffer = malloc((size_t)n * VECTOR_COUNT * sizeof(double));
    if (buffer == NULL) {
        fputs("Not enough memory for that many rows.\n", stderr);
        return EXIT_FAILURE;
    }
    double* x1 = buffer;
    double* x2 = x1 + n;
    double* y1 = x2 + n;
    double* y2 = y1 + n;
    double* z_c = y2 + n;
    double* z_asm = z_c + n;

    for (int i = 0; i < n; ++i) {
        double values[4];
        if (!read_coordinates(i, values)) {
            fprintf(stderr, "Input ended before the values at index %d were entered.\n", i);
            free(buffer);
            return EXIT_FAILURE;
        }
        x1[i] = values[0];
        x2[i] = values[1];
        y1[i] = values[2];
        y2[i] = values[3];
    }

    distance_c(n, x1, x2, y1, y2, z_c);
    distance_asm(n, x1, x2, y1, y2, z_asm);
    for (int i = 0; i < n; ++i) {
        if (!isfinite(z_c[i]) || !isfinite(z_asm[i])) {
            fprintf(stderr, "The distance calculation overflowed at index %d.\n", i);
            free(buffer);
            return EXIT_FAILURE;
        }
    }
    printf("\nManual results (n = %d)\n", n);
    print_results(n, z_c, z_asm);
    int correct = check_results("x86-64 vs. C", n, z_asm, z_c);
    free(buffer);
    return correct ? EXIT_SUCCESS : EXIT_FAILURE;
}

typedef void (*Kernel)(int, const double*, const double*,
    const double*, const double*, double*);

static LONGLONG time_kernel(Kernel kernel, int n,
    const double* x1, const double* x2,
    const double* y1, const double* y2, double* z)
{
    LARGE_INTEGER start;
    LARGE_INTEGER end;

    QueryPerformanceCounter(&start);
    kernel(n, x1, x2, y1, y2, z);
    QueryPerformanceCounter(&end);

    return end.QuadPart - start.QuadPart;
}

typedef enum { PASSED, SKIPPED, FAILED } BenchmarkResult;

static BenchmarkResult benchmark(int exponent, LONGLONG ticks_per_second)
{
    int n = (int)(1u << exponent);
    size_t bytes = (size_t)n * VECTOR_COUNT * sizeof(double);

    MEMORYSTATUSEX memory = { 0 };
    memory.dwLength = sizeof memory;

    /* Leave some available RAM for Windows and other applications. */
    if (GlobalMemoryStatusEx(&memory) &&
        (bytes > memory.ullAvailPhys - memory.ullAvailPhys / 4 ||
            bytes > memory.ullAvailPageFile)) {
        printf("\nSkipping 2^%d. The arrays need %.2f GiB.\n",
            exponent, (double)bytes / 1073741824.0);
        return SKIPPED;
    }

    double* buffer = malloc(bytes);
    if (buffer == NULL) {
        printf("\nAllocation failed for 2^%d elements.\n", exponent);
        return SKIPPED;
    }

    double* x1 = buffer;
    double* x2 = x1 + n;
    double* y1 = x2 + n;
    double* y2 = y1 + n;
    double* z_c = y2 + n;
    double* z_asm = z_c + n;

    printf("\nn = 2^%d (%d elements), %d timed runs per kernel\n",
        exponent, n, RUNS);
    fflush(stdout);

    srand(42);
    for (int i = 0; i < n; ++i) {
        x1[i] = (double)(rand() % 20001 - 10000) / 10.0;
        x2[i] = (double)(rand() % 20001 - 10000) / 10.0;
        y1[i] = (double)(rand() % 20001 - 10000) / 10.0;
        y2[i] = (double)(rand() % 20001 - 10000) / 10.0;
    }

    /* Warm up both kernels and write the output pages before timing. */
    distance_c(n, x1, x2, y1, y2, z_c);
    distance_asm(n, x1, x2, y1, y2, z_asm);

    LONGLONG c_ticks = 0;
    LONGLONG asm_ticks = 0;

    for (int run = 0; run < RUNS; ++run) {
        if (run % 2 == 0) {
            c_ticks += time_kernel(distance_c, n, x1, x2, y1, y2, z_c);
            asm_ticks += time_kernel(distance_asm, n, x1, x2, y1, y2, z_asm);
        }
        else {
            asm_ticks += time_kernel(distance_asm, n, x1, x2, y1, y2, z_asm);
            c_ticks += time_kernel(distance_c, n, x1, x2, y1, y2, z_c);
        }
    }

    double to_average_ms = 1000.0 / (double)ticks_per_second / RUNS;

    printf("C average:      %.6f ms\n", (double)c_ticks * to_average_ms);
    printf("x86-64 average: %.6f ms\n", (double)asm_ticks * to_average_ms);

    print_results(n < 10 ? n : 10, z_c, z_asm);
    int correct = check_results("x86-64 vs. C", n, z_asm, z_c);

    free(buffer);
    return correct ? PASSED : FAILED;
}

int main(int argc, char* argv[])
{
    enum { EXAMPLE_AND_BENCHMARKS = 1, EXAMPLE_ONLY, MANUAL };
    int choice = EXAMPLE_AND_BENCHMARKS;
    DWORD console_mode;
    if (argc == 1 && GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &console_mode)) {
        puts("Distance kernels\n"
            "  1. Example and benchmarks\n"
            "  2. Assignment example only\n"
            "  3. Manual input");
        choice = read_integer("Choose an option (1-3): ", MANUAL);
        if (choice == 0) {
            return EXIT_SUCCESS;
        }
    }
    else if (argc == 2 && strcmp(argv[1], "--example-only") == 0) {
        choice = EXAMPLE_ONLY;
    }
    else if (argc == 2 && strcmp(argv[1], "--manual") == 0) {
        choice = MANUAL;
    }
    else if (argc != 1) {
        fputs("Usage: LBYARCH_FINAL.exe [--example-only | --manual]\n", stderr);
        return EXIT_FAILURE;
    }

    if (choice == MANUAL) {
        return run_manual();
    }
    int example_ok = check_example();
    if (!example_ok) {
        return EXIT_FAILURE;
    }
    if (choice == EXAMPLE_ONLY) {
        return EXIT_SUCCESS;
    }

    LARGE_INTEGER frequency;
    if (!QueryPerformanceFrequency(&frequency)) {
        puts("Windows performance counter is unavailable.");
        return EXIT_FAILURE;
    }

    BenchmarkResult small = benchmark(20, frequency.QuadPart);
    BenchmarkResult medium = benchmark(24, frequency.QuadPart);
    BenchmarkResult large = SKIPPED;

    for (int exponent = 30; exponent > 24 && large == SKIPPED; --exponent) {
        large = benchmark(exponent, frequency.QuadPart);
    }

    if (large == SKIPPED) {
        puts("No benchmark size above 2^24 fit the available memory.");
    }

    return small == PASSED && medium == PASSED && large == PASSED
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}
