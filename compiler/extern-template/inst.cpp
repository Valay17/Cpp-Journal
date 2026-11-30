#include "work.h"

/*
The only file that builds the instantiations: one definition per type.

Compiling with -DOMIT_EVENT leaves out the definition for Event, to show what
a missing one does. Every file that calls work() on an Event has emitted a
call to it and nothing defines it, so the link fails.
*/
template void work<Order>(std::vector<Order>&);
template void work<Trade>(std::vector<Trade>&);
template void work<Quote>(std::vector<Quote>&);
template void work<Fill>(std::vector<Fill>&);
template void work<Cancel>(std::vector<Cancel>&);
template void work<Position>(std::vector<Position>&);
template void work<Account>(std::vector<Account>&);
template void work<Instrument>(std::vector<Instrument>&);
template void work<Venue>(std::vector<Venue>&);
#ifndef OMIT_EVENT
template void work<Event>(std::vector<Event>&);
#endif
