#ifndef __GZIP_H__
#define __GZIP_H__

#include <types.h>
#include <string.h>

#define FTEXT    0x1
#define FHCRC    0x2
#define FEXTRA   0x4
#define FNAME    0x8
#define FCOMMENT 0x10

#define BLK_HDR_MASK 0xe0
#define DYN_HOFF     0x2 //Spec says 0b01 but bits are read in opposite direction
#define FIX_HOFF     0x1 //Spec says 0b10 but bits are read in the opposite direction
#define UNCOMPRESSED 0x00
#define INVALID      0x03

#define CODE_TBL1_SIZE 19

#define MAX_BACKWARD_DIST 32768

struct __gz_header__;
typedef struct __gz_header__ gz_header;

struct __gz_footer__;
typedef struct __gz_footer__ gz_footer;

struct __extra_field__;
typedef struct __extra_field__ extra_field;

struct __gz_stream_reader__;
typedef struct __gz_stream_reader__ gz_stream_reader;

struct __gz_stream_state__;
typedef struct __gz_stream_state__ gz_stream_state;

struct __gz_deflate_block__;
typedef struct __gz_deflate_block__ gz_deflate_block;

struct __gz_huff_node__;
typedef struct __gz_huff_node__ gz_huff_node;

struct __attribute__((__packed__)) __gz_header__ {
    unsigned char id1;
    unsigned char id2;
    unsigned char cm;
    unsigned char flg;
    unsigned int mtime;
    unsigned char xfl;
    unsigned char os;
};

struct __attribute__((__packed__)) __gz_footer__ {
    unsigned int crc32;
    unsigned int isize;
};

struct __attribute__((__packed__)) __extra_field__ {
    unsigned char s1;
    unsigned char s2;
    unsigned short xlen;
    unsigned char *data;
};

struct __gz_stream_reader__ {
    long long current_byte;
    long bits_buff;
    char bit_count;
    unsigned char *stream_ptr;
    size_t stream_length;
    gz_footer gzf;
};

struct __gz_stream_state__ {
    long long current_byte;
    long bits_buff;
    char bit_count;
};

struct __gz_deflate_block__ {
    unsigned huff_tbl_typ;
    unsigned char last_block;
    ssize_t nr_len_codes;
    ssize_t nr_lit_codes;
    ssize_t nr_dist_codes;
    gz_huff_node *huff_tree1;
    gz_huff_node *lit_tree;
    gz_huff_node *dist_tree;
};

struct __gz_huff_node__ {
    int code;
    gz_huff_node* children[2];
};

/*
 * gzip header functions...
 */
int get_gz_header_crc(gz_stream_reader *gsr, gz_header *gzhp, unsigned short *crcp);
int get_comment(gz_stream_reader *gsr, gz_header *gzhp, unsigned char **comment);
int get_original_fname(gz_stream_reader *gsr, gz_header *gzhp, unsigned char **name);
int get_extra_field(gz_stream_reader *gsr, gz_header *gzhp, extra_field *efld); 
int read_gz_header(gz_stream_reader *gsr, gz_header *gzhp); 
int read_gz_footer(gz_stream_reader *gsr, gz_footer *gzfp); 
unsigned short get_header_crc16(gz_stream_reader *gsr, int len);
int gz_parse_header(gz_stream_reader *gsr);

unsigned int crc(unsigned char *buf, int len);
unsigned int update_crc(unsigned int crc, unsigned char *buf, int len);
void make_crc_table(void);                

// gzip header debug functions //
void _dump_gz_header(gz_header *gzhp);
void _dump_extra_field(extra_field *efld);

/*
 * gzip deflate functions
 */
int gz_read_block_header(gz_stream_reader *gsr, gz_deflate_block *blk);
int _build_code_tbl1(gz_deflate_block *blk, char *code_len_tbl);

int _build_code_tbl2(gz_stream_reader *gsr, gz_deflate_block *blk);
gz_huff_node* _build_level2_huffman_tree(gz_stream_reader *gsr, gz_deflate_block *blk, size_t len);
gz_huff_node* _build_huffman_tree(int *len_code_tbl1, size_t size_len, size_t size_codes);
ssize_t _gz_inflate_block(gz_stream_reader *gsr, gz_deflate_block *blk, char *buffer, ssize_t bptr);
ssize_t gz_inflate(gz_stream_reader *gsr, char *buffer);

int _read_next_code(gz_stream_reader *gsr, gz_huff_node *hfn_root);
unsigned int _handle_generic_code(unsigned int i, unsigned  int *len_code_tbl);
unsigned int _handle_code_16(gz_stream_reader *gsr, unsigned int i, 
	                     unsigned int *len_code_tbl);
unsigned int _handle_code_17(gz_stream_reader *gsr, unsigned int i,
	                     unsigned int *code_tbl);
unsigned int _handle_code_18(gz_stream_reader *gsr, unsigned int i,
	                     unsigned int *code_tbl);

// inflate a gzip stream into memory
int gzip_mem_inflate(void *gz_stream, ssize_t len, void *buffer);

// inlines
static inline void _init_gz_huff_node(gz_huff_node *hfn) {
    hfn->children[0] = NULL;
    hfn->children[1] = NULL;
    hfn->code = -1;
}

/*
 * gzip stream IO functions...
 */
int gz_stream_init(gz_stream_reader *gsr, void *gz_stream, ssize_t len);
int gz_stream_reset(gz_stream_reader *gsr);
int gz_stream_close(gz_stream_reader *gsr);

// inlines
static inline long gz_stream_read_bits(gz_stream_reader *gsr, ssize_t bits) {
    long ret = 0;
    if (!gsr) {
        ret = -1;
	goto out;
    }
    ret = gsr->bits_buff;
    while (gsr->bit_count < bits) {
        ret |= (long)(gsr->stream_ptr[gsr->current_byte]) << gsr->bit_count;
        gsr->bit_count += 8;
        gsr->current_byte++;
    }
    gsr->bit_count -= bits;
    gsr->bits_buff = (ret >> bits);
    ret = ret & ((1L << bits) - 1);
out:
    return ret;
} 

static inline unsigned char* gz_stream_get_pointer_at(gz_stream_reader *gsr, off_t offset) {
    //Return a pointer from offset distance from the begining of the stream.
    return gsr->stream_ptr + offset;
}

static inline int gz_stream_read_bytes(gz_stream_reader *gsr, ssize_t bytes, unsigned char *buff) {
    int ret = 0;
    if (bytes < 0 || !buff) {
        ret = -1;
        goto out;
    }
    for (ssize_t i=0; i<bytes; i++) {
        long v = gz_stream_read_bits(gsr, 8);
        if (v < 0) {
            ret = -1;
            goto out;
        }
        buff[i] = (char)v;
    }
out:
    return ret;
} 

inline void gz_stream_restore_state(gz_stream_reader *gsr, gz_stream_state *gss) {
    gsr->bits_buff = gss->bits_buff;
    gsr->bit_count = gss->bit_count;
    gsr->current_byte = gss->current_byte;
}

inline void gz_stream_save_state(gz_stream_reader *gsr, gz_stream_state *gss) {
    gss->bits_buff = gsr->bits_buff;
    gss->bit_count = gsr->bit_count;
    gss->current_byte = gsr->current_byte;
}

#endif //__GZIP_H__

