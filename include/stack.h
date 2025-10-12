#ifndef __STACK_H__
#define __STACK_H__

#include <list.h>

#define __STK_ENTRY_NAME(T)\
    __##T##_qentry

#define __STK_COUNT_NAME(T)\
    __##T##_qcount

#define STACK_ENTRY(T)\
    LIST_ENTRY(T) __STK_ENTRY_NAME(T);\

#define STACK_ALLOC(T)\
    struct {\
        int __STK_COUNT_NAME(T); /*item count*/\
        LIST_HEAD(,T);\
    }

#define STACK_INIT(q, T)\
    LIST_INIT(q)\
    (q)->__STK_COUNT_NAME(T) = 0\

#define STACK_SIZE(q, T)\
    (q)->__STK_COUNT_NAME(T)

#define STACK_PUSH(q, n, T)\
    LIST_INSERT_TAIL(q, n, __STK_ENTRY_NAME(T));\
    if (n) {(q)->__STK_COUNT_NAME(T)++;}

#define STACK_POP(q, n, T)\
    n = LIST_LAST(q);\
    LIST_REMOVE_TAIL(q, __STK_ENTRY_NAME(T));\
    if (n) {(q)->__STK_COUNT_NAME(T)--;}

#define STACK_PEEK(q, n)\
    n = LIST_LAST(q);

#endif //__STACK__

