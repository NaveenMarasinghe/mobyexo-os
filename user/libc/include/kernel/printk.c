#include <printk.h>

#include <util.h>
#include <early_vga_2.h>

void printk(char *fmt, ...) {
    if (!fmt) {
        return;
    }
#ifdef LONGMODE
    callstack_64 c;
    __get_callstack_64__(c);
#else
    callstack_32 c;
    __get_callstack_32__(c);
#endif
    __get_next_arg__(&c);
    uint32_t fc = 0;
    uint8_t  fmt_flag = 0;
    char intstr[UINT64_MAX_DEC_DIGITS + 0x1];
    char *nstr = NULL;
    char x[] = {'\0', '\0'};
    
    for (fc = 0; fmt[fc] != '\0'; fc++) {
        if (fmt[fc] == __FMT_SPEC_PREFIX__) {
            fmt_flag = 1;
        }
        else if (fmt_flag) {
            // Write next value on call stack to console,
            // if we have a valid format specifier. Else
            // write %fmt[fc] to the console (which means
            // we are given an incorrect format specifier.
            addr_t* addr = 0;
            switch (fmt[fc]) {
                case 'i':
                    addr = (addr_t*)__get_next_arg__(&c); 
                    nstr = itoa_dec(*addr, intstr);
                    console_write2(nstr);
                    break;
                case 'u':
                    addr = (addr_t*)__get_next_arg__(&c); 
                    nstr = itoa_dec(*addr, intstr);
                    console_write2(nstr);
                    break;
                case 'l':
                    addr = (addr_t*)__get_next_arg__(&c); 
                    nstr = itoa_dec(*addr, intstr);
                    console_write2(nstr);
                    break;
                case 'x':
                    addr = (addr_t*)__get_next_arg__(&c); 
                    nstr = itoa_hex(*addr, intstr);
                    console_write2(nstr);
                    break;
                case 'p':
                    addr = (addr_t*)__get_next_arg__(&c); 
                    nstr = ptrtoa_hex(*addr, intstr);
                    console_write2("0x");
                    console_write2(nstr);
                    break;
                case 's':
                    addr = (addr_t*)__get_next_arg__(&c); 
                    console_write2((char*)(*addr));
                    break;
                case 'c':
                    addr = (addr_t*)__get_next_arg__(&c); 
                    //console_putchar(*(char*)addr);
                    x[0] = *((char*)addr);
                    console_write2(x);
                    break;
                default:
                    //Write %fmt[fc] to console
                    //console_putchar('%');
                    //console_putchar(fmt[fc]);
                    console_write2("%");
                    x[0] = fmt[fc];
                    console_write2(x);
                    break;
            }
            fmt_flag = 0;
        }
        else {
            switch(fmt[fc]) {
                case '\t':
                    console_write2(__PRINTK_TAB__);
                    break;  
                default:
                    //write fmt[fc] to console
                    //console_putchar(fmt[fc]);
                    x[0] = fmt[fc];
                    console_write2(x);
                    break;
            }
        }
    }
}

