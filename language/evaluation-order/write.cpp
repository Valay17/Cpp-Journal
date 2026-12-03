#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

struct Writer {
    std::vector<std::uint8_t> out;
    template<class T> int put(T v) {              // appends one value's bytes to the buffer
        std::uint8_t b[sizeof v];
        std::memcpy(b, &v, sizeof v);
        out.insert(out.end(), b, b + sizeof v);
        return 0;
    }
};

// Fold over the comma operator: expands to put(id), put(qty), put(flag)
template<class... A>
void write_fold(Writer& w, A... a) { (w.put(a), ...); }

// The same job through a call's argument list: the order is unspecified
inline void sink(...) {}
template<class... A>
void write_call(Writer& w, A... a) { sink(w.put(a)...); }

void dump(const char* name, const Writer& w) {
    std::printf("%-11s", name);
    for (std::uint8_t b : w.out) std::printf(" %02x", b);
    std::printf("\n");
}

int main() {
    Writer f;
    write_fold(f, std::uint32_t{69}, std::uint16_t{7}, std::uint8_t{1});
    dump("fold", f);
    Writer c;
    write_call(c, std::uint32_t{69}, std::uint16_t{7}, std::uint8_t{1});
    dump("call", c);
}
