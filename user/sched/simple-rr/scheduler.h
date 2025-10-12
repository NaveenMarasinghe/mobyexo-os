#ifndef __SCHEDULER_H__
#define __SCHEDULER_H__

#include <syscall_user.h>
#include <signal_user.h>
#include <posix/time.h>
#include <posix/signal.h>
#include <sysv/ucontext.h>
#include <types.h>
#include <lambda.h>

#define STACK_SIZE 4096

#define LAMBDA_READY   0x0
#define LAMBDA_RUNNING 0x1
#define LAMBDA_BLOCKED 0x2
#define LAMBDA_KILLED  0x3

#define CLOCKID CLOCK_REALTIME
#define SIG SIGRTMIN
#define SCHED_CAP 4

#define LAMBDA_CS 0x2b
#define LAMBDA_SS 0x33
#define USER_CR3  0x5c3c000

typedef struct __lambda_t {
    lid_t lid;
    func_t func;
    uint8_t state;
    char *stack; //[4096] __attribute__((aligned(8)));
    struct ucontext_t ctx;
} lambda_t;

typedef struct __scheduler_t {
    lambda_t ready_q[SCHED_CAP];
    char stacks[SCHED_CAP][4096] __attribute__((aligned(8)));
    uint16_t rdy_h;
    uint16_t rdy_t;
    uint16_t nr_lambdas;
    struct ucontext_t *ctx;
    lambda_t *current;
    uint64_t next_lid;
} scheduler_t;

void sigrtmin_handler(int signum, siginfo_t *info, void *v);

int scheduler_create();
lid_t scheduler_add_lambda(func_t f);

#endif //__SCHEDULER_H__

