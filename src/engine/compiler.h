#pragma once

#if defined(_MSC_VER)
    #define KAIROS_FORCE_INLINE __forceinline
    #define KAIROS_NOINLINE __declspec(noinline)
#elif defined(__clang__) || defined(__GNUC__)
    #define KAIROS_FORCE_INLINE inline __attribute__((always_inline))
    #define KAIROS_NOINLINE __attribute__((noinline))
#else
    #define KAIROS_FORCE_INLINE inline
    #define KAIROS_NOINLINE
#endif
