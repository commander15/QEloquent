#ifndef QELOQUENT_GLOBAL_H
#define QELOQUENT_GLOBAL_H

#include <QEloquent/config.h>

#include <QtGlobal>

#ifdef QELOQUENT_SHARED
#   ifdef QELOQUENT_BUILD
#       define QELOQUENT_EXPORT Q_DECL_EXPORT
#   else
#       define QELOQUENT_EXPORT Q_DECL_IMPORT
#   endif
#else
#   define QELOQUENT_EXPORT
#endif

namespace QEloquent {}

inline void _qeloquent_init_resources()
{
    static bool loaded = false;
    if (loaded) return;

    Q_INIT_RESOURCE(qeloquent_res);
    loaded = true;
}

#endif // QELOQUENT_GLOBAL_H
