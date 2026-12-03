#include <cstdio>

int trace(const char* name) {                     // prints its name when it is evaluated
    std::printf("%s ", name);
    return 0;
}

void take(int, int, int) {}

struct Three { int a, b, c; };

int main() {
    std::printf("call arguments:   ");
    take(trace("first"), trace("second"), trace("third"));
    std::printf("\n");

    std::printf("braces:           ");
    Three t{trace("first"), trace("second"), trace("third")};
    (void)t;
    std::printf("\n");

    std::printf("comma operators:  ");
    (trace("first"), trace("second"), trace("third"));
    std::printf("\n");
}
