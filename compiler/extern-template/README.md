# extern template and the Cost of Compiling a Template in Every File

Full writeup: https://valay17.github.io/Portfolio/blog/compiler/extern-template

A template used with 10 types in 40 source files gets compiled 400 times. The final binary keeps 10.

Each source file compiles on its own, and a template's body sits in a header. So every file builds its own copy of each instantiation it uses. The linker later keeps one copy of each and throws the rest away.

`extern template` removes the repeats. A declaration in the header says the instantiation lives in another file, so each file emits a call to it and builds nothing. One source file holds the definition that builds it.

The upkeep is that each type is written twice, once in the header and once in that source file. Forget the definition and the link fails with an undefined reference. Use a type that is not on the list and nothing fails. The compiler builds it in every file again, and the saving is gone for that type.

The call also stays a call. Without `extern template` the compiler is free to inline the function into its callers, and with it, it cannot, unless the function is declared `inline`. For a sort wrapper that is noise. For a tiny function in a hot loop it is worth checking.

## What the code demonstrates

Seven files.

`types.h` declares ten small types, and `work.h` holds the `work()` template, a sort with a lambda. When `USE_EXTERN` is defined, `work.h` also carries an `extern template` declaration for each of the ten types.

`user.cpp` stands for one of the 40 source files that include `work.h` and call `work()` on each type. The commands below compile it 40 times into 40 separate object files, which is what 40 copies of the file under different names would produce, since each compile is independent. They do this for plain template code and for the `extern template` version, at `-O0` and at `-O2`, and report how many definitions of `work<T>` the object files hold, how many the linked binary keeps and how long the compiling took.

`inst.cpp` is the one file that builds the ten instantiations. Compiled with `-DOMIT_EVENT` it leaves one out, to show the link error. `main.cpp` is an empty `main` so the objects link into a program.

`unlisted.cpp` calls `work()` on a type that is not in the list.

`tiny.cpp` is not run. It holds a tiny function template and a caller, and is disassembled to see whether the caller inlines it with and without the `extern template` line.

## Key insight

```cpp
// work.h
template<class T>
void work(std::vector<T>& v) {
    std::sort(v.begin(), v.end(), [](const T& a, const T& b) { return a.x < b.x; });
}

// without these lines, every file that calls work() builds its own copy of each type it uses
extern template void work<Order>(std::vector<Order>&);   // built elsewhere: each file emits a call
extern template void work<Trade>(std::vector<Trade>&);   // repeated for all 10 types

// inst.cpp: the only file that builds them
#include "work.h"
template void work<Order>(std::vector<Order>&);          // one definition per type
template void work<Trade>(std::vector<Trade>&);          // missing one: link error, undefined reference

// 40 source files include work.h and call work(v)
// 40 files x 10 types = 400 copies without the extern lines, 10 with them
// a type missing from the list still compiles: that file builds its own copy again
```

## Run: counting copies and timing the build

```bash
# -O0, plain template
rm -rf obj && mkdir obj
time (for i in $(seq 0 39); do g++ -std=c++26 -O0 -c user.cpp -o obj/u$i.o; done)
nm -C --defined-only obj/*.o | grep -c " W void work<"
g++ obj/*.o main.cpp -o prog && nm -C prog | grep -c " [Ww] void work<"

# -O0, extern template
rm -rf obj && mkdir obj
time (for i in $(seq 0 39); do g++ -std=c++26 -O0 -DUSE_EXTERN -c user.cpp -o obj/u$i.o; done; g++ -std=c++26 -O0 -DUSE_EXTERN -c inst.cpp -o obj/inst.o)
nm -C --defined-only obj/*.o | grep -c " W void work<"
g++ obj/*.o main.cpp -o prog && nm -C prog | grep -c " [Ww] void work<"

# -O2, plain template
rm -rf obj && mkdir obj
time (for i in $(seq 0 39); do g++ -std=c++26 -O2 -c user.cpp -o obj/u$i.o; done)
nm -C --defined-only obj/*.o | grep -c " W void work<"
g++ obj/*.o main.cpp -o prog && nm -C prog | grep -c " [Ww] void work<"

# -O2, extern template
rm -rf obj && mkdir obj
time (for i in $(seq 0 39); do g++ -std=c++26 -O2 -DUSE_EXTERN -c user.cpp -o obj/u$i.o; done; g++ -std=c++26 -O2 -DUSE_EXTERN -c inst.cpp -o obj/inst.o)
nm -C --defined-only obj/*.o | grep -c " W void work<"
g++ obj/*.o main.cpp -o prog && nm -C prog | grep -c " [Ww] void work<"
```
Each block starts with an empty `obj` folder, compiles `user.cpp` 40 times one after the other inside `time`, so the result does not depend on how many cores the machine has, and for the extern builds also compiles `inst.cpp`. `-DUSE_EXTERN` defines the macro that turns on the `extern template` lines in `work.h`. The `nm` line counts definitions in the object files. `nm` lists the symbols an object file holds, `-C` shows their C++ names readable and `--defined-only` skips the ones a file only refers to, and the `grep` counts the weak (`W`) entries for `void work<`. A weak symbol is one the linker is allowed to find several copies of and keep one. The last line links the objects into a program and counts the `work<T>` definitions the binary kept.

| Build | Definitions in objects | Kept in binary | Compile time |
|---|---|---|---|
| `-O0`, plain | 400 | 10 | 38.77 s |
| `-O0`, extern | 10 | 10 | 22.96 s |
| `-O2`, plain | 400 | 10 | 62.36 s |
| `-O2`, extern | 10 | 10 | 24.58 s |

Without `extern template` the 40 object files hold 400 definitions of `work<T>`, 10 types in each of 40 files, and the linked binary keeps 10. With it, the object files hold 10 definitions, all in `inst.o`, and the binary still keeps 10. The binary holds the same ten either way. What changes is how much the compiler had to build to get there. Compile time dropped from 38.77 s to 22.96 s unoptimized, 41 percent, and from 62.36 s to 24.58 s optimized, 61 percent. Each build ran once, so treat the percentages as the size of the effect and not as exact figures.

## Run: a missing definition

```bash
g++ -std=c++26 -O0 -DUSE_EXTERN -c user.cpp -o user.o
g++ -std=c++26 -O0 -DUSE_EXTERN -DOMIT_EVENT -c inst.cpp -o inst_missing.o
g++ user.o inst_missing.o main.cpp -o missing
```
`-DUSE_EXTERN` defines the macro that turns on the `extern template` lines in `work.h`, and `-DOMIT_EVENT` leaves the `Event` definition out of `inst.cpp`. `-c` compiles to an object file without linking, so the failure shows up at the link step.

```
ld: user.o: in function `(anonymous namespace)::use()':
user.cpp:(.text+0x13e): undefined reference to `void work<Event>(std::vector<Event, std::allocator<Event> >&)'
collect2: error: ld returned 1 exit status
```
`user.cpp` compiled without complaint, since the `extern template` line told it the definition exists somewhere. It emitted a call to `work<Event>`, and `inst_missing.o` has no definition, so the linker reports an undefined reference.

## Run: a type that is not on the list

```bash
g++ -std=c++26 -O0 -DUSE_EXTERN -c unlisted.cpp -o unlisted.o
nm -C --defined-only unlisted.o | grep "work<"
```

```
0000000000000000 W void work<Other>(std::vector<Other, std::allocator<Other> >&)
0000000000000000 W void std::__pop_heap<__gnu_cxx::__normal_iterator<Other*, std::vector<Other, std::allocator<Other> > >, work<Other>(std::vector<Other, std::allocator<Other> >&)::{lambda(Other const&, Other const&)#1}>(...)
...
```
The compile printed nothing. The first line is `work<Other>` itself, defined in this object file as a weak symbol, so this file built its own copy as it would without any `extern` lines. The lines after it, shortened here, are the `std::sort` helper functions and the lambda's `operator()`, each built for `Other`'s lambda. Nothing failed and nothing warned, which is how a type that was never added to the list goes unnoticed.

## Run: what happens to inlining

```bash
g++ -std=c++26 -O2 -c tiny.cpp -o tiny.o
objdump -dr -M intel --no-show-raw-insn --demangle tiny.o | awk '/<caller\(int, int\)>:/,/^$/'
g++ -std=c++26 -O2 -DUSE_EXTERN -c tiny.cpp -o tiny.o
objdump -dr -M intel --no-show-raw-insn --demangle tiny.o | awk '/<caller\(int, int\)>:/,/^$/'
g++ -std=c++26 -O2 -DUSE_EXTERN -DDECLARED_INLINE -c tiny.cpp -o tiny.o
objdump -dr -M intel --no-show-raw-insn --demangle tiny.o | awk '/<caller\(int, int\)>:/,/^$/'
```
`-O2` is the standard optimization level used across this repo. In `objdump`, `-d` disassembles, `-r` prints the relocations so the name of the function being called shows up, `-M intel` selects Intel syntax, `--no-show-raw-insn` hides the instruction bytes and `--demangle` makes the names readable. The `awk` keeps the one function from its label to the next blank line. `-DDECLARED_INLINE` adds the `inline` keyword to the template.

```
0000000000000000 <caller(int, int)>:
   0:   lea    eax,[rdi+rsi*1]
   3:   ret
0000000000000000 <caller(int, int)>:
   0:   jmp    5 <caller(int, int)+0x5>
                        1: R_X86_64_PLT32       int add<int>(int, int)-0x4
0000000000000000 <caller(int, int)>:
   0:   lea    eax,[rdi+rsi*1]
   3:   ret
```
The three blocks are the plain template, the template with the `extern template` line, and the `inline` template with the `extern template` line. In the first, `caller` inlined `add` into a single `lea`. In the second, the compiler was told `add<int>` is built elsewhere, so `caller` is a `jmp` to it, a call made as a tail call, and the add is no longer inlined. In the third, the function is declared `inline`, and the compiler inlines it even though the `extern template` line is there, because the standard exempts inline functions from the suppression that an explicit instantiation declaration causes. The `extern template` line only costs inlining for function templates that are not declared `inline`.

## Environment

- CPU: AMD Ryzen 7 5700U
- Kernel: 6.8.0-124-generic
- Compiler: g++ (GCC) 16.1.0
