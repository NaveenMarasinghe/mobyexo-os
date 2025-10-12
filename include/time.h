#ifndef __TIME_H__
#define __TIME_H__

#include <types.h>
#include <posix/time.h>


//Jiffy is 1ms
#define JIFFY 1  /*1ms*/
#define SEC2JIFFIES(n)   (((n)*1000)/JIFFY)
#define MSEC2JIFFIES(n)  ((n)/JIFFY)
#define MUSEC2JIFFIES(n) (((n)/1000)/JIFFY)
#define NSEC2JIFFIES(n)  (((n)/1000000)/JIFFY)

#define JIFFIES2SEC(n)   (((n)*JIFFY)/1000)
#define JIFFIES2MSEC(n)  ((n)*JIFFY)
#define JIFFIES2MUSEC(n) (((n)*JIFFY)*1000)
#define JIFFIES2NSEC(n)  (((n)*JIFFY)*1000000)

#define SEC2NSEC(n)      ((n)*1000000000)
#define SEC2MSEC(n)      ((n)*1000)
#define SEC2MUSEC(n)     ((n)*1000000)
#define NSEC2SEC(n)      ((n)/1000000000)
#define NSEC2MSEC(n)     ((n)/1000000)
#define NSEC2MUSEC(n)    ((n)/1000)
#define HZ2NHZ(n)        ((n)/1000000000)
#define HZ2MHZ(n)        ((n)/1000000)
#define HZ2MUHZ(n)       ((n)/1000)

#define EPOCH_YEAR    1970
#define EPOCH_MOTH    1
#define EPOCH_DAY     1

#endif //__TIME_H__

