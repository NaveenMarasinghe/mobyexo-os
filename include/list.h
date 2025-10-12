#ifndef __LIST_H__
#define __LIST_H__

#ifndef NULL
#define NULL ((void *)0)
#endif //NULL

#define LIST_HEAD(n, t)\
	struct n {\
		struct t *lh; /*List heade*/\
		struct t *lt; /*List tail*/\
	}

#define LIST_HEAD_TYPE(n)\
        struct n

#define LIST_ENTRY(entry)\
	struct {\
		struct entry *next;\
		struct entry *prev;\
	}

#define LIST_HEAD_INITIALIZER(t)\
	{NULL}

#define LIST_FIRST(head)\
	(head)->lh
	
#define LIST_LAST(head)\
	(head)->lt

#define LIST_INIT(head)\
	LIST_FIRST(head) = NULL;\
	LIST_LAST(head) = NULL;

#define LIST_DUP_ENTRY(src, dst, entries)\
	(dst)->entries.next = (src)->entries.next;\
	(dst)->entries.prev = (src)->entries.prev;


#define LIST_INSERT_HEAD(head, ne, entries)\
        (ne)->entries.next = NULL;\
        (ne)->entries.prev = NULL;\
	if (LIST_FIRST(head) == NULL) {\
		LIST_FIRST(head) = ne;\
		(ne)->entries.next = NULL;\
		(ne)->entries.prev = NULL;\
                LIST_LAST(head) = ne;\
	}\
	else {\
		(ne)->entries.next = LIST_FIRST(head);\
		(ne)->entries.prev = LIST_FIRST(head)->entries.prev;\
		LIST_FIRST(head)->entries.prev = ne;\
		LIST_FIRST(head) = ne;\
	}
	

#define LIST_INSERT_TAIL(head, ne, entries)\
        LIST_INSERT_AFTER(head, LIST_LAST(head), ne, entries);\


#define LIST_INSERT_FRONT(head, ne, entries)\
        LIST_INSERT_BEFORE(head, LIST_FIRST(head), ne, entries)


#define LIST_INSERT_BEFORE(head, e, ne, entries)\
        (ne)->entries.next = NULL;\
        (ne)->entries.prev = NULL;\
        if ((e)) {\
	    (ne)->entries.prev = (e)->entries.prev;\
	    (ne)->entries.next = e;\
	    if ((e)->entries.prev) {((e)->entries.prev)->entries.next = ne;}\
	    (e)->entries.prev = ne;\
	    if(!(ne)->entries.prev) {LIST_FIRST(head) = ne;}\
        }\
        else {\
            e = ne;\
            LIST_LAST(head) = ne;\
        }
	

#define LIST_INSERT_AFTER(head, e, ne, entries)\
        (ne)->entries.next = NULL;\
        (ne)->entries.prev = NULL;\
        if ((e)) {\
	    (ne)->entries.next = (e)->entries.next;\
	    (ne)->entries.prev = e;\
	    if ((e)->entries.next) {((e)->entries.next)->entries.prev = ne;}\
	    (e)->entries.next = ne;\
	    if (!(ne)->entries.next) {LIST_LAST(head) = ne;}\
        }\
        else {\
            e = ne;\
            LIST_FIRST(head) = ne;\
        }


#define LIST_EMPTY(head)\
	(LIST_FIRST(head))?0:1


#define LIST_NEXT(n, entries)\
	(n)->entries.next

#define LIST_PREV(n, entries)\
	(n)->entries.prev

#define LIST_REMOVE_HEAD(head, entries)\
        LIST_REMOVE(head, LIST_FIRST(head), entries)


#define LIST_REMOVE_TAIL(head, entries)\
        LIST_REMOVE(head, LIST_LAST(head), entries)


#define LIST_REMOVE(head, n, entries)\
        if ((n)) {\
	    if ((n)->entries.prev) { ((n)->entries.prev)->entries.next=(n)->entries.next; }\
	    if ((n)->entries.next) { ((n)->entries.next)->entries.prev=(n)->entries.prev; }\
	    if (LIST_FIRST(head) == n) {\
	        if (LIST_LAST(head) == n) {\
                    LIST_FIRST(head)=(n)->entries.next;\
                    LIST_LAST(head)=LIST_FIRST(head);\
                }\
                else {\
                    LIST_FIRST(head)=(n)->entries.next;\
                }\
            }\
            else if (LIST_LAST(head) == n) {\
	        if (LIST_FIRST(head) == n) {\
                    LIST_LAST(head)=(n)->entries.prev;\
                    LIST_FIRST(head)=LIST_LAST(head);\
                }\
                else {\
                    LIST_LAST(head)=(n)->entries.prev;\
                }\
            }\
            (n)->entries.prev = NULL;\
            (n)->entries.next = NULL;\
        }

#define LIST_FOREACH(np, head, entries)\
	for ((np) = LIST_FIRST(head); (np) != NULL; (np) = LIST_NEXT(np, entries))
	

#define LIST_FOREACH_START_AT(np, entries)\
	for (; (np) != NULL; (np) = LIST_NEXT(np, entries))

#endif //__LIST_H__
