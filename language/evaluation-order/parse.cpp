#include <cstdint>
#include <cstdio>
#include <cstring>
#include <tuple>

// Record: 4-byte id, 2-byte quantity, 1-byte flag = 7 bytes
// Bytes in the buffer: 45 00 00 00 | 07 00 | 01   (id 69, quantity 7, flag 1)
static const std::uint8_t buf[7] = {0x45, 0x00, 0x00, 0x00, 0x07, 0x00, 0x01};

struct Reader {
    const std::uint8_t* p;
    template<class T> T read() {                  // copies sizeof(T) bytes, then moves p forward
        T v;
        std::memcpy(&v, p, sizeof v);
        p += sizeof v;
        return v;
    }
};

// Parentheses: the order of a call's arguments is unspecified
template<class... Ts>
auto read_make_tuple(Reader& r) { return std::make_tuple(r.read<Ts>()...); }

// Braces: initializers are evaluated in the order they are written
template<class... Ts>
auto read_braces(Reader& r) { return std::tuple<Ts...>{r.read<Ts>()...}; }

template<class Tuple>
void show(const char* name, const Tuple& t) {
    std::printf("%-12s id=%u quantity=%u flag=%u\n", name,
                static_cast<unsigned>(std::get<0>(t)),
                static_cast<unsigned>(std::get<1>(t)),
                static_cast<unsigned>(std::get<2>(t)));
}

int main() {
    Reader a{buf};
    show("make_tuple", read_make_tuple<std::uint32_t, std::uint16_t, std::uint8_t>(a));
    Reader b{buf};
    show("braces", read_braces<std::uint32_t, std::uint16_t, std::uint8_t>(b));
}
