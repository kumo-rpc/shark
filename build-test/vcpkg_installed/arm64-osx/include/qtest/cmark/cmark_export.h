#ifndef CMARK_EXPORT_H
#define CMARK_EXPORT_H

#ifdef CMARK_STATIC_DEFINE
#  define CMARK_EXPORT
#  define CMARK_NO_EXPORT
#else
#  ifndef CMARK_EXPORT
#    ifdef cmark_EXPORTS
#      define CMARK_EXPORT
#    else
#      define CMARK_EXPORT
#    endif
#  endif
#endif

#ifndef CMARK_NO_EXPORT
#  define CMARK_NO_EXPORT
#endif

#endif
