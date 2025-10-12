#include <cpuid.h>
#include <msr.h>
#include <util.h>
#include <types.h>
#include <printk.h>

cpuid_t cpuid_obj;

static int _longmode_supported(cpuid_t *id){
    int long_mode_bit = 1 << 29;
    if(id->long_mode_probe & long_mode_bit){
      return 1;
    }
    // not supported
    return 0;
}

int check_longmode(){
   int supported = cpuid_supported();	
   if(supported){
     // check if long mode is supported
     // we first need to test if cpuid extensions are available
     if(cpuid_obj.max_ext_func_leaf < 0x80000001){
       printk("cpuid Long (64bit) mode probe not supported on this CPU -- No CPUID extensions found.\n");
       return -1;
     } else if(!_longmode_supported(&cpuid_obj)) {
       printk("cpuid Long (64bit) mode probe not supported on this CPU\n");
       return -1;
     } else{
       printk("Long (64bit) mode support detected...\n");
     } 
   } else {
     printk("cpuid is not supprted\n");
     return -1;
   }
   return 0;
}

int cpuid(const void *obj) {
    if (!cpuid_supported()) {
	printk("cpuid is not supprted\n");
	return -1;
    }
    cpuid_t *id = ((cpuid_module_data_t*)obj)->id;
    read_vendor_string(id);
    read_cpu_info(id);
    read_cache_tlb_flags(id);
    read_addr_sizes(id);
    read_longmode_info(id);
    read_invariant_tsc(id);
    read_tsc_bclk_ratio(id);
    read_core_frequency(id);
    // check if long mode is available via cpuid
    check_longmode();
    printk("Processor detected...\n");
    printk("Vendor:    %s\n", id->vendor);
    printk("Model:     0x%x\n", GET_CPU_MODEL((*id)));
    printk("Family:    0x%x\n", GET_CPU_FAMILY((*id)));
    printk("Type:      0x%x\n", GET_CPU_TYPE((*id)));
    printk("Stepping:  0x%x\n", GET_CPU_STEPPING((*id)));
    printk("MAXPHYADDR: %i\n", GET_MAXPHYADDR((*id)));
    if (APIC_DETECTED((*id))) {
	printk("APIC: xAPIC\n");
    }
    if (x2APIC_DETECTED((*id))) {
	printk("APIC: x2APIC\n");
    }
    return 0;
}

ADD_CPUID_MODULE(cpuid, &cpuid_obj);
