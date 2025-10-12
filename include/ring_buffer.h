#ifndef __RING_BUFFER_H__
#define __RING_BUFFER_H__

#include <types.h>
#include <malloc.h>
#include <printk.h>

#define DEFINE_RING_BUFFER(T)\
\
typedef struct __ring_buffer_##T##__ ring_buffer_##T;\
\
typedef void (*ring_buffer_iter_callback)(T*);\
\
struct __ring_buffer_##T##__ {\
    size_t size;\
    size_t count;\
    T *buffer;\
    size_t head;\
    size_t tail;\
    int (*is_empty)(ring_buffer_##T*);\
    int (*push)(ring_buffer_##T*, T*);\
    T* (*pop)(ring_buffer_##T*);\
    T* (*peek_head)(ring_buffer_##T*);\
    T* (*peek_tail)(ring_buffer_##T*);\
    size_t (*item_count)(ring_buffer_##T*);\
    void (*iterate)(ring_buffer_##T*, ring_buffer_iter_callback c);\
};\
\
static inline size_t item_count(ring_buffer_##T *h){\
    return h->item_count(h);\
}\
\
size_t ring_buffer_item_count_##T(ring_buffer_##T *h){\
    return h->count;\
}\
\
static inline int is_empty(ring_buffer_##T *h){\
    return h->is_empty(h);\
}\
int  ring_buffer_empty_##T(ring_buffer_##T *h) {\
    return (h->head == h->tail)?1:0;\
}\
\
static inline int push(ring_buffer_##T *h, T *v) {\
    return h->push(h, v);\
}\
int ring_buffer_push_##T(ring_buffer_##T *h, T *v) {\
    if (h->size > h->count) {\
	h->tail = (h->tail + 1)%h->size;\
	h->buffer[h->tail] = *v;\
	h->count++;\
	return 0;\
    }\
    else{\
	return -1;\
    }\
}\
\
static inline void iterate(ring_buffer_##T *h, ring_buffer_iter_callback c) {\
    h->iterate(h, c);\
}\
void ring_buffer_iterate_##T(ring_buffer_##T *h, ring_buffer_iter_callback c) {\
    size_t count = 0;\
    for (; count < h->count; count++) {\
	if (c) {\
	    c(&(h->buffer[(h->head+count)%h->size]));\
	}\
	else {\
	    break;\
	}\
    }\
}\
\
static inline T* pop(ring_buffer_##T *h){\
    return h->pop(h);\
}\
T* ring_buffer_pop_##T(ring_buffer_##T *h) {\
    if (h->count > 0) {\
	T *v = &(h->buffer[h->head]);\
	h->head = (h->head + 1)%h->size;\
	h->count--;\
	return v;\
    }\
    else {\
	return NULL;\
    }\
}\
\
static inline T* peek_head(ring_buffer_##T *h) {\
    return h->peek_head(h);\
}\
\
T* ring_buffer_peek_head_##T(ring_buffer_##T *h) {\
    if (h->count > 0) {\
	T* v = &(h->buffer[h->head]);\
	return v;\
    }\
    else {\
	return NULL;\
    }\
}\
\
static inline T* peek_tail(ring_buffer_##T *h) {\
    return h->peek_tail(h);\
}\
\
T* ring_buffer_peek_tail_##T(ring_buffer_##T *h) {\
    if (h->count > 0) {\
	T* v = &(h->buffer[h->tail]);\
	return v;\
    }\
    else {\
	return NULL;\
    }\
}\
\
/*ring_buffer_##T bss_rb;*/\
\
ring_buffer_##T* new_ring_buffer_##T(ring_buffer_##T *b, T *buff, size_t s) {\
    ring_buffer_##T *rb = NULL;\
    if (b)\
    rb = b;\
    else\
    rb = (ring_buffer_##T*)kmalloc(sizeof(ring_buffer_##T));\
    rb->is_empty = ring_buffer_empty_##T;\
    rb->push = ring_buffer_push_##T;\
    rb->pop = ring_buffer_pop_##T;\
    rb->peek_head = ring_buffer_peek_head_##T;\
    rb->peek_tail = ring_buffer_peek_tail_##T;\
    rb->iterate = ring_buffer_iterate_##T;\
    rb->item_count = ring_buffer_item_count_##T;\
    rb->size = s;\
    rb->count = 0;\
    rb->buffer = buff;\
    rb->head = 0;\
    rb->tail = -1;\
    return rb;\
}

#define ring_buffer(T)\
    ring_buffer_##T

#define new_ring_buffer(T, rb_ptr, buf, size)\
    new_ring_buffer_##T(rb_ptr, buf, size)

//This is not working when tail wraps around...
#define RING_BUFFER_ITEM_FROM_TAIL_OFFSET(rb_ptr, offset)\
    ((rb_ptr->tail + 1)  >= offset)?\
    (rb_ptr->buffer[((rb_ptr->tail + 1) - offset)%rb_ptr->size]):\
    (rb_ptr->buffer[(rb_ptr->size - (offset - (rb_ptr->tail + 1)))%rb_ptr->size])

#define RING_BUFFER_ITEM_FROM_HEAD_OFFSET(rb_ptr, offset)\
    (rb_ptr->buffer[(rb_ptr->head + offset)%rb_ptr->size])

#define RING_BUFFER_FOR(rb_ptr, c)\
    for (c=0; c < rb_ptr->count; c++) 

#endif //__RING_BUFFER_H__


