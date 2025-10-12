#include <utils/gzip.h>
#include <printk.h>
#include <mem.h>
#include <malloc.h>

char hclen_tbl[]={16, 17, 18, 0, 8, 
                   7, 9, 6, 10, 5, 
                  11, 4, 12, 3, 13, 
                   2, 14, 1, 15};


int lit_length_map[29][2] = {{0,3}, {0,4}, {0,5}, {0,6}, {0,7}, {0,8}, {0,9}, {0,10}, 
                           {1,11}, {1,13}, {1,15}, {1,17}, 
			   {2,19}, {2,23}, {2,27}, {2,31},
			   {3,35}, {3,43}, {3,51}, {3,59}, 
			   {4,67}, {4,83}, {4,99}, {4,115},
			   {5,131}, {5,163}, {5,195}, {5,227},
			   {0,258}};

int dist_length_map[30][2] = {{0,1}, {0,2}, {0,3}, {0,4},
                            {1,5}, {1,7},
			    {2,9}, {2,13},
			    {3,17}, {3,25},
			    {4,33}, {4,49},
			    {5,65}, {5,97},
			    {6,129}, {6,193},
			    {7,257}, {7,385},
			    {8,513}, {8,769},
			    {9,1025}, {9,1537},
			    {10,2049}, {10,3073},
			    {11,4097}, {11,6145},
			    {12,8193}, {12,12289},
			    {13,16385}, {13,24577}};

int gz_read_block_header(gz_stream_reader *gsr, gz_deflate_block *blk) {
    int ret = 0;
    char code_len_tbl[CODE_TBL1_SIZE];
    memset(code_len_tbl, 0, CODE_TBL1_SIZE);
    long val = 0;
    if ((val = gz_stream_read_bits(gsr, 1)) < 0) {
        ret = -1;
        goto out;
    }
    blk->last_block = val;
    //printk("LAST BLOCK: 0x%lx\n", val);
    if ((val = gz_stream_read_bits(gsr, 2)) < 0) {
        ret = -1;
        goto out;
    }
    if (val == 0x3 || val == 0x1 || val == 0x0) {
        ret = -1;
        goto out;
    }
    //printk("HUFFMAN TABLE TYPE: 0x%lx\n", val);

    if ((val = gz_stream_read_bits(gsr, 5)) < 0) {
        ret = -1;
        goto out;
    }
    blk->nr_lit_codes = val + 257;
    //printk("LITERAL CODES: %lu\n", blk->nr_lit_codes);

    if ((val = gz_stream_read_bits(gsr, 5)) < 0) {
        ret = -1;
        goto out;
    }
    blk->nr_dist_codes = val + 1;
    //printk("DISTANCE CODES: %lu\n", blk->nr_dist_codes);

    if ((val=gz_stream_read_bits(gsr, 4)) < 0) {
        ret = -1;
        goto out;
    }
    blk->nr_len_codes = 4 + val;
    //printk("KEYS IN FIRST HUFFMAN TABLE: 0x%lu\n", blk->nr_len_codes);
    //printk("Code\tLength\n");
    for (int i=0; i<blk->nr_len_codes; i++) {
        if ((val=gz_stream_read_bits(gsr, 3)) < 0) {
            ret = -1;
            goto out;
        }
        code_len_tbl[(int)hclen_tbl[i]] = val;
	//printk("%i\t0x%x\n", hclen_tbl[i], code_len_tbl[hclen_tbl[i]]);
    }
    if (_build_code_tbl1(blk, code_len_tbl)) {
        ret = -1;
        goto out;
    }
    if (_build_code_tbl2(gsr, blk)) {
        ret = -1;
        goto out;
    }
out:
    return ret;
}


int _build_code_tbl1(gz_deflate_block *blk, char *code_len_tbl) {
    //NOTE: Following kmalloc()ed block is effectively an 
    //int len_code_tbl1[CODE_TBL1_SIZE][CODE_TBL1_SIZE + 1] typed array.
    //Don't allocate it on stack as a 2D as it may cause a stack frame overflow.
    int *len_code_tbl1 = (int*)kmalloc(sizeof(int) * CODE_TBL1_SIZE * (CODE_TBL1_SIZE + 1));
    for (int i=0; i<CODE_TBL1_SIZE; i++) {
        len_code_tbl1[i*(CODE_TBL1_SIZE + 1)] = 0;
    }

    for (int i=0; i<CODE_TBL1_SIZE; i++) {
        int len = code_len_tbl[i];
        if (len == -1)
            continue;

	len_code_tbl1[len*(CODE_TBL1_SIZE + 1)]++;
        len_code_tbl1[len*(CODE_TBL1_SIZE + 1) + len_code_tbl1[len * (CODE_TBL1_SIZE + 1)]] = i;
    }

    blk->huff_tree1 = _build_huffman_tree((int*)len_code_tbl1, CODE_TBL1_SIZE, CODE_TBL1_SIZE);
    return 0;
}

int _build_code_tbl2(gz_stream_reader *gsr, gz_deflate_block *blk) {
    int ret = 0;
    if (!gsr || !blk) {
	ret = -1;
	goto out;
    }
    blk->lit_tree = _build_level2_huffman_tree(gsr, blk,  blk->nr_lit_codes);
    blk->dist_tree = _build_level2_huffman_tree(gsr, blk,  blk->nr_dist_codes);
out:
    return ret;
}

gz_huff_node* _build_huffman_tree(int *len_code_tbl1, size_t size_len, size_t size_codes) {
    uint32_t counter = 0;
    gz_huff_node *root = (gz_huff_node*)kmalloc(sizeof(gz_huff_node));
    root->code = -1;
    root->children[0] = NULL;
    root->children[1] = NULL;
    for (uint32_t i=1; i<size_len; i++) {
        /*if (len_code_tbl1[i][0] == -1)
            continue;*/
	int scaled_i = i * (size_codes + 1);
        for (int j=1; j<len_code_tbl1[scaled_i] + 1; j++) {
            /*if (len_code_tbl1[scaled_i+j] == -1)
                break;*/
            gz_huff_node *n = root;
            for (int k=i-1; k>=0; k--) {
                if ((counter & (1 << k))) {
                    //Add a node to children[1]
                    if (!(n->children[1])) {
                        n->children[1] = (gz_huff_node*)kmalloc(sizeof(gz_huff_node));
                        _init_gz_huff_node(n->children[1]);
                    }
                    n = n->children[1];
                }
                else {
                    //Add a node to children[0]
                    if (!(n->children[0])) {
                        n->children[0] = (gz_huff_node*)kmalloc(sizeof(gz_huff_node));
                        _init_gz_huff_node(n->children[0]);
                    }
                    n = n->children[0];
                }
            }
            n->code = len_code_tbl1[scaled_i+j];
            //printk("%i(%i) ", len_code_tbl1[scaled_i+j], counter);
            counter++;
        }
        counter <<= 1;
        //printk("\n");
    }
    return root;
}

gz_huff_node* _build_level2_huffman_tree(gz_stream_reader *gsr, gz_deflate_block *blk, 
	                                 size_t len) {
    gz_huff_node *ret = NULL;
    unsigned i = 0;
    unsigned int prev_code = 0;
    //NOTE: Following kmalloc()ed block is used as an unsigned int len_code_tbl[CODE_TBL1_SIZE][len + 1] 2D array.
    //Don't allocate above 2D array on stack, if done so it will cause a stack frame overflow.
    unsigned int *len_code_tbl = (unsigned int*)kmalloc(CODE_TBL1_SIZE*(len+1) * sizeof(unsigned int));
    for (int i=0; i<CODE_TBL1_SIZE; i++) {
        len_code_tbl[i*(len+1)] = 0;
    }
    while (i<len) {
        int code = _read_next_code(gsr, blk->huff_tree1);
        switch (code) {
	    case 16:
		i += _handle_code_16(gsr, i, len_code_tbl + (prev_code * (len+1)));
		break;
	    case 17:
		i += _handle_code_17(gsr, i, len_code_tbl);
		prev_code = 0;
		break;
	    case 18:
		i += _handle_code_18(gsr, i, len_code_tbl);
		prev_code = 0;
		break;
            case -1:
                printk("Bad gzip!\n");
                goto out;
	    default:
	        i += _handle_generic_code(i, len_code_tbl + (code * (len+1)));
		prev_code = code;
		break;
	}
    }
    //Now build a tree from this table
    ret = _build_huffman_tree((int*)len_code_tbl, CODE_TBL1_SIZE, len);
out:
    return ret;
}


unsigned int _handle_generic_code(unsigned int i, unsigned int *code_tbl) {
    code_tbl[0]++;
    code_tbl[code_tbl[0]] = i;
    return 1;
}

unsigned int _handle_code_16(gz_stream_reader *gsr, 
                             unsigned int i, unsigned int *code_tbl) {
    long val = gz_stream_read_bits(gsr, 2);
    val += 3;
    for (int k=0; k<val; k++) { 
        code_tbl[0]++;
        code_tbl[code_tbl[0]] = i+k;
    }
    return val;
}

unsigned int _handle_code_17(gz_stream_reader *gsr, 
                             unsigned int i, unsigned int *code_tbl) {
    long val = gz_stream_read_bits(gsr, 3);
    val+=3;
    for (int k=0; k<val; k++) {
	//printk("%i : 0\n", i+k);
        code_tbl[0]++;
        code_tbl[code_tbl[0]] = i+k;
    }
    return val;
}

unsigned int _handle_code_18(gz_stream_reader *gsr, unsigned int i,
	                     unsigned int *code_tbl) {
    long val = gz_stream_read_bits(gsr, 7);
    //printk("[18] Repeat code-length 0 for %li times\n",11+val );
    val+=11;
    for (int k=0; k<val; k++) {
	//printk("%i : 0\n", i+k);
        code_tbl[0]++;
        code_tbl[code_tbl[0]] = i+k;
    }
    return val;
}

ssize_t _gz_inflate_block(gz_stream_reader *gsr, gz_deflate_block *blk, char *buffer, ssize_t bptr) {
    int v = 0;
    int d  = 0;
    size_t len = 0;
    size_t dist = 0;
    
    while (1) {
	v = _read_next_code(gsr, blk->lit_tree);
        if (v < 0) {
            return -1;
        }
	else if (v == 256) {
	    break;
	}
	else if (v <= 255) {
	    // This is a literal
            buffer[bptr] = (char)v;
            bptr++;
	}
	else {
	    // This is a length...
	    size_t extra = gz_stream_read_bits(gsr, lit_length_map[v-257][0]);
	    len = lit_length_map[v-257][1] + extra;
	    d = _read_next_code(gsr, blk->dist_tree);
            if (d < 0) {
                return -1;
            }
	    extra = gz_stream_read_bits(gsr, dist_length_map[d][0]);
	    dist = dist_length_map[d][1] + extra; 
            //start at ringbuffer's (tail - pos) position and iterate
            //len amount compying bytes

            //printk("%lu - %lu: [%lu]\n", gz_rb_ptr->head, gz_rb_ptr->tail, dist);
            for (size_t i=0; i < len; i++) {
                buffer[bptr] = buffer[bptr - dist];
                bptr++;
            }
	}
    }
    return bptr;
}

ssize_t gz_inflate(gz_stream_reader *gsr, char *buffer) {
    ssize_t ret = 0;
    //gz_rb_ptr = new_ring_buffer(gz_unit, &gz_rb, gz_buffer, MAX_BACKWARD_DIST + 1);  
    while (1) {
        gz_deflate_block blk;
        if (gz_read_block_header(gsr, &blk)) {
            return -1;
        }
        ssize_t nr_bytes = _gz_inflate_block(gsr, &blk, buffer, ret);
        if (nr_bytes < 0) {
            return -1;
        }
        ret = nr_bytes;
        if (blk.last_block)
            break; 
    }
    return ret;
}

int _read_next_code(gz_stream_reader *gsr, gz_huff_node *hfn_root) {
    int ret = 0; 
    if (!gsr || !hfn_root) {
	ret = -1;
	goto out;
    }
    gz_huff_node *n = hfn_root;
        int m = 0;
    while(1) {
	//read a bit and traverse the tree until we hit a leaf node.
        ret = n->code;
	unsigned char bit= (unsigned char)gz_stream_read_bits(gsr, 1);
	if (bit) { //Read 1
            if (!n->children[1]) {
                ret = -1;
                goto out;
            }
	    n = n->children[1];
            m <<= 1;
            m |= 1;
	}
	else {    //Read 0
            if (!n->children[0]) {
                ret = -1;
                goto out;
            }
	    n = n->children[0];
            m <<= 1;
	}
        if (n->code != -1) {
            ret = n->code;
            goto out;
        }
    }
out:
    return ret;
}
 

