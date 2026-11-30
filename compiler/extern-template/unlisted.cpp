#include "work.h"

/*
Other is not one of the ten types in the extern template list. work<Other> has
no declaration saying it is built elsewhere, so this file compiles and builds
its own copy, exactly as it would without any extern lines. Nothing fails and
nothing warns.
*/

struct Other { int x; };

void use_other() {
    std::vector<Other> v;
    work(v);
}
