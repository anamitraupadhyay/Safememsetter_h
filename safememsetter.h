#ifndef SAFEMEMSETTER_H
#define SAFEMEMSETTER_H

#include <stddef.h> // Required for size_t and NULL

/* Enable C11 bounds-checking interfaces (for memset_s) if supported */
#if defined(__STDC_LIB_EXT1__)
#ifndef __STDC_WANT_LIB_EXT1__
#define __STDC_WANT_LIB_EXT1__ 1
#endif
#endif

/* Enable glibc extensions for explicit_bzero */
#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE 1
#endif

#include <string.h>

/* Windows includes - strictly limited to prevent bloat */
#if defined(_WIN32)
  #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
  #endif
  #include <windows.h>
#endif

static inline void safememsetter(void *ptr, size_t size) {
    if (ptr == NULL || size == 0) return;

#if defined(_WIN32)
    SecureZeroMemory(ptr, size);

#elif defined(__APPLE__) || defined(__linux__) || defined(__OpenBSD__) || defined(__NetBSD__) || defined(__FreeBSD__) || defined(__DragonFly__)
    /* explicit_bzero is supported on glibc 2.25+, most BSDs, and macOS 10.15+ */
    explicit_bzero(ptr, size);

#elif defined(__STDC_LIB_EXT1__)
    memset_s(ptr, size, 0, size);

#else
    /* FALLBACK: Volatile Cast Trick + Memory Barrier */
    volatile unsigned char *v_ptr = (volatile unsigned char *)ptr;
    while (size--) {
        *v_ptr++ = 0;
    }
    
    /* * Force the compiler to assume memory has been modified.
     * This prevents aggressive LTO from stripping the volatile loop.
     */
    #if defined(__GNUC__) || defined(__clang__)
        __asm__ __volatile__("" : : "r"(ptr) : "memory");
    #endif

#endif
}

#endif // SAFEMEMSETTER_H
