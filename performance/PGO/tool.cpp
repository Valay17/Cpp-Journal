#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#ifdef NOINLINE
#define FN __attribute__((noinline))         // keeps each command as its own function
#else
#define FN
#endif

// A tool with two commands over the same data
constexpr int N = 4096;
int data[N];

FN int sum_squares() {                       // Command 1: the training run uses only this one
    int s = 0;
    for (int i = 0; i < N; ++i) s += data[i] * data[i];
    return s;
}

FN int count_equal(int key) {                // Command 2: never reached by the training run
    int c = 0;
    for (int i = 0; i < N; ++i) c += (data[i] == key);
    return c;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: %s sum|count [repeats]\n", argv[0]);
        return 1;
    }
    const long repeats = argc > 2 ? std::atol(argv[2]) : 200000;
    for (int i = 0; i < N; ++i) data[i] = i % 100;

    long total = 0;
    auto t0 = std::chrono::steady_clock::now();
    if (std::strcmp(argv[1], "sum") == 0) {
        for (long r = 0; r < repeats; ++r) {
            total += sum_squares();
            asm volatile("" ::: "memory");   // the data may have changed, so the call cannot be hoisted out of the loop
        }
    } else if (std::strcmp(argv[1], "count") == 0) {
        for (long r = 0; r < repeats; ++r) {
            total += count_equal(69);
            asm volatile("" ::: "memory");
        }
    } else {
        std::fprintf(stderr, "unknown command: %s\n", argv[1]);
        return 1;
    }
    auto t1 = std::chrono::steady_clock::now();
    std::printf("%s: result %ld, %.1f ms\n", argv[1], total,
                std::chrono::duration<double, std::milli>(t1 - t0).count());
}
