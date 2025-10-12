#ifndef __BOOT_H__
#define __BOOT_H__


/**
 * Set multiboot header flags
 **/

/* This is the header magic for the OS. */
#define	MULTIBOOT_HEADER_MAGIC			0x1BADB002

/* This is the value set by the boot loader in %eax. */
#define	MULTIBOOT_BOOTLDR_MAGIC			0x1BADB002

/* Align modules to 4K Pages. */
#define	MULTIBOOT_MOD_ALIGN_4K			0x00001000

/* Multiboot header aligned to 4K page boundaries. */
#define	MULTIBOOT_HDR_ALIGN_4K			0x00000001

/* Give me memory information. */
#define	MULTIBOOT_MEM_INFO			0x00000002

/* Give me video information. */
#define	MULTIBOOT_VIDEO_INFO			0x00000004

/* Give me kernel cmdline args. */
#define MULTIBOOT_CMDLINE_INFO			0x00000004

/* Is there a complete memory map?  */
#define MULTIBOOT_IS_MEMORY_MAP			0x00000040

/* Is there a video info?  */
#define MULTIBOOT_IS_VIDEO_INFO			0x000000800

/* Video mode types */
#define LINEAR_GRAPHIC_MODE			0x0
#define EGA_TEXT_MODE				0x1
#define VIDEO_WIDTH				0x50
#define VIDEO_HEIGHT				0x28
#define VIDEO_DEPTH				0x0


#ifndef __ASM__

#include <types.h>

/**
 * Multiboot info loaded via %ebx.
 */

struct __multiboot_info__ {
  /* Multiboot info version number */
  uint32_t flags;

  /* Available memory from BIOS */
  uint32_t mem_lower;
  uint32_t mem_upper;

  /* "root" partition */
  uint32_t boot_device;

  /* Kernel command line */
  uint32_t cmdline;

  /* Boot-Module list */
  uint32_t mods_count;
  uint32_t mods_addr;

  uint32_t syms[3];

  /* Memory Mapping buffer */
  uint32_t mmap_length;
  uint32_t mmap_addr;

  /* Drive Info buffer */
  uint32_t drives_length;
  uint32_t drives_addr;

  /* ROM configuration table */
  uint32_t config_table;

  /* Boot Loader Name */
  uint32_t boot_loader_name;

  /* APM table */
  uint32_t apm_table;

  /* Video */
  uint32_t vbe_control_info;
  uint32_t vbe_mode_info;
  uint16_t vbe_mode;
  uint16_t vbe_interface_seg;
  uint16_t vbe_interface_off;
  uint16_t vbe_interface_len;
};

typedef struct __multiboot_info__ multiboot_info_t;

struct __multiboot_header__ {
    uint32_t magic;
    uint32_t flags;
    uint32_t checksum;
    /*Valid only if MULTIBOOT_AOUT_KLUDGE is set*/
    uint32_t header_addr;
    uint32_t load_addr;
    uint32_t load_end_addr;
    uint32_t bss_end_addr;
    uint32_t entry_addr;
    /*Valid only if MULTIBOOT_VIDEO_MODE is set*/
    uint32_t mode_type;
    uint32_t width;
    uint32_t height;
    uint32_t depth;
};

typedef struct __multiboot_header__ multiboot_header_t;

struct __multiboot_mmap_entry__ {
       uint32_t size;
       uint64_t addr;
       uint64_t len;
     #define MULTIBOOT_MEMORY_AVAILABLE              1
     #define MULTIBOOT_MEMORY_RESERVED               2
       uint32_t type;
} __attribute__((packed));

typedef struct __multiboot_mmap_entry__ multiboot_mmap_entry_t;

extern uint32_t multiboot;
static  inline multiboot_header_t* get_multiboot_header() {
    return (multiboot_header_t*) &multiboot;
}

static inline multiboot_info_t* get_multiboot_info() {
  multiboot_info_t *mb = NULL;
  asm volatile("movl %%ebx, %1;" : "=r" (mb) : "r" (mb) : "%ebx");
  return mb;
}

#endif //__ASM__

#endif //__BOOT_H__

