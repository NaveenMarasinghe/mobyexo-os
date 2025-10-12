#ifndef __LAMBDA_H__
#define __LAMBDA_H__

typedef void (*func_t)(void);
typedef uint64_t lid_t;

lid_t lambda_create(func_t f);

#endif //__LAMBDA_H__
