#ifndef TYPES_H
#define TYPES_H

#ifndef NULL
#define NULL	0
#endif //NULL

typedef unsigned char		uint8_t;
typedef char		        int8_t;
typedef unsigned short		uint16_t;
typedef short		        int16_t;
typedef unsigned int		uint32_t;
typedef int		        int32_t;
typedef unsigned long long 	uint64_t; 
typedef long long 	        int64_t; 
typedef unsigned long long	size_t;
typedef long long		ssize_t;
typedef long long		off_t;
typedef unsigned long long	pid_t;
typedef int64_t	                timer_t;
typedef uint16_t	        clockid_t;
typedef uint64_t                time_t;

#ifdef LONGMODE
typedef uint64_t addr_t;
#else
typedef uint32_t addr_t;
#endif //LONGMODE

#endif //TYPES_H

