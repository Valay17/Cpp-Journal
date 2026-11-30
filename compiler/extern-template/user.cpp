#include "work.h"

/*
This file stands for one of the 40 source files that include work.h and call
work() on each of the ten types. The build compiles it 40 times into 40
separate object files, which is what 40 copies of the file under different
names would produce, since each compile is independent. The function is in an
anonymous namespace and is run by a static initializer so every compile keeps
it and nothing collides when the objects are linked together.
*/

namespace {
void use() {
    std::vector<Order> a;      work(a);
    std::vector<Trade> b;      work(b);
    std::vector<Quote> c;      work(c);
    std::vector<Fill> d;       work(d);
    std::vector<Cancel> e;     work(e);
    std::vector<Position> f;   work(f);
    std::vector<Account> g;    work(g);
    std::vector<Instrument> h; work(h);
    std::vector<Venue> i;      work(i);
    std::vector<Event> j;      work(j);
}
int run = (use(), 0);
}
