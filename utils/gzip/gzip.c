#include <utils/gzip.h>
#include <printk.h>

int gzip_mem_inflate(void *gz_stream, ssize_t len, void *buffer) {
    int ret = 0;
    gz_stream_reader gsr;
    if (!gz_stream_init(&gsr, gz_stream, len)) {
	printk("gz_stream_init");
        ret = -1;
	goto out;
    }
    if (gz_parse_header(&gsr)) {
	printk("gz_parse_header");
        ret = -1;
	goto out;
    }
    ssize_t bs = 0;
    if ((bs = gz_inflate(&gsr, buffer)) < 0) {
        printk("Inflate failed\n");
        ret = -1;
	goto out;
    }
out:
    return ret;
}
	
