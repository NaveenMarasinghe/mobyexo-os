#ifndef __POSIX_SIGNAL_H__
#define __POSIX_SIGNAL_H__


#define SA_SIGINFO   0x1


union sigval {             /* Data passed with notification */
    int     sival_int;     /* Integer value */
    void   *sival_ptr;     /* Pointer value */
};

struct sigevent {
    int          sigev_notify; /* Notification method */
    int          sigev_signo;  /* Notification signal */
    union sigval sigev_value;  /* Data passed with notification */
    /* 
     * Function used for thread notification (SIGEV_THREAD) 
     */
    void       (*sigev_notify_function) (union sigval);

    void *sigev_notify_attributes;
                /*Attributes for notification thread (SIGEV_THREAD)*/
    pid_t sigev_notify_thread_id;  
                /* ID of thread to signal (SIGEV_THREAD_ID)*/
};

struct siginfo_t;
typedef struct siginfo_t siginfo_t;
struct siginfo_t {
    int si_signo;  /*Signal number.*/
    int si_code;   /*Signal code.*/
    int si_errno;  /*If non-zero, an errno value associated with
                        this signal, as described in <errno.h>.*/
    //pid_t si_pid;    /*Sending process ID.*/
    //uid_t si_uid;    /*Real user ID of sending process.*/
    void *si_addr;   /*Address of faulting instruction.*/
    int   si_status; /*Exit value or signal.*/
    long  si_band;   /*Band event for SIGPOLL.*/
    union sigval si_value;    /*si_value  Signal value.*/
};


struct sigaction {
    void   (*sa_handler)(int);    /*Pointer to a signal-catching function*/
    //sigset_t sa_mask;           /*Set of signals to be blocked during execution*/
    int      sa_flags;            /*Special flags*/
    void   (*sa_sigaction)(int, siginfo_t *, void *); /*Pointer to a signal-catching function*/
};

typedef void (*sighandler_t)(int);
sighandler_t signal(int signum, sighandler_t handler);

int sigaction(int signum, const struct sigaction *act,
              struct sigaction *oldact);

#endif //__POSIX_SIGNAL_H__

