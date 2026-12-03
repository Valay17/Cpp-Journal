# Argument Evaluation Order: The Same Parser, Two Answers

Full writeup: https://valay17.github.io/Portfolio/blog/language/evaluation-order

The same parsing code returns an id of 69 on Clang and 16779008 on GCC. Both are valid C++.

A parser reads a record from a byte buffer, one field after another: a 4-byte id (`uint32_t`), a 2-byte quantity (`uint16_t`) and a 1-byte flag (`uint8_t`). A short way to write it is `std::make_tuple(read<Ts>()...)`, which expands to one read per field. That expansion is the argument list of a function call, and the standard does not say what order a call's arguments are evaluated in. Clang reads the fields in order. GCC reads them in reverse, so the flag takes the first byte, which is 69, and the id is built from the wrong bytes. Neither compiler warns, even with `-Wall -Wextra`.

There are two ways to fix this, and the language guarantees both run left to right. The first is curly braces instead of parentheses. `std::tuple<Ts...>{read<Ts>()...}` reads the id, then the quantity, then the flag, because initializers inside braces are evaluated in the order they are written. The second is a fold expression, which repeats an operator between every item in the pack. It fixes the opposite job, writing a record into a buffer. `(put(a), ...)` expands to `put(id), put(qty), put(flag)`, and the comma operator always finishes its left side first, so the fields land in order.

This bug can happen whenever order matters, which is when the reads share state, like a position in a buffer. For independent values, the order does not matter.

## What the code demonstrates

Three files, one per claim.

`parse.cpp` has a `Reader` over a 7-byte buffer holding id 69, quantity 7 and flag 1. It reads the record twice, once with `std::make_tuple` and once with a braced `std::tuple`, and prints the three fields each time. It is run at `-O2` and at `-O0` on both compilers.

`write.cpp` has a `Writer` that appends each value's bytes to a buffer. It writes the same three values with a fold over the comma operator and with a call whose arguments are the `put` calls, and prints the bytes each produced.

`order.cpp` takes the reading and writing out of it. A function prints its name when it is evaluated, and three of them are placed in a call's argument list, in a braced initializer and in a chain of comma operators. The printed names are the evaluation order.

## Key insight

```cpp
// Record: 4-byte id, 2-byte quantity, 1-byte flag = 7 bytes
// Bytes in the buffer: 45 00 00 00 | 07 00 | 01   (id 69, quantity 7, flag 1)

// Writing: a fold over the comma operator expands to put(id), put(qty), put(flag)
template<class... A>
void write_all(Writer& w, A... a) { (w.put(a), ...); }   // put() appends one value's bytes to the buffer

write_all(w, uint32_t{69}, uint16_t{7}, uint8_t{1});

struct Reader {
    const uint8_t* p;
    template<class T> T read() {                         // copies sizeof(T) bytes, then moves p forward
        T v; std::memcpy(&v, p, sizeof v); p += sizeof v; return v;
    }
};

// Parentheses: the order of a call's arguments is unspecified
template<class... Ts>
auto read_make_tuple(Reader& r) { return std::make_tuple(r.read<Ts>()...); }
// Clang: id=69 quantity=7 flag=1
// GCC:   id=16779008 quantity=0 flag=69 (the flag took the first byte)

// Braces: initializers are evaluated in the order they are written
template<class... Ts>
auto read_braces(Reader& r) { return std::tuple<Ts...>{r.read<Ts>()...}; }
// Both compilers: id=69 quantity=7 flag=1
```

## Run: parse.cpp

```bash
g++ -std=c++26 -O2 -Wall -Wextra parse.cpp -o parse_gcc && ./parse_gcc
clang++ -std=c++26 -O2 -Wall -Wextra parse.cpp -o parse_clang && ./parse_clang
g++ -std=c++26 -O0 -Wall -Wextra parse.cpp -o parse_gcc0 && ./parse_gcc0
clang++ -std=c++26 -O0 -Wall -Wextra parse.cpp -o parse_clang0 && ./parse_clang0
```
`-O2` is the standard optimization level used across this repo, and `-O0` turns the optimizer off, so the last two commands show whether the result depends on optimization. `-Wall -Wextra` turn on the usual baseline of warnings.

```
make_tuple   id=16779008 quantity=0 flag=69
braces       id=69 quantity=7 flag=1
make_tuple   id=69 quantity=7 flag=1
braces       id=69 quantity=7 flag=1
make_tuple   id=16779008 quantity=0 flag=69
braces       id=69 quantity=7 flag=1
make_tuple   id=69 quantity=7 flag=1
braces       id=69 quantity=7 flag=1
```
The eight lines are four runs in the order of the commands: GCC at `-O2`, Clang at `-O2`, GCC at `-O0`, Clang at `-O0`. Each run prints the `make_tuple` result and then the braces result. With `make_tuple`, GCC returns an id of 16779008, a quantity of 0 and a flag of 69, and Clang returns 69, 7 and 1. With braces, both return 69, 7 and 1. The optimization level changes nothing here.

GCC's numbers follow from reading the fields in reverse. The flag is read first and takes byte 0, which is 0x45, 69. The quantity takes bytes 1 and 2, which are `00 00`, so it is 0. The id takes the last four bytes, `00 07 00 01`, which this little-endian machine reads as 0x01000700, 16779008. The compiles printed no warnings, so nothing flags the `make_tuple` line.

## Run: write.cpp

```bash
g++ -std=c++26 -O2 -Wall -Wextra write.cpp -o write_gcc && ./write_gcc
clang++ -std=c++26 -O2 -Wall -Wextra write.cpp -o write_clang && ./write_clang
```

```
fold        45 00 00 00 07 00 01
call        01 07 00 45 00 00 00
fold        45 00 00 00 07 00 01
call        45 00 00 00 07 00 01
```
The first two lines are GCC and the last two are Clang. The fold writes the bytes of 69, then 7, then 1 on both compilers. The call version, where the `put` calls are the arguments of a function, gives the same bytes on Clang. On GCC the bytes come out as `01 07 00 45 00 00 00`, the flag first and the id last, so the same unspecified order that breaks the reads also breaks the writes.

## Run: order.cpp

```bash
g++ -std=c++26 -O2 -Wall -Wextra order.cpp -o order_gcc && ./order_gcc
clang++ -std=c++26 -O2 -Wall -Wextra order.cpp -o order_clang && ./order_clang
```

```
call arguments:   third second first 
braces:           first second third 
comma operators:  first second third 
call arguments:   first second third 
braces:           first second third 
comma operators:  first second third
```
The first three lines are GCC and the last three are Clang. In a call's argument list GCC evaluated the third argument first and Clang evaluated the first one first. Both are allowed, since the standard leaves the order open. In a braced initializer and in a chain of comma operators both compilers go left to right, which is what the standard requires for those two.

## Environment

- CPU: AMD Ryzen 7 5700U
- Kernel: 6.8.0-124-generic
- Compilers: g++ (GCC) 16.1.0, Clang 21.1.8
