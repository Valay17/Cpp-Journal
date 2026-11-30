/*
This file is not run. It is compiled to an object file and disassembled.

add is a tiny function template, the kind that sits in a hot loop. caller
calls add<int> and returns the result. Without extern template the compiler
has add's body and is free to inline it into caller. With -DUSE_EXTERN the
header says add<int> is built in another file, the body is not instantiated
here, and caller has to emit a call.

-DDECLARED_INLINE adds the inline keyword to add. The standard exempts inline
functions from the suppression an explicit instantiation declaration
causes, so the compiler may still build the body here and inline it.
*/

#ifdef DECLARED_INLINE
#define MAYBE_INLINE inline
#else
#define MAYBE_INLINE
#endif

template<class T>
MAYBE_INLINE T add(T a, T b) { return a + b; }

#ifdef USE_EXTERN
extern template int add<int>(int, int);
#endif

int caller(int a, int b) {
    return add(a, b);
}
