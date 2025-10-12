#include <utils/gzip.h>
#include <malloc.h>
#include <printk.h>

int byte_count = 0;

int crc_table_computed = 0;
unsigned int crc_table[256];


int get_gz_header_crc(gz_stream_reader *gsr, gz_header *gzhp, unsigned short *crcp) {
    int ret = 0;
    if (!(gzhp && crcp && gsr)) {
        ret = -1;
        goto out;
    }
    if (gzhp->flg & FHCRC) {
	if (gz_stream_read_bytes(gsr, 2, (unsigned char*)crcp)) {
            ret = -1;
            goto out;
        }
        byte_count += 2;
    } 
out:
    return ret;
}

int get_comment(gz_stream_reader *gsr, gz_header *gzhp, unsigned char **comment) {
    int ret = 0;
    unsigned int counter = 0;
    if (!(gzhp && gsr)) {
        ret = -1;
        goto out;
    }
    if (gzhp->flg & FCOMMENT) {
        unsigned char c=0;
        gz_stream_state gss;
        gz_stream_save_state(gsr, &gss);
        while(1) {
            if (gz_stream_read_bytes(gsr, 1, &c)) {
                ret = -1;
                goto out;
            }
            counter++;
            if (c == 0)
                break;
        }
        unsigned char *_comment = (unsigned char *)kmalloc(counter);
        if (!_comment) {
            ret = -1;
            goto out;
        }
        //restore stream reader to previous state
        gz_stream_restore_state(gsr, &gss);
        gz_stream_read_bytes(gsr, counter, _comment);
        *comment = _comment;
    }
out:
    return ret;
}

int get_original_fname(gz_stream_reader *gsr, gz_header *gzhp, unsigned char **name) {
    int ret = 0;
    unsigned int counter = 0;
    if (!(gzhp && gsr)) {
        ret = -1;
        goto out;
    }
    if (gzhp->flg & FNAME) {
        unsigned char c=0;
        gz_stream_state gss;
        gz_stream_save_state(gsr, &gss);
        while(1) {
	    if (gz_stream_read_bytes(gsr, 1, &c)) {
                ret = -1;
                goto out;
            }
            counter++;
            if (c == 0)
                break;
        }
        unsigned char *_name = (unsigned char*)kmalloc(counter);
        if (!_name) {
            ret = -1;
            goto out;
        }
        //restore stream reader to previous state
        gz_stream_restore_state(gsr, &gss);
        gz_stream_read_bytes(gsr, counter, _name);
        *name = _name;
    }
    else {
        ret = -1;
        goto out;
    }
out:
    return ret;
}

int get_extra_field(gz_stream_reader *gsr, gz_header *gzhp,  extra_field *efld) {
    int ret = 0;
    if (!(gzhp && efld && gsr)) {
        ret = -1;
        goto out;
    }
    if (gzhp->flg & FEXTRA) {
	if (gz_stream_read_bytes(gsr, sizeof(extra_field), 
		             (unsigned char*)efld)) {
            ret = -1;
            goto out;
        }
        byte_count += sizeof( extra_field);
        unsigned char *xbuff = (unsigned char*)kmalloc(efld->xlen+1);
        xbuff[efld->xlen] = 0;
	if (gz_stream_read_bytes(gsr, efld->xlen, xbuff)) {
            ret = -1;
            goto out;
        } 
        byte_count += efld->xlen;
        efld->data = xbuff;
        _dump_extra_field(efld);
    }
    else {
        ret = -1;
        goto out;
    }
out:
    return ret;
}

int read_gz_header(gz_stream_reader *gsr, gz_header *gzhp) {
    int ret = 0;
    if (gz_stream_read_bytes(gsr, sizeof(gz_header), (unsigned char*)gzhp) < 0) {
        ret = -1;
        goto out;
    } 
    byte_count += sizeof( gz_header);
    //_dump_gz_header(gzhp);
out:
    return ret;
}

int read_gz_footer(gz_stream_reader *gsr, gz_footer *gzfp) {
    int ret = 0;
    unsigned char* strm_ptr = NULL;
    if (!(strm_ptr = gz_stream_get_pointer_at(gsr, gsr->stream_length - 8))) {
        ret = -1;
        goto out;
    } 
    memcpy((char*)gzfp, (char*)strm_ptr, 8);
    //_dump_gz_header(gzhp);
out:
    return ret;
}

void make_crc_table(void){
    unsigned int c;
    int n, k;
    for (n = 0; n < 256; n++) {
	c = (unsigned int) n;
	for (k = 0; k < 8; k++) {
	    if (c & 1) {
		c = 0xedb88320L ^ (c >> 1);
	    } else {
		c = c >> 1;
	    }
	}
	crc_table[n] = c;
    }
    crc_table_computed = 1;
}

unsigned int update_crc(unsigned int crc, unsigned char *buf, int len)
{
    unsigned int c = crc ^ 0xffffffffL;
    int n;

    if (!crc_table_computed)
	make_crc_table();
    for (n = 0; n < len; n++) {
	c = crc_table[(c ^ buf[n]) & 0xff] ^ (c >> 8);
    }
    return c ^ 0xffffffffL;
}

unsigned int crc(unsigned char *buf, int len)
{
    return update_crc(0L, buf, len);
}

unsigned short get_header_crc16(gz_stream_reader *gsr, int len) {
    gsr = gsr;
    unsigned char buff[len];
    unsigned int crc32 = crc(buff, len);
    return (unsigned short)crc32;
}

void _dump_gz_header( gz_header *gzhp) {
    printk("ID1: 0x%x\n", gzhp->id1);
    printk("ID2: 0x%x\n", gzhp->id2);
    printk("CM: 0x%x\n", gzhp->cm);
    printk("FLG: 0x%x\n", gzhp->flg);
    printk("MTIME: 0x%x\n", gzhp->mtime);
    printk("XLF: 0x%x\n", gzhp->xfl);
    printk("OS: 0x%x\n", gzhp->os);
}

void _dump_extra_field( extra_field *efld) {
    printk("S1: %i\n", efld->s1);
    printk("S2: %i\n", efld->s2);
    printk("XLEN: %i\n", efld->xlen);
    printk("DATA: %s\n", efld->data);
}


int gz_parse_header(gz_stream_reader *gsr) {
    gz_header gzh;
    extra_field efld;
    unsigned char *name = NULL;
    unsigned char *comment = NULL;
    unsigned short gzh_crc16 = 0;
    int ret = 0;
    if (read_gz_header(gsr, &gzh)) {
        ret = -1;
        goto out;
    }
    if (!get_extra_field(gsr, &gzh, &efld)) {
        ret = -1;
        goto out;
    }
    if (get_original_fname(gsr, &gzh, &name)) {
        ret = -1;
        goto out;
    }
    if (get_comment(gsr, &gzh, &comment)) {
        ret = -1;
        goto out;
    }
    if (get_gz_header_crc(gsr, &gzh, &gzh_crc16)) {
        ret = -1;
        goto out;
    }
    //Validate header CRC..
out:
    return ret;
}


