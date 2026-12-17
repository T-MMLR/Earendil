
#ifndef EARENDIL_API_H
#define EARENDIL_API_H

#ifdef EARENDIL_STATIC_DEFINE
#  define EARENDIL_API
#  define EARENDIL_NO_EXPORT
#else
#  ifndef EARENDIL_API
#    ifdef Earendil_EXPORTS
        /* We are building this library */
#      define EARENDIL_API __attribute__((visibility("default")))
#    else
        /* We are using this library */
#      define EARENDIL_API __attribute__((visibility("default")))
#    endif
#  endif

#  ifndef EARENDIL_NO_EXPORT
#    define EARENDIL_NO_EXPORT __attribute__((visibility("hidden")))
#  endif
#endif

#ifndef EARENDIL_DEPRECATED
#  define EARENDIL_DEPRECATED __attribute__ ((__deprecated__))
#endif

#ifndef EARENDIL_DEPRECATED_EXPORT
#  define EARENDIL_DEPRECATED_EXPORT EARENDIL_API EARENDIL_DEPRECATED
#endif

#ifndef EARENDIL_DEPRECATED_NO_EXPORT
#  define EARENDIL_DEPRECATED_NO_EXPORT EARENDIL_NO_EXPORT EARENDIL_DEPRECATED
#endif

/* NOLINTNEXTLINE(readability-avoid-unconditional-preprocessor-if) */
#if 0 /* DEFINE_NO_DEPRECATED */
#  ifndef EARENDIL_NO_DEPRECATED
#    define EARENDIL_NO_DEPRECATED
#  endif
#endif

#endif /* EARENDIL_API_H */
