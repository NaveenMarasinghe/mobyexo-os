#include <utils/gzip.h>
#include <printk.h>

int gz_stream_init(gz_stream_reader *gsr, void *gz_stream, ssize_t len) {
    int ret = -1;
    unsigned char *stream = (unsigned char*)gz_stream;
    if (!stream)
	goto out;
    gsr->stream_ptr = stream;
    gsr->bits_buff = 0;
    gsr->bit_count = 0;
    gsr->current_byte = 0;
    gsr->stream_length = len;
    if (read_gz_footer(gsr, &(gsr->gzf))) {
	printk("gz_parse_header");
	goto out;
    }
out:
    return ret;
}

int gz_stream_reset(gz_stream_reader *gsr) {
    gsr->bits_buff = 0;
    gsr->bit_count = 0;
    gsr->current_byte = 0;
    return 0;
}

int gz_stream_close(gz_stream_reader *gsr) {
    return gz_stream_reset(gsr); 
}

