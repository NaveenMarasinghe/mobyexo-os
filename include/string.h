#ifndef STRING_H
#define STRING_H
#include <types.h>

inline size_t strlen(const char* str) {
	size_t ret = 0;
	while ( str[ret] != 0 )
		ret++;
	return ret;
}

inline char* strcpy(const char* src, char* dst) {
	size_t slen = strlen(src);
	/*Include \0*/
	for (size_t i=0; i<=slen; i++) {
		dst[i] = src[i];
	}
	return dst;
}

inline int strcmp(const char* str1, const char* str2) {
	size_t slen1 = strlen(str1);
	size_t slen2 = strlen(str2);
	if (slen1 != slen2)
		return -1;
	for (size_t i=0; i<slen1; i++) {
		if (str1[i] != str2[i])
			return -1;
	}
	return 0;
}

inline int strncmp(const char* str1, const char* str2, size_t n) {
	for (size_t i=0; i<n; i++) {
		if (str1[i] != str2[i])
			return -1;
	}
	return 0;
}

#endif //STRING_H
