ENTRY(_app_core_start)

SECTIONS
{
        . = 0x9000;
 
	.text :
        {
            *(.text)
        }

        .data :
        {
            *(.data)
        }

        .bss :
        {
	    *(.bss)
        }
}
