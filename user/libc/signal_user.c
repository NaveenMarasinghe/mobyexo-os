#include <signal_user.h>

struct sigaction acttbl[NR_SIGNALS];

sighandler_t signal(int signum, sighandler_t handler) {
    sighandler_t ret = NULL;
    if (signum >=0 && signum < NR_SIGNALS) {
        acttbl[signum].sa_handler = handler;
        acttbl[signum].sa_flags = 0;
        acttbl[signum].sa_sigaction = NULL;
        ret = handler;
    }
    return ret;
}

int sigaction(int signum, const struct sigaction *act,
              struct sigaction *oldact) {
    int ret = 0;
    if (signum >=0 && signum < NR_SIGNALS) {
        if (oldact) {
            oldact->sa_handler = acttbl[signum].sa_handler;
            oldact->sa_flags = acttbl[signum].sa_flags;
            oldact->sa_sigaction = acttbl[signum].sa_sigaction;
        }
        if (act) {
            acttbl[signum].sa_handler = act->sa_handler;
            acttbl[signum].sa_flags = act->sa_flags;
            acttbl[signum].sa_sigaction = act->sa_sigaction;
        }
    }
    else {
        ret = -1;
    }
    return ret;
}

