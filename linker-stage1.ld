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
        /*. = 0x800000;*/
	/*. = 0x0;*/

	. = SIZEOF_HEADERS;

	.text BLOCK(4K) : ALIGN(4K)
	{
		/* Kernel starts here */
		*(.kstart)
		/* section shared by kernel and user virtual memory mappings */
		KEEP(*(.kernel_umem));
		. = ALIGN(2M);
		/* Text section starts here. */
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
	
	.kinit BLOCK(4K) : ALIGN(4K)
    	{
		PROVIDE(tag_kinit_start = .);
		KEEP(*(.kinit))
		PROVIDE(tag_kinit_end = .);
	} :data

	/* bss and kernel bootstrap_stack */
	.bss BLOCK(4K) : ALIGN(4K)
	{
		*(COMMON)
		*(.bss)
		*(.bootstrap_stack)
		/* This is where it ends */
		*(.kend)
	} :bss

}

