ENTRY(_start)

SECTIONS
{
	/* Not used by BDA or EBDA, let's load the kernel here.*/
	. = 0x7E00;

	/* Always load Multiboot header before text segment */
	.text BLOCK(4K) : ALIGN(4K)
	{
		/* .multiboot section is at 0x7E00. Otherwise the bootloader
		 * will not pick it up in the real-mode.*/
		*(.multiboot)
		. = ALIGN(4K);
                /* code in boot16 will be loaded in he page at 0xa000.*/
                . += 8192;
                /* . is now 0xb000*/
                /* This is the real mode Startup-INIT code for bootstrapping AP cores*/
                *(.boot16)
		. = ALIGN(4K);
		/* Kernel starts here */
		*(.kstart)
		*(._page_tbs)
                . = 0x100000; /*If counter not set to 1MiB bad things will happen*/
                *(._long_kernel)
		. = ALIGN(4K);
		/* Long mode switch code page */
		*(._switch_long)
		. = ALIGN(4K);
		/* Text section starts here. */
		*(.text)
		. = ALIGN(4K);
	}

        /* This is the real mode Startup-INIT code for bootstrapping AP cores*/
        /*.boot16 BLOCK(4K) : ALIGN(4K)
        {
                *(.boot16)
        }*/

	/* Initialized read only data*/
	.rodata BLOCK(4K) : ALIGN(4K)
	{
		*(.rodata)
	}

	/* Data segment */
	.data BLOCK(4K) : ALIGN(4K)
	{
		*(.data)
	}
	
	.kinit BLOCK(4K) : ALIGN(4K)
    	{
		tag_kinit_start = ABSOLUTE(.);
		KEEP(*(.kinit))
		tag_kinit_end = ABSOLUTE(.);
	}

	/* bass and kernel bootstrap_stack */
	.bss BLOCK(4K) : ALIGN(4K)
	{
		*(COMMON)
		*(.bss)
		*(.bootstrap_stack)
		/* This is where it ends */
		*(.kend)
	}

}

