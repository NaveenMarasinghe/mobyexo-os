#ifndef __QUEUE_H__
#define __QUEUE_H__

#include <list.h>

#define __QUE_ENTRY_NAME(T)\
    __##T##_qentry

#define __QUE_COUNT_NAME(T)\
    __##T##_qcount

#define QUEUE_ENTRY(T)\
    LIST_ENTRY(T) __QUE_ENTRY_NAME(T);\

#define QUEUE_ALLOC(T)\
    struct {\
        int __QUE_COUNT_NAME(T); /*item count*/\
        LIST_HEAD(,T);\
    }

#define QUEUE_INIT(q, T)\
    LIST_INIT(q)\
    (q)->__QUE_COUNT_NAME(T) = 0\

#define QUEUE_SIZE(q, T)\
    (q)->__QUE_COUNT_NAME(T)

#define QUEUE_PUSH(q, n, T)\
    LIST_INSERT_TAIL(q, n, __QUE_ENTRY_NAME(T));\
    if (n) {(q)->__QUE_COUNT_NAME(T)++;}

#define QUEUE_POP(q, n, T)\
    n = LIST_FIRST(q);\
    LIST_REMOVE_HEAD(q, __QUE_ENTRY_NAME(T));\
    if (n) {(q)->__QUE_COUNT_NAME(T)--;}

#define QUEUE_PEEK(q, n)\
    n = LIST_FIRST(q);

#endif //__QUEUE__


