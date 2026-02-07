#ifndef RS485_GLOBAL_H
#define RS485_GLOBAL_H

#include <QtCore/qglobal.h>

#if defined(RS485_LIBRARY)
#  define RS485_EXPORT Q_DECL_EXPORT
#  define TESTRS485THREAD_EXPORT Q_DECL_EXPORT
#else
#  define RS485_EXPORT Q_DECL_IMPORT
#  define TESTRS485THREAD_EXPORT Q_DECL_IMPORT
#endif

#endif // RS485_GLOBAL_H
