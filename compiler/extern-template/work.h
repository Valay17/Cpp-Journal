#pragma once
#include <algorithm>
#include <vector>
#include "types.h"

/*
work is a template, so its body has to be visible in every file that calls
it, and every file that calls it builds its own copy of each instantiation
it uses.

With USE_EXTERN defined, the header also carries an explicit instantiation
declaration for each of the ten types. It tells the compiler the
instantiation is built in some other file, so a file that calls work()
emits a call and builds nothing. Without USE_EXTERN the header is the plain
template.
*/

template<class T>
void work(std::vector<T>& v) {
    std::sort(v.begin(), v.end(), [](const T& a, const T& b) { return a.x < b.x; });
}

#ifdef USE_EXTERN
extern template void work<Order>(std::vector<Order>&);
extern template void work<Trade>(std::vector<Trade>&);
extern template void work<Quote>(std::vector<Quote>&);
extern template void work<Fill>(std::vector<Fill>&);
extern template void work<Cancel>(std::vector<Cancel>&);
extern template void work<Position>(std::vector<Position>&);
extern template void work<Account>(std::vector<Account>&);
extern template void work<Instrument>(std::vector<Instrument>&);
extern template void work<Venue>(std::vector<Venue>&);
extern template void work<Event>(std::vector<Event>&);
#endif
