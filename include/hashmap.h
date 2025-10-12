#ifndef __HASH_MAP_H__
#define __HASH_MAP_H__

#include <list.h>

#define DECL_HASHMAP(T)\
    struct T##_ht{\
        LIST_HEAD_TYPE(T##_ht_head)* T##_buckets;\
    };\
    typedef struct T##_ht T;


#define DEFN_HASHMAP(kT, vT, T)\
    unsigned int T##_size = 16;\
    struct T##_ht_pair {\
        kT key;\
        vT val;\
        /*Add a list entry heare*/\
        LIST_ENTRY(T##_ht_pair) T##_entry;\
    };\
    typedef struct T##_ht_pair T##_pair;\
\
    LIST_HEAD(T##_ht_head, T##_ht_pair);\
\
    static inline void init_pair_##T (struct T##_ht_pair *name, kT k, vT v) {\
        name->key = k;\
        name->val = v;\
    }\
\
    static inline void init_hashmap_##T (struct T##_ht *name) {\
        (name)->T##_buckets = (LIST_HEAD_TYPE(T##_ht_head)*)kmalloc(sizeof(LIST_HEAD_TYPE(T##_ht_head)) * T##_size);\
    }\
\
    static inline int put_hashmap_##T (struct T##_ht *name, struct T##_ht_pair *pair) {\
        T##_pair *p = NULL;\
        LIST_FOREACH(p, &((name)->T##_buckets[(pair)->key%T##_size]), T##_entry) {\
            if ((pair)->key == (p)->key) {\
                return -1;\
            }\
        }\
        LIST_INSERT_TAIL(&((name)->T##_buckets[(pair)->key%T##_size]), pair, T##_entry);\
        return 0;\
    }\
\
    static inline void get_hashmap_##T (struct T##_ht *name, kT k, vT *v) {\
        T##_pair *p = NULL;\
        LIST_FOREACH(p, &((name)->T##_buckets[k%T##_size]), T##_entry) {\
            if (k == (p)->key) {\
                *v = ((p)->val);\
                break;\
            }\
        }\
    }\
\
    static inline void remove_hashmap_##T (struct T##_ht *name, kT k, struct T##_ht_pair **pair) {\
        T##_pair *p = NULL;\
        LIST_FOREACH(p, &((name)->T##_buckets[k%T##_size]), T##_entry) {\
            if (k == (p)->key) {\
                *pair = p;\
                LIST_REMOVE(&((name)->T##_buckets[k%T##_size]), p, T##_entry);\
            }\
        }\
    }\

#endif //__HASH_MAP_H__

