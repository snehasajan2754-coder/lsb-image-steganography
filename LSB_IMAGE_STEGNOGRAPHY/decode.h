#ifndef DECODE_H
#define DECODE_H
#include <stdio.h>

#include "types.h"   // Contains user defined types
#include "common.h"  // For magic string and constants

/*
 * Structure to store information required for
 * decoding secret file from stego image
 * Info about output and intermediate data is
 * also stored
 */

typedef struct _DecodeInfo
{
    /* Stego Image Info */
    char *stego_image_fname;   // To store the stego image file name
    FILE *fptr_stego_image;    // To store the address of the stego image

    /* Decoded Secret File Info */
    char *output_fname;        // To store the decoded secret file name
    FILE *fptr_output;         // To store the decoded secret file address
    char extn_secret_file[10]; // To store decoded secret file extension
    long size_secret_file;     // To store decoded secret file size

} DecodeInfo;

/* Decoding function prototypes */

/* Read and validate Decode args from argv */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);

/* Perform the decoding */
Status do_decoding(DecodeInfo *decInfo);

/* Get File pointers for i/p and o/p files */
Status open_decode_files(DecodeInfo *decInfo);

/* Decode the magic string and verify it */
Status decode_magic_string(DecodeInfo *decInfo);

/* Decode secret file extension size */
Status decode_secret_file_extn_size(DecodeInfo *decInfo, int *size);

/* Decode secret file extension */
Status decode_secret_file_extn(DecodeInfo *decInfo,int extn_size);

/* Decode secret file size */
Status decode_secret_file_size(DecodeInfo *decInfo,long *file_size);

/* Decode secret file data */
Status decode_secret_file_data(DecodeInfo *decInfo);

/* Decode one byte from LSBs of 8 bytes of image data */
char decode_byte_from_lsb(char *image_buffer);

/* Decode an integer (size) from LSBs of 32 bytes */
int decode_size_from_lsb(char *image_buffer);

/* Skip BMP header before decoding */
Status skip_bmp_header(FILE *fptr_stego_image);

#endif