/* the network's arithmetic with AVX2 and FMA: ft8nn_run.h. CMakeLists.txt gives this file the compiler's two options where the
   build is for a 64-bit PC; elsewhere there is nothing here.
   Windows: vectors of 16 bytes there too, for gcc does not align larger ones on that system's stack (its bug 54412);
   CMakeLists.txt keeps the compiler from making larger ones by itself. */
#if defined(__x86_64__) && defined(__AVX2__) && defined(__FMA__)
#ifdef _WIN32
#define NN_VB 16
#else
#define NN_VB 32
#endif
#define NN_NAME ft8nn_avx2
#include "ft8nn_run.h"
#else
typedef int ft8nn_no_avx2;
#endif
