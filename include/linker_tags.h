#ifndef __LINKER_GROUPS_H__
#define __LINKER_GROUPS_H__

#include <util.h>

//typedef void* tag_t;

#define __SYM_REF__(tag,sym) tag_##tag##_sym_##sym

#define __TAG_START__(tag) tag_##tag##_start
#define __TAG_END__(tag) tag_##tag##_end

#define __TAG_BEGIN__(tag) &__TAG_START__(tag)
#define __TAG_LIMIT__(tag) &__TAG_END__(tag)

#define DECL_TAG_BOUNDS(type, tag)	\
extern type __TAG_START__(tag);		\
extern type __TAG_END__(tag)

#define __CREATE_TAG__(tag)		\
	__global(tag_##tag##_start);	\
	__global(tag_##tag##_end)


#define ADD_SYM(tag,sym)				\
    	__CREATE_TAG__(tag);				\
    	static void const * const __SYM_REF__(tag,sym)	\
	__section("."#tag) __used = &sym


#define COUNT_SYMS(tag)				\
	__TAG_LIMIT__(tag) - __TAG_BEGIN__(tag)

#define TAG_ITEM(tag,i)		\
	__TAG_BEGIN__(tag)[i]

#define FOREACH_SYM(tag, ptr)						\
	for (ptr=__TAG_BEGIN__(tag); ptr < __TAG_LIMIT__(tag); ptr++)

#endif //__LINKER_GROUPS_H__

