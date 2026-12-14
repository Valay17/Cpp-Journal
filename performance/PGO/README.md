# PGO Optimizes What the Training Run Reached

Full writeup: https://valay17.github.io/Portfolio/blog/performance/pgo

Code that a PGO training run never reaches gets compiled for size, not speed. One loop in this test ran about 7 to 8 times slower than with no PGO at all.

Profile-guided optimization (PGO) works in two builds. The first is built with `-fprofile-generate`. Running it on a sample workload, the training run, records which code executes. The second is built with `-fprofile-use` and that record, and uses it to decide where to spend its effort.

Take a tool with two commands: one sums values and one counts matches. The training run only used the sum command. The counting loop was never reached, so GCC treated it as cold, meaning rarely run, and optimized it for size. It lost its vector instructions, which process several values at once, and ran several times slower than in a build with no PGO. The same happened at `-O2` and `-O3`. The sum command ran at the same speed as before. It was already fast, so PGO had nothing to add.

There are two ways to fix it. Running the instrumented binary on every command before the second build restored the speed. The profile accumulates across runs, so each command's counts end up in it. The other is `-fprofile-partial-training`, which tells GCC to ignore the profile for code the run never reached. It worked when the counting loop stayed its own function, but not in the default build, where the compiler is free to inline it into `main`. If the training run covers every path you care about, none of this applies.

## What the code demonstrates

One file, run many ways.

`tool.cpp` holds the two commands over the same 4096-element array, `sum_squares` and `count_equal`, and a `main` that runs the one named on the command line, `sum` or `count`. It calls it 200000 times, filling the array with `i % 100` first, and prints the result and the time. The empty `asm volatile("" ::: "memory")` after each call tells the compiler the data may have changed, so it cannot hoist the call out of the loop. Building with `-DNOINLINE` marks both functions `noinline`, so each stays its own function.

The experiments are builds of this one file with different training runs: no PGO, trained on `sum` only, trained on both commands, and trained on `sum` only with `-fprofile-partial-training`. Each is timed on both commands.

## Key insight

```cpp
// A tool with two commands over the same data
constexpr int N = 4096;
int data[N];

int sum_squares() {                          // Command 1: the training run uses only this one
    int s = 0;
    for (int i = 0; i < N; ++i) s += data[i] * data[i];
    return s;
}

int count_equal(int key) {                   // Command 2: never reached by the training run
    int c = 0;
    for (int i = 0; i < N; ++i) c += (data[i] == key);
    return c;
}

// Training on the sum command only (use the same output name in every build)
//   $ g++ -O2 -fprofile-generate tool.cpp -o tool
//   $ ./tool sum
//   $ g++ -O2 -fprofile-use tool.cpp -o tool
//   Result: count_equal was compiled for size and lost its vector instructions

// Fix: train on both commands
//   $ g++ -O2 -fprofile-generate tool.cpp -o tool
//   $ ./tool sum
//   $ ./tool count
//   $ g++ -O2 -fprofile-use tool.cpp -o tool
//   Result: the count command runs at the same speed as in a build with no PGO
```

## Run: no PGO

```bash
rm -f *.gcda
g++ -std=c++26 -O2 -fopt-info-vec-optimized tool.cpp -o tool
./tool sum
./tool count
```
`-O2` is the standard optimization level used across this repo. `rm -f *.gcda` deletes any profile left from an earlier build, so each experiment starts from nothing. `-fopt-info-vec-optimized` makes the compiler print one line for each loop it vectorized, with the line number in `tool.cpp`. Line 18 is the loop in `sum_squares`, line 24 the loop in `count_equal` and line 34 the loop in `main` that fills the array.

```
tool.cpp:18:23: optimized: loop vectorized using 16 byte vectors and unroll factor 4
tool.cpp:24:23: optimized: loop vectorized using 16 byte vectors and unroll factor 4
tool.cpp:18:23: optimized: loop vectorized using 16 byte vectors and unroll factor 4
tool.cpp:24:23: optimized: loop vectorized using 16 byte vectors and unroll factor 4
tool.cpp:34:23: optimized: loop vectorized using 16 byte vectors and unroll factor 4
sum: result 2684864000000, 121.9 ms
count: result 8200000, 49.2 ms
```
Without PGO the compiler vectorized both command loops and the setup loop. Lines 18 and 24 appear twice each, which fits each function being compiled once on its own and once inlined into `main`. The sum command takes 121.9 ms and the count command 49.2 ms. These two numbers are the baseline for every build below.

## Run: trained on sum only

```bash
rm -f *.gcda
g++ -std=c++26 -O2 -fprofile-generate tool.cpp -o tool
./tool sum
g++ -std=c++26 -O2 -fprofile-use -fopt-info-vec-optimized tool.cpp -o tool
./tool sum
./tool count
```
`-fprofile-generate` builds the program with counters, and running it writes the counts to a `.gcda` file. `./tool sum` is the training run, and it only ever runs the sum command. `-fprofile-use` rebuilds using those counts. The profile file takes its name from the output name, which is why every build uses `-o tool`.

```
sum: result 2684864000000, 121.9 ms
tool.cpp:18:23: optimized: loop vectorized using 16 byte vectors and unroll factor 4
sum: result 2684864000000, 124.1 ms
count: result 8200000, 376.9 ms
```
The first line is the training run's own timing. The second is the only vectorization line from the second build. Line 18, the sum loop, is vectorized, and line 24, the count loop, is gone. The sum command takes 124.1 ms, about the same as the 121.9 ms without PGO. The count command takes 376.9 ms against 49.2 ms, about 7.7 times slower. Line 34 is gone here too. That is the setup loop in `main`, which runs once and is outside the timed part, so it does not affect these numbers.

The same two builds at `-O3`:

```bash
rm -f *.gcda
g++ -std=c++26 -O3 -fopt-info-vec-optimized tool.cpp -o tool
./tool sum
./tool count
rm -f *.gcda
g++ -std=c++26 -O3 -fprofile-generate tool.cpp -o tool
./tool sum
g++ -std=c++26 -O3 -fprofile-use -fopt-info-vec-optimized tool.cpp -o tool
./tool sum
./tool count
```

```
tool.cpp:18:23: optimized: loop vectorized using 16 byte vectors and unroll factor 4
tool.cpp:24:23: optimized: loop vectorized using 16 byte vectors and unroll factor 4
tool.cpp:18:23: optimized: loop vectorized using 16 byte vectors and unroll factor 4
tool.cpp:24:23: optimized: loop vectorized using 16 byte vectors and unroll factor 4
tool.cpp:34:23: optimized: loop vectorized using 16 byte vectors and unroll factor 4
sum: result 2684864000000, 127.1 ms
count: result 8200000, 50.7 ms
sum: result 2684864000000, 122.6 ms
tool.cpp:18:23: optimized: loop vectorized using 16 byte vectors and unroll factor 4
sum: result 2684864000000, 123.5 ms
count: result 8200000, 378.0 ms
```
The first seven lines are the no-PGO build and the last four the sum-only build. At `-O3` the picture is the same. The count command goes from 50.7 ms to 378.0 ms, about 7.5 times slower, with the count loop missing from the vectorized list, and the sum command stays near 125 ms.

## Run: trained on both commands

```bash
rm -f *.gcda
g++ -std=c++26 -O2 -fprofile-generate tool.cpp -o tool
./tool sum
./tool count
ls *.gcda
g++ -std=c++26 -O2 -fprofile-use -fopt-info-vec-optimized tool.cpp -o tool
./tool sum
./tool count
```
The training run now covers both commands. `ls *.gcda` lists the profile files.

```
sum: result 2684864000000, 123.6 ms
count: result 8200000, 50.4 ms
tool.gcda
tool.cpp:18:23: optimized: loop vectorized using 16 byte vectors and unroll factor 4
tool.cpp:24:23: optimized: loop vectorized using 16 byte vectors and unroll factor 4
sum: result 2684864000000, 123.9 ms
count: result 8200000, 49.9 ms
```
Both training runs wrote into the one `tool.gcda`, which is how the counts accumulate. The second build vectorized both loops, and the count command runs in 49.9 ms, the same as the 49.2 ms with no PGO. The sum command is unchanged at 123.9 ms.

The same at `-O3`:

```bash
rm -f *.gcda
g++ -std=c++26 -O3 -fprofile-generate tool.cpp -o tool
./tool sum
./tool count
g++ -std=c++26 -O3 -fprofile-use -fopt-info-vec-optimized tool.cpp -o tool
./tool sum
./tool count
```

```
sum: result 2684864000000, 126.4 ms
count: result 8200000, 50.0 ms
tool.cpp:18:23: optimized: loop vectorized using 16 byte vectors and unroll factor 4
tool.cpp:24:23: optimized: loop vectorized using 16 byte vectors and unroll factor 4
sum: result 2684864000000, 124.7 ms
count: result 8200000, 49.4 ms
```
The count command takes 49.4 ms, back to the no-PGO speed of 50.7 ms.

## Run: -fprofile-partial-training

```bash
rm -f *.gcda
g++ -std=c++26 -O2 -fprofile-generate tool.cpp -o tool
./tool sum
g++ -std=c++26 -O2 -fprofile-use -fprofile-partial-training tool.cpp -o tool
./tool sum
./tool count
```
`-fprofile-partial-training` tells GCC to treat code the training run never reached as if there were no profile, instead of treating it as cold. The training run is again the sum command only.

```
sum: result 2684864000000, 122.7 ms
sum: result 2684864000000, 124.2 ms
count: result 8200000, 383.1 ms
```
The count command is still slow, 383.1 ms against 49.2 ms with no PGO. In this build the flag did not help.

```bash
rm -f *.gcda
g++ -std=c++26 -O2 -DNOINLINE -fprofile-generate tool.cpp -o tool
./tool sum
g++ -std=c++26 -O2 -DNOINLINE -fprofile-use tool.cpp -o tool
./tool sum
./tool count
```
`-DNOINLINE` defines the macro that marks both functions `noinline`, so the compiler cannot fold `count_equal` into `main`. This build has no `-fprofile-partial-training`, to show what keeping the function separate does on its own.

```
sum: result 2684864000000, 124.2 ms
sum: result 2684864000000, 124.1 ms
count: result 8200000, 392.1 ms
```
Keeping the functions separate does not fix it. The count command is 392.1 ms, as slow as before.

```bash
rm -f *.gcda
g++ -std=c++26 -O2 -DNOINLINE -fprofile-generate tool.cpp -o tool
./tool sum
g++ -std=c++26 -O2 -DNOINLINE -fprofile-use -fprofile-partial-training tool.cpp -o tool
./tool sum
./tool count
```

```
sum: result 2684864000000, 124.4 ms
sum: result 2684864000000, 127.8 ms
count: result 8200000, 51.3 ms
```
With the functions kept separate and `-fprofile-partial-training`, the count command runs in 51.3 ms, back to the no-PGO speed. So the flag works when the counting loop is its own function and not in the default build, and the separate function alone does nothing without it. A likely reason is that in the default build the compiler inlines `count_equal` into `main`, which the training run did execute, so the loop is judged by the profile of the code around it.

## Environment

- CPU: AMD Ryzen 7 5700U
- Kernel: 6.8.0-124-generic
- Compiler: g++ (GCC) 16.1.0
