#ifndef __ELF_H__
#define __ELF_H__

#include <util.h>
#include <types.h>
#include <memory/page.h>
#include <task.h>

#define ELF_PIE 0x01
#define LOCATE_SYSEXIT_SYMS 0x02

typedef unsigned int   elf32_addr_t;
typedef unsigned short elf32_half_t;
typedef unsigned int   elf32_off_t;
typedef unsigned int   elf32_sword_t;
typedef unsigned int   elf32_word_t;

typedef unsigned long long int   elf64_addr_t;
typedef unsigned short           elf64_half_t;
typedef unsigned long long int   elf64_off_t;
typedef unsigned int             elf64_sword_t;
typedef unsigned int             elf64_word_t;
typedef unsigned long long int   elf64_xword_t;
typedef unsigned long long int   elf64_sxword;

struct __elf32_header__;
typedef struct __elf32_header__ elf32_header_t;

struct __elf64_header__;
typedef struct __elf64_header__ elf64_header_t;

struct __elf32_prog_header__;
typedef struct __elf32_prog_header__ elf32_prog_header_t;

struct __elf64_prog_header__;
typedef struct __elf64_prog_header__ elf64_prog_header_t;

struct __elf32_section_header__;
typedef struct __elf32_section_header__ elf32_section_header_t;

struct __elf64_section_header__;
typedef struct __elf64_section_header__ elf64_section_header_t;

struct __elf32_sym__;
typedef struct __elf32_sym__ elf32_sym_t;

struct __elf64_sym__;
typedef struct __elf64_sym__ elf64_sym_t;


//ABI types
#define ELF32      0
#define ELF64      1
#define UNKNOWN    -1
//Data type definitions
#define ET_NONE    0      //No file type
#define ET_REL     1      //Relocatable file
#define ET_EXEC    2      //Executable file
#define ET_DYN     3      //Shared object file
#define ET_CORE    4      //Core file
#define ET_LOPROC  0xff00 //Process-specific
#define ET_HIPROC  0xffff //Process-specific

//Machine type definitions
#define EM_386     3      //Intel 80386
#define EM_X86_64  62     //X86_64 Architecture

//ELF identification table offsets
#define EI_MAG0    0      //File identification
#define EI_MAG1    1      //File identification
#define EI_MAG2    2      //File identification
#define EI_MAG3    3      //File identification
#define EI_CLASS   4      //File class
#define EI_DATA    5      //Data encoding
#define EI_VERSION 6      //File version
#define EI_OSABI   7      //Operating system/ABI identification
#define EI_ABIVERSION 8   //ABI version
#define EI_PAD     9      //Start of padding bytes
#define EI_NIDENT  16     //Size of e_ident[]

//ELF identification value definitions
#define ELFMAG0    0x7f   //Value at MAG0
#define ELFMAG1    'E'    //Value at MAG1
#define ELFMAG2    'L'    //Value at MAG2
#define ELFMAG3    'F'    //Value at MAG3

//ELF class value definitions
#define ELFCLASSNONE   0  //Invalid class
#define ELFCLASS32     1  //32-bit objects
#define ELFCLASS64     2  //64-bit objects

//ELF data type definitions
#define ELFDATANONE    0  //Invalid data encoding
#define ELFDATA2LSB    1  //
#define ELFDATA2MSB    2  //

//ELF version
#define EV_NONE        0
#define EV_CURRENT     1 

#define EI_NIDENT  16

//Program header types
#define PT_NULL     0x0
#define PT_LOAD     0x1
#define PT_DYNAMIC  0x2
#define PT_INTERP   0x3
#define PT_NOTE     0x4
#define PT_SHLIB    0x5
#define PT_PHDR     0x6
#define PT_TLS      0x7
#define PT_LOOS     0x60000000
#define PT_HIOS     0x6fffffff
#define PT_LOPROC   0x70000000
#define PT_HIPROC   0x7fffffff
#define PT_GNU_EH_FRAME   0x6474e550
#define PT_GNU_STACK      0x5474e551
#define PT_GNU_RELO       0x5474e552

//Program header flags
#define PF_X    0x1  //Read, Execute
#define PF_W    0x2  //Read, Write, Execute
#define PF_R    0x4  //Read, Execute

//Section types (sh_types) definitions
#define SHT_NULL        0  //Marks an unused section header
#define SHT_PROGBITS    1  //Contains information defined by the program
#define SHT_SYMTAB      2  //Contains a linker symbol table
#define SHT_STRTAB      3  //Contains a string table
#define SHT_RELA        4  //Contains “Rela” type relocation entries
#define SHT_HASH        5  //Contains a symbol hash table
#define SHT_DYNAMIC     6  //Contains dynamic linking tables
#define SHT_NOTE        7  // Contains note information
#define SHT_NOBITS      8  //Contains uninitialized space; does not occupy any space in the file
#define SHT_REL         9  //Contains “Rel” type relocation entries
#define SHT_SHLIB       10 //Reserved
#define SHT_DYNSYM      11 //Contains a dynamic loader symbol table
#define SHT_LOOS        0x60000000 //Environment-specific use
#define SHT_HIOS        0x6FFFFFFF  
#define SHT_LOPROC      0x70000000 //Processor-specific use
#define SHT_HIPROC      0x7FFFFFFF

//Section flags (sh_flags) definitions
#define SHF_WRITE 0x1  //Section contains writable data
#define SHF_ALLOC 0x2  //Section is allocated in memory image of program
#define SHF_EXECINSTR 0x4       //Section contains executable instructions
#define SHF_MASKOS 0x0F000000   //Environment-specific use
#define SHF_MASKPROC 0xF0000000 //Processor-specific use

struct __elf32_header__  {
    unsigned char    e_ident[EI_NIDENT];
    elf32_half_t     e_type;
    elf32_half_t     e_machine;
    elf32_word_t     e_version;
    elf32_addr_t     e_entry;
    elf32_off_t      e_phoff;
    elf32_off_t      e_shoff;
    elf32_word_t     e_flags;
    elf32_half_t     e_ehsize;
    elf32_half_t     e_phentsize;
    elf32_half_t     e_phnum;
    elf32_half_t     e_shentsize;
    elf32_half_t     e_shnum;
    elf32_half_t     e_shstrndx;
} __attribute__((packed, aligned(4))); 

struct __elf64_header__  {
    unsigned char    e_ident[EI_NIDENT];
    elf64_half_t     e_type;
    elf64_half_t     e_machine;
    elf64_word_t     e_version;
    elf64_addr_t     e_entry;
    elf64_off_t      e_phoff;
    elf64_off_t      e_shoff;
    elf64_word_t     e_flags;
    elf64_half_t     e_ehsize;
    elf64_half_t     e_phentsize;
    elf64_half_t     e_phnum;
    elf64_half_t     e_shentsize;
    elf64_half_t     e_shnum;
    elf64_half_t     e_shstrndx;
} __attribute__((packed, aligned(8))); 

struct __elf32_prog_header__{
    elf32_word_t    p_type;
    elf32_off_t	    p_offset;
    elf32_addr_t    p_vaddr;
    elf32_addr_t    p_paddr;
    elf32_word_t    p_filesz;
    elf32_word_t    p_memsz;
    elf32_word_t    p_flags;
    elf32_word_t    p_align;
} __attribute__((packed, aligned(4)));

struct __elf64_prog_header__ {
    elf64_word_t    p_type;
    elf64_word_t    p_flags;
    elf64_off_t	    p_offset;
    elf64_addr_t    p_vaddr;
    elf64_addr_t    p_paddr;
    elf64_xword_t   p_filesz;
    elf64_xword_t   p_memsz;
    elf64_xword_t   p_align;
} __attribute__((packed, aligned(8)));

struct __elf32_section_header__ {
    elf32_word_t   sh_name;
    elf32_word_t   sh_type;
    elf32_word_t   sh_flags;
    elf32_addr_t   sh_addr;
    elf32_off_t    sh_offset;
    elf32_word_t   sh_size;
    elf32_word_t   sh_link;
    elf32_word_t   sh_info;
    elf32_word_t   sh_addralign;
    elf32_word_t   sh_entsize;
} __attribute__((packed, aligned(4)));

struct __elf64_section_header__ {
    elf64_word_t   sh_name;
    elf64_word_t   sh_type;
    elf64_xword_t  sh_flags;
    elf64_addr_t   sh_addr;
    elf64_off_t    sh_offset;
    elf64_xword_t  sh_size;
    elf64_word_t   sh_link;
    elf64_word_t   sh_info;
    elf64_xword_t  sh_addralign;
    elf64_xword_t  sh_entsize; 
} __attribute__((packed, aligned(8)));

struct __elf32_sym__ {
    elf32_word_t st_name;     //Symbol name
    elf32_addr_t st_value;    //Symbol value
    elf32_word_t st_size;     //Size of object (e.g., common)
    uint8_t st_info;          //Type and Binding attributes
    uint8_t st_other;         //Reserved
    elf32_half_t st_shndx;    //Section table index
} __attribute__((packed, aligned(4)));

struct __elf64_sym__ {
    elf64_word_t st_name;     //Symbol name
    uint8_t st_info;          //Type and Binding attributes
    uint8_t st_other;         //Reserved
    elf64_half_t st_shndx;    //Section table index
    elf64_addr_t st_value;    //Symbol value
    elf64_xword_t st_size;    //Size of object (e.g., common)
} __attribute__((packed, aligned(8)));


inline elf32_header_t* get_elf32_header(void *mem){
   return (elf32_header_t*)mem;
}

inline elf64_header_t* get_elf64_header(void *mem){
   return (elf64_header_t*)mem;
}

inline elf32_prog_header_t* get_elf32_prog_header(elf32_header_t *hdr, void *mem){
   if (!hdr->e_phoff)
       return NULL;
   return (elf32_prog_header_t*)((char*)mem + hdr->e_phoff);
}

inline elf32_section_header_t* get_elf32_section_header(elf32_header_t *hdr, void *mem){
   if (!hdr->e_shoff)
       return NULL;
   return (elf32_section_header_t*)((char*)mem + hdr->e_shoff);
}

inline elf64_prog_header_t* get_elf64_prog_header(elf64_header_t *hdr, void *mem){
   if (!hdr->e_phoff)
       return NULL;
   return (elf64_prog_header_t*)((char*)mem + hdr->e_phoff);
}

inline elf64_section_header_t* get_elf64_section_header(elf64_header_t *hdr, void *mem){
   if (!hdr->e_shoff)
       return NULL;
   return (elf64_section_header_t*)((char*)mem + hdr->e_shoff);
}


inline int get_elf_class(void *mem) {
   uint8_t *e_ident = (uint8_t*)mem;
   if (e_ident[EI_CLASS] == ELFCLASS64)
       return 1;
   else if (e_ident[EI_CLASS] == ELFCLASS32)
       return 0;
   else
       return -1;
}

inline int is_elf_object(void *mem) {
   uint8_t *e_ident = (uint8_t*)mem;
   if (e_ident[EI_MAG0] == ELFMAG0 && e_ident[EI_MAG1] == ELFMAG1 &&
       e_ident[EI_MAG2] == ELFMAG2 && e_ident[EI_MAG3] == ELFMAG3)
       return 1;
   else
       return 0;
}

inline unsigned long long get_page_addr(unsigned long long vaddr) {
    return vaddr & PAGE_SIZE;
}

inline uint8_t is_elf64_bss(elf64_word_t type, elf64_xword_t flags) {
    if ((type == SHT_NOBITS) && 
        ((flags & (SHF_ALLOC | SHF_WRITE)) == (SHF_ALLOC | SHF_WRITE))) {
        return 1;
    }
    return 0;
}

inline uint8_t is_elf32_bss(elf32_word_t type, elf32_word_t flags) {
    if ((type == SHT_NOBITS) && 
        ((flags & (SHF_ALLOC | SHF_WRITE)) == (SHF_ALLOC | SHF_WRITE))) {
        return 1;
    }
    return 0;
}

inline uint8_t is_elf64_data(elf64_word_t type, elf64_xword_t flags) {
    if ((type == SHT_PROGBITS) && 
        ((flags & (SHF_ALLOC | SHF_WRITE)) == (SHF_ALLOC | SHF_WRITE))) {
        return 1;
    }
    return 0;
}

inline uint8_t is_elf32_data(elf32_word_t type, elf32_word_t flags) {
    if ((type == SHT_PROGBITS) && 
        ((flags & (SHF_ALLOC | SHF_WRITE)) == (SHF_ALLOC | SHF_WRITE))) {
        return 1;
    }
    return 0;
}

inline uint8_t is_elf64_interp(elf64_word_t type, elf64_xword_t flags) {
    if ((type == SHT_PROGBITS) && 
        (((flags & (SHF_ALLOC)) == (SHF_ALLOC)) | (flags == 0))) {
        return 1;
    }
    return 0;
}

inline uint8_t is_elf32_interp(elf32_word_t type, elf32_word_t flags) {
    if ((type == SHT_PROGBITS) && 
        (((flags & (SHF_ALLOC)) == (SHF_ALLOC)) | (flags == 0))) {
        return 1;
    }
    return 0;
}

inline uint8_t is_elf64_text(elf64_word_t type, elf64_xword_t flags) {
    if ((type == SHT_PROGBITS) && 
        ((flags & (SHF_ALLOC | SHF_EXECINSTR)) == (SHF_ALLOC | SHF_EXECINSTR))) {
        return 1;
    }
    return 0;
}

inline uint8_t is_elf32_text(elf32_word_t type, elf32_word_t flags) {
    if ((type == SHT_PROGBITS) && 
        ((flags & (SHF_ALLOC | SHF_EXECINSTR)) == (SHF_ALLOC | SHF_EXECINSTR))) {
        return 1;
    }
    return 0;
}

inline uint8_t is_elf64_strtab(elf64_word_t type, elf64_xword_t flags) {
    if ((type == SHT_STRTAB) && (flags == 0)) {
        return 1;
    }
    return 0;
}

inline uint8_t is_elf32_strtab(elf32_word_t type, elf32_word_t flags) {
    if ((type == SHT_STRTAB) && (flags == 0)) {
        return 1;
    }
    return 0;
}

inline uint8_t is_elf64_symtab(elf64_word_t type, elf64_xword_t flags) {
    if ((type == SHT_SYMTAB) &&
        (((flags & (SHF_ALLOC)) == (SHF_ALLOC)) | (flags == 0))) {
        return 1;
    }
    return 0;
}

inline uint8_t is_elf32_symtab(elf32_word_t type, elf32_word_t flags) {
    if ((type == SHT_SYMTAB) &&
        (((flags & (SHF_ALLOC)) == (SHF_ALLOC)) | (flags == 0))) {
        return 1;
    }
    return 0;
}

void* map_object(int fd, off_t offset, size_t size, int flags);
void elf64_iterate_phdr(elf64_header_t *hdr, elf64_prog_header_t *phdr);
void elf32_iterate_phdr(elf32_header_t *hdr, elf32_prog_header_t *phdr);

int elf32_load(void *mem, elf32_header_t *hdr, elf32_prog_header_t *phdr, 
               task_t *task, uint8_t flags);
int elf64_load(void *mem, elf64_header_t *hdr, elf64_prog_header_t *phdr, 
               task_t *task, uint8_t flags);

int elf64_locate_sym(elf64_header_t *hdr, void *mem, char* name, addr_t *addr);

struct elf_info {
    int      type;
    void*    hdr;
    void*    phdr;
};

struct elf_info elf_probe_bin (void *mem);


#endif //__ELF_H__

