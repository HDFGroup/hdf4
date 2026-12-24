/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
 * Copyright by The HDF Group.                                               *
 * Copyright by the Board of Trustees of the University of Illinois.         *
 * All rights reserved.                                                      *
 *                                                                           *
 * This file is part of HDF.  The full HDF copyright notice, including       *
 * terms governing use, modification, and redistribution, is contained in    *
 * the COPYING file, which can be found at the root of the source code       *
 * distribution tree, or in https://support.hdfgroup.org/ftp/HDF/releases/.  *
 * If you do not have access to either file, you may request a copy from     *
 * help@hdfgroup.org.                                                        *
 * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

/*
       comp.c - Test HDF compressed data I/O routines

       These are written to test all combinations of modeling and
       encoding layers with different number types.
 */

#include <time.h>

#include "testhdf.h"
#include "hfile_priv.h"

#define TESTFILE_NAME "tcomp.hdf"

#define BUFSIZE 4096

/* last ditch attempt to define this value... */
#ifndef UINT_MAX
#define UINT_MAX (unsigned)(-1)
#endif /* UINT_MAX */

/* make a guess about RAND_MAX if it isn't defined... */
#ifndef RAND_MAX
#define RAND_MAX (UINT_MAX)
#endif /* RAND_MAX */

/* define aliases for random number generation */
#define RAND    rand
#define SEED(a) srand((unsigned)(a))

#define COMP_TAG 1000

/* different modeling layers to test */
comp_model_t test_models[] = {COMP_MODEL_STDIO};

/* different compression layers to test */
comp_coder_t test_coders[] = {COMP_CODE_NONE,
                              COMP_CODE_RLE
                              /*,COMP_CODE_NBIT */ /* n-bit testing is done in it's own module, nbit.c */
                              ,
                              COMP_CODE_SKPHUFF, COMP_CODE_DEFLATE};

int32 test_ntypes[] = {DFNT_INT8, DFNT_UINT8, DFNT_INT16, DFNT_UINT16, DFNT_INT32, DFNT_UINT32};

#define NUM_OUTBUFS 4 /* the number of different output buffers to test */
/* outbuf #1 is all zeros (very easy to compress) */
/* outbuf #2 is a fibonacci sequence (very hard to compress) */
/* outbuf #3 is random data (also hard to compress) */
/* outbuf #4 is random in the low byte and mostly static in the upper byte(s) */
static int8   *outbuf_int8[NUM_OUTBUFS];
static uint8  *outbuf_uint8[NUM_OUTBUFS];
static int16  *outbuf_int16[NUM_OUTBUFS];
static uint16 *outbuf_uint16[NUM_OUTBUFS];
static int32  *outbuf_int32[NUM_OUTBUFS];
static uint32 *outbuf_uint32[NUM_OUTBUFS];

/* only need one input buffer per type of data */
static int8   *inbuf_int8;
static uint8  *inbuf_uint8;
static int16  *inbuf_int16;
static uint16 *inbuf_uint16;
static int32  *inbuf_int32;
static uint32 *inbuf_uint32;

/* local function prototypes */
static void init_model_info(comp_model_t m_type, model_info *m_info, int32 test_ntype);
static void init_coder_info(comp_coder_t c_type, comp_info *c_info, int32 test_ntype);
static void allocate_buffers(void);
static void init_buffers(void);
static void free_buffers(void);
static int  write_data(int32 fid, comp_model_t m_type, model_info *m_info, comp_coder_t c_type,
                       comp_info *c_info, int test_num, int32 ntype);
static void read_data(int32 fid, uint16 ref_num, int test_num, int32 ntype);

static void
init_model_info(comp_model_t m_type, model_info *m_info, int32 test_ntype)
{
    (void)m_type;
    (void)m_info;
    (void)test_ntype;

    switch (m_type) {
        case COMP_MODEL_STDIO:
        default:
            /* don't do anything for this case */
            break;
    } /* end switch */
}

static void
init_coder_info(comp_coder_t c_type, comp_info *c_info, int32 test_ntype)
{
    switch (c_type) {
        case COMP_CODE_SKPHUFF:
            c_info->skphuff.skp_size = DFKNTsize(test_ntype);
            break;

        case COMP_CODE_RLE:
        case COMP_CODE_NONE:
        default:
            /* don't do anything for this case */
            break;
    } /* end switch */
}

static void
allocate_buffers(void)
{
    int i;

    for (i = 0; i < NUM_OUTBUFS; i++) {
        outbuf_int8[i] = (int8 *)malloc(BUFSIZE * sizeof(int8));
        CHECK_ALLOC(outbuf_int8[i], "outbuf_int8", "allocate_buffers");
        outbuf_uint8[i] = (uint8 *)malloc(BUFSIZE * sizeof(uint8));
        CHECK_ALLOC(outbuf_uint8[i], "outbuf_uint8", "allocate_buffers");
        outbuf_int16[i] = (int16 *)malloc(BUFSIZE * sizeof(int16));
        CHECK_ALLOC(outbuf_int16[i], "outbuf_int16", "allocate_buffers");
        outbuf_uint16[i] = (uint16 *)malloc(BUFSIZE * sizeof(uint16));
        CHECK_ALLOC(outbuf_uint16[i], "outbuf_uint16", "allocate_buffers");
        outbuf_int32[i] = (int32 *)malloc(BUFSIZE * sizeof(int32));
        CHECK_ALLOC(outbuf_int32[i], "outbuf_int32", "allocate_buffers");
        outbuf_uint32[i] = (uint32 *)malloc(BUFSIZE * sizeof(uint32));
        CHECK_ALLOC(outbuf_uint32[i], "outbuf_uint32", "allocate_buffers");
    } /* end for */
    inbuf_int8 = (int8 *)calloc(BUFSIZE, sizeof(int8));
    CHECK_ALLOC(inbuf_int8, "inbuf_int8", "allocate_buffers");
    inbuf_uint8 = (uint8 *)calloc(BUFSIZE, sizeof(uint8));
    CHECK_ALLOC(inbuf_uint8, "inbuf_uint8", "allocate_buffers");
    inbuf_int16 = (int16 *)calloc(BUFSIZE, sizeof(int16));
    CHECK_ALLOC(inbuf_int16, "inbuf_int16", "allocate_buffers");
    inbuf_uint16 = (uint16 *)calloc(BUFSIZE, sizeof(uint16));
    CHECK_ALLOC(inbuf_uint16, "inbuf_uint16", "allocate_buffers");
    inbuf_int32 = (int32 *)calloc(BUFSIZE, sizeof(int32));
    CHECK_ALLOC(inbuf_int32, "inbuf_int32", "allocate_buffers");
    inbuf_uint32 = (uint32 *)calloc(BUFSIZE, sizeof(uint32));
    CHECK_ALLOC(inbuf_uint32, "inbuf_uint32", "allocate_buffers");
}

static void
init_buffers(void)
{
    int i, j;

    for (i = 0; i < NUM_OUTBUFS; i++) {
        switch (i) {
            case 0: /* all zero filled */
                memset(outbuf_int8[i], 0, BUFSIZE * sizeof(int8));
                memset(outbuf_uint8[i], 0, BUFSIZE * sizeof(uint8));
                memset(outbuf_int16[i], 0, BUFSIZE * sizeof(int16));
                memset(outbuf_uint16[i], 0, BUFSIZE * sizeof(uint16));
                memset(outbuf_int32[i], 0, BUFSIZE * sizeof(int32));
                memset(outbuf_uint32[i], 0, BUFSIZE * sizeof(uint32));
                break;

            case 1: /* fibonacci sequence */
            {
                uint32 last_fib, curr_fib, next_fib;

                for (j = 0, last_fib = 0, curr_fib = 1; j < BUFSIZE; j++) {
                    outbuf_int8[i][j]   = (int8)curr_fib;
                    outbuf_uint8[i][j]  = (uint8)curr_fib;
                    outbuf_int16[i][j]  = (int16)curr_fib;
                    outbuf_uint16[i][j] = (uint16)curr_fib;
                    outbuf_int32[i][j]  = (int32)curr_fib;
                    outbuf_uint32[i][j] = (uint32)curr_fib;
                    next_fib            = curr_fib + last_fib;
                    last_fib            = curr_fib;
                    curr_fib            = next_fib;
                } /* end for */
            }     /* end case */
            break;

            case 2: /* random #'s */
            {
                int r;

                SEED(time(NULL));
                for (j = 0; j < BUFSIZE; j++) {
                    r                   = RAND();
                    outbuf_int8[i][j]   = (int8)(r - RAND_MAX / 2);
                    outbuf_uint8[i][j]  = (uint8)r;
                    outbuf_int16[i][j]  = (int16)(r - RAND_MAX / 2);
                    outbuf_uint16[i][j] = (uint16)r;
                    outbuf_int32[i][j]  = (int32)(r - RAND_MAX / 2);
                    outbuf_uint32[i][j] = (uint32)r;
                } /* end for */
            }     /* end case */
            break;

            case 3: /* random in the low byte and static in the upper */
            {
                uint32 r;

                SEED(time(NULL));
                for (j = 0; j < BUFSIZE; j++) {
                    r = (uint32)RAND();
                    r &= (uint32)0xff;                 /* make the lower byte random */
                    r |= (uint32)(((j / 4) % 4) << 8); /* make the upper bytes change slowly */
                    outbuf_int8[i][j]   = (int8)r;
                    outbuf_uint8[i][j]  = (uint8)r;
                    outbuf_int16[i][j]  = (int16)r;
                    outbuf_uint16[i][j] = (uint16)r;
                    outbuf_int32[i][j]  = (int32)r;
                    outbuf_uint32[i][j] = (uint32)r;
                } /* end for */
            }     /* end case */
            break;
        } /* end switch */
    }     /* end for */
}

static void
free_buffers(void)
{
    int i;

    for (i = 0; i < NUM_OUTBUFS; i++) {
        free(outbuf_int8[i]);
        outbuf_int8[i] = NULL;
        free(outbuf_uint8[i]);
        outbuf_uint8[i] = NULL;
        free(outbuf_int16[i]);
        outbuf_int16[i] = NULL;
        free(outbuf_uint16[i]);
        outbuf_uint16[i] = NULL;
        free(outbuf_int32[i]);
        outbuf_int32[i] = NULL;
        free(outbuf_uint32[i]);
        outbuf_uint32[i] = NULL;
    }
    free(inbuf_int8);
    inbuf_int8 = NULL;
    free(inbuf_uint8);
    inbuf_uint8 = NULL;
    free(inbuf_int16);
    inbuf_int16 = NULL;
    free(inbuf_uint16);
    inbuf_uint16 = NULL;
    free(inbuf_int32);
    inbuf_int32 = NULL;
    free(inbuf_uint32);
    inbuf_uint32 = NULL;
}

static int
write_data(int32 fid, comp_model_t m_type, model_info *m_info, comp_coder_t c_type, comp_info *c_info,
           int test_num, int32 ntype)
{
    int32  aid = FAIL;
    uint16 ret_ref;
    int32  err_ret;
    int32  write_size;
    void  *data_ptr;

    MESSAGE(8, {
        char *s = HDgetNTdesc(ntype);
        printf("Writing data for test %d, ntype=%s, model_type=%d, coder_type=%d\n", (int)test_num,
               (s == NULL ? "Unknown" : s), (int)m_type, (int)c_type);
        free(s);
    })
    ret_ref = Hnewref(fid);
    aid     = HCcreate(fid, COMP_TAG, ret_ref, m_type, m_info, c_type, c_info);
    CHECK(aid, FAIL, "HCcreate");
    if (aid == FAIL)
        return 0;

    switch (ntype) {
        case DFNT_INT8:
            data_ptr = (void *)outbuf_int8[test_num];
            break;
        case DFNT_UINT8:
            data_ptr = (void *)outbuf_uint8[test_num];
            break;
        case DFNT_INT16:
            data_ptr = (void *)outbuf_int16[test_num];
            break;
        case DFNT_UINT16:
            data_ptr = (void *)outbuf_uint16[test_num];
            break;
        case DFNT_INT32:
            data_ptr = (void *)outbuf_int32[test_num];
            break;
        case DFNT_UINT32:
            data_ptr = (void *)outbuf_uint32[test_num];
            break;
        default:
            return 0;
    } /* end switch */

    write_size = BUFSIZE * DFKNTsize(ntype);
    err_ret    = Hwrite(aid, write_size, data_ptr);
    if (err_ret != write_size) {
        fprintf(stderr, "ERROR(%d): Hwrite returned the wrong length: %d\n", __LINE__, (int)err_ret);
        HEprint(stdout, 0);
        num_errs++;
    }

    err_ret = Hendaccess(aid);
    CHECK(err_ret, FAIL, "Hendaccess");
    aid = FAIL;

done:
    if (aid != FAIL)
        Hendaccess(aid);

    return ret_ref;
}

static void
read_data(int32 fid, uint16 ref_num, int test_num, int32 ntype)
{
    int32           aid = FAIL;
    int32           err_ret;
    int32           read_size;
    void           *out_ptr;
    void           *in_ptr;
    sp_info_block_t info_block;
    int             i;

    MESSAGE(8, {
        char *s = HDgetNTdesc(ntype);
        printf("Reading data for test %d, ntype=%s\n", (int)test_num, (s == NULL ? "Unknown" : s));
        free(s);
    })

    aid = Hstartread(fid, COMP_TAG, ref_num);
    CHECK(aid, FAIL, "Hstartread");
    if (aid == FAIL)
        return;

    switch (ntype) {
        case DFNT_INT8:
            out_ptr = (void *)outbuf_int8[test_num];
            in_ptr  = (void *)inbuf_int8;
            break;
        case DFNT_UINT8:
            out_ptr = (void *)outbuf_uint8[test_num];
            in_ptr  = (void *)inbuf_uint8;
            break;
        case DFNT_INT16:
            out_ptr = (void *)outbuf_int16[test_num];
            in_ptr  = (void *)inbuf_int16;
            break;
        case DFNT_UINT16:
            out_ptr = (void *)outbuf_uint16[test_num];
            in_ptr  = (void *)inbuf_uint16;
            break;
        case DFNT_INT32:
            out_ptr = (void *)outbuf_int32[test_num];
            in_ptr  = (void *)inbuf_int32;
            break;
        case DFNT_UINT32:
            out_ptr = (void *)outbuf_uint32[test_num];
            in_ptr  = (void *)inbuf_uint32;
            break;
        default:
            return;
    } /* end switch */

    read_size = BUFSIZE * DFKNTsize(ntype);
    err_ret   = Hread(aid, read_size, in_ptr);
    if (err_ret != read_size) {
        fprintf(stderr, "ERROR(%d): Hwrite returned the wrong length: %d\n", __LINE__, (int)err_ret);
        HEprint(stdout, 0);
        num_errs++;
    } /* end if */

    if (memcmp(in_ptr, out_ptr, (size_t)read_size) != 0) {
        char *s = HDgetNTdesc(ntype);

        HDget_special_info(aid, &info_block);
        fprintf(stderr,
                "ERROR: Data from test: %d, number type: %s, model type: %d, coder type: %d differs\n",
                test_num, s, (int)info_block.model_type, (int)info_block.comp_type);
        MESSAGE(
            8, for (i = 0; i < read_size * DFKNTsize(ntype); i++) {
                if (((char *)in_ptr)[i] != ((char *)out_ptr)[i])
                    printf("byte %i differs, written:%d, read in:%d\n", i, ((char *)out_ptr)[i],
                           ((char *)in_ptr)[i]);
            })
        free(s);
        num_errs++;
    } /* end if */

    err_ret = Hendaccess(aid);
    CHECK(err_ret, FAIL, "Hendaccess");
    aid = FAIL;

done:
    if (aid != FAIL)
        Hendaccess(aid);

    return;
}

/* A write that would replace only the start of the data must fail and leave the data alone */
static void
test_partial_rewrite(comp_coder_t coder)
{
    int32      fid = FAIL;
    int32      aid = FAIL;
    model_info m_info;
    comp_info  c_info;
    uint16     ref;
    uint8      data[100], buf[100];
    int32      ret;
    int        i;

    for (i = 0; i < 100; i++)
        data[i] = (uint8)i;
    memset(&m_info, 0, sizeof(m_info));
    memset(&c_info, 0, sizeof(c_info));
    if (coder == COMP_CODE_SKPHUFF)
        c_info.skphuff.skp_size = 1;

    fid = Hopen(TESTFILE_NAME, DFACC_CREATE, 0);
    CHECK(fid, FAIL, "Hopen");
    ref = Hnewref(fid);
    CHECK(ref, 0, "Hnewref");
    aid = HCcreate(fid, COMP_TAG, ref, COMP_MODEL_STDIO, &m_info, coder, &c_info);
    CHECK(aid, FAIL, "HCcreate");
    ret = Hwrite(aid, 100, data);
    VERIFY(ret, 100, "Hwrite");
    ret = Hendaccess(aid);
    aid = FAIL;
    CHECK(ret, FAIL, "Hendaccess");

    aid = Hstartwrite(fid, COMP_TAG, ref, 100);
    CHECK(aid, FAIL, "Hstartwrite");
    ret = Hwrite(aid, 10, data + 50);
    VERIFY(ret, FAIL, "Hwrite");
    ret = Hendaccess(aid);
    aid = FAIL;
    CHECK(ret, FAIL, "Hendaccess");

    ret = Hgetelement(fid, COMP_TAG, ref, buf);
    VERIFY(ret, 100, "Hgetelement");
    if (memcmp(buf, data, 100) != 0) {
        printf("*** Data changed by a refused write, coder %d\n", (int)coder);
        num_errs++;
    }

done:
    if (aid != FAIL)
        Hendaccess(aid);
    if (fid != FAIL)
        Hclose(fid);
}

void
test_comp(void)
{
    int32      fid = FAIL; /* file ID of HDF file for testing */
    int32      aid = FAIL;
    model_info m_info;
    comp_info  c_info;
    uint16     ref_num; /* reference number of the data written out */
    int        test_num, ntype_num, model_num, coder_num;
    int32      ret;

    MESSAGE(6, printf("Starting compression test\n");)

    /* allocate room for the input and output buffers */
    allocate_buffers();

    /* fill the buffers with interesting data to compress */
    init_buffers();

    /* open the HDF file */
    fid = Hopen(TESTFILE_NAME, DFACC_ALL, 0);
    CHECK(fid, FAIL, "Hopen");

    /* Cycle through the different testing data, the number types, */
    /* the different modeling layers and the different coding layers, */
    /* in that order */
    for (test_num = 0; test_num < NUM_OUTBUFS; test_num++) {
        for (ntype_num = 0; (size_t)ntype_num < (sizeof(test_ntypes) / sizeof(test_ntypes[0])); ntype_num++) {
            for (model_num = 0; (size_t)model_num < (sizeof(test_models) / sizeof(test_models[0]));
                 model_num++) {
                init_model_info(test_models[model_num], &m_info, test_ntypes[ntype_num]);
                for (coder_num = 0; (size_t)coder_num < (sizeof(test_coders) / sizeof(test_coders[0]));
                     coder_num++) {
                    init_coder_info(test_coders[coder_num], &c_info, test_ntypes[ntype_num]);

                    ref_num = (uint16)write_data(fid, test_models[model_num], &m_info, test_coders[coder_num],
                                                 &c_info, test_num, test_ntypes[ntype_num]);
                    read_data(fid, ref_num, test_num, test_ntypes[ntype_num]);
                    MESSAGE(6, {
                        sp_info_block_t info_block;

                        aid = Hstartread(fid, COMP_TAG, ref_num);
                        CHECK(aid, FAIL, "Hstartread");
                        ret = HDget_special_info(aid, &info_block);
                        CHECK(ret, FAIL, "HDget_special_info");
                        ret = Hendaccess(aid);
                        CHECK(ret, FAIL, "Hendaccess");
                        aid = FAIL;
                        printf("size of original HDF element=%ld\n", (long)Hlength(fid, COMP_TAG, ref_num));
                        printf("size of compressed HDF element=%ld\n", (long)info_block.comp_size);
                    })
                } /* end for */
            }     /* end for */
        }         /* end for */
    }             /* end for */

    /* close the HDF file */
    ret = Hclose(fid);
    CHECK(ret, FAIL, "Hclose");
    fid = FAIL;

    /* RLE and skipping Huffman data can only be appended to or rewritten as a whole */
    test_partial_rewrite(COMP_CODE_RLE);
    test_partial_rewrite(COMP_CODE_SKPHUFF);

    MESSAGE(6, printf("Finished compression test\n");)

done:
    /* Release resources */
    if (aid != FAIL)
        Hendaccess(aid);
    if (fid != FAIL)
        Hclose(fid);
    free_buffers();
    return;
}
