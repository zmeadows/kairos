#pragma once

#if defined(_MSC_VER)
#  define KAIROS_FORCE_INLINE __forceinline
#  define KAIROS_NOINLINE __declspec(noinline)
#elif defined(__clang__) || defined(__GNUC__)
#  define KAIROS_FORCE_INLINE inline __attribute__((always_inline))
#  define KAIROS_NOINLINE __attribute__((noinline))
#else
#  define KAIROS_FORCE_INLINE inline
#  define KAIROS_NOINLINE
#endif

/*

#if defined(_MSC_VER)
#  if defined(__has_cpp_attribute)
#    if __has_cpp_attribute(msvc::forceinline_calls)
#      define KAIROS_FLATTEN_CALLS [[msvc::forceinline_calls]]
#    else
#      define KAIROS_FLATTEN_CALLS
#    endif
#  else
#    define KAIROS_FLATTEN_CALLS
#  endif

#elif defined(__clang__)
#  if defined(__has_attribute)
#    if __has_attribute(flatten)
#      define KAIROS_FLATTEN_CALLS __attribute__((flatten))
#    else
#      define KAIROS_FLATTEN_CALLS
#    endif
#  else
#    define KAIROS_FLATTEN_CALLS
#  endif

#elif defined(__GNUC__)
#  define KAIROS_FLATTEN_CALLS __attribute__((flatten))

#else
#  define KAIROS_FLATTEN_CALLS
#endif

*/

#define KAIROS_FLATTEN_CALLS
