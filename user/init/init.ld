ENTRY(_start)

PHDRS
{
	headers PT_PHDR PHDRS ;
	text PT_LOAD FILEHDR PHDRS ;
	data PT_LOAD ;
	bss PT_LOAD ;
}

SECTIONS
{
	. = SIZEOF_HEADERS;

	.text BLOCK(4K) : ALIGN(4K)
        {
		*(._start)
		*(.text)
        } :text

        /* Initialized read only data*/
        .rodata BLOCK(4K) : ALIGN(4K)
        {
                *(.rodata)
        } :text

        /* Data segment */
        .data BLOCK(4K) : ALIGN(4K)
        {
                *(.data)
        } :data
        

        /* bss and kernel bootstrap_stack */
        .bss BLOCK(4K) : ALIGN(4K)
        {
                *(COMMON)
                *(.bss)
        } :bss

}

