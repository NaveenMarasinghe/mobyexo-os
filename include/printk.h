#ifndef __PRINTK_H__
#define __PRINTK_H__

#include <util.h>

#define __FMT_SPEC_PREFIX__	'%'
#define __ESCAPE_CHAR__		'\\'
#define __PRINTK_TAB__		"        "

void printk(char *fmt, ...);

#endif //__PRINTK_H__

