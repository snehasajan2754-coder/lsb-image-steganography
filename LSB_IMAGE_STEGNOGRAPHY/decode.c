#include <stdio.h>     
#include <stdlib.h>    
#include <string.h>    
#include "decode.h"
#include "types.h"
#include "common.h"

//Read_and_validate_decode_args function: Validates stego image and output filename arguments for decoding
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    int error_flag = 0;

    const char *ext=strrchr(argv[2], '.');  //extract file extension from the stego image filename
    if((ext!=NULL)&&(strcmp(ext,".bmp")==0))  //check if the extension is ".bmp"
    {
        decInfo->stego_image_fname=argv[2];  //assign valid stego image filename to DecodeInfo

    }
    else
    {
        printf("Error: Stego image must be a .bmp file.\n");  //print error if stego image is not a .bmp file
        error_flag = 1;
    }

    if(argv[3]==NULL)   //if output filename is not provided
    {
        decInfo->output_fname="secret_data";  //use default output filename

    }
    else
    {
        const char *out_ext=strrchr(argv[3], '.');  //check if output filename contains an extension
        if(out_ext!=NULL)
        {
            printf("Error: Output filename should not contain an extension.\n");  //print error if extension is present in output filename
            printf("Error: Validation of encode arguments failed.\n");
            return e_failure;
        }
        decInfo->output_fname=argv[3];  //assign valid output filename to DecodeInfo

    }

    if (error_flag)
    {
        printf("Error: Validation of encode arguments failed.\n");
        return e_failure;
    }

    return e_success;  //return success if all validations pass

}

//Open_decode_files Function: open the stego image file for decoding
Status open_decode_files(DecodeInfo *decInfo)
{
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "r");  //open stego image file in read mode and assign file pointer


    if (decInfo->fptr_stego_image == NULL)  //check if file opening failed 
    {
        perror("fopen");  //print system error message for debugging


        fprintf(stderr, "ERROR: Unable to open stego image file %s\n", decInfo->stego_image_fname);   //print custom error message with filename

        return e_failure;  //return failure status if file couldn't be opened
    }

    return e_success;  //return success status if file opened successfully
}

//Decode_magic_string Function: decode and verify the magic string from stego image
Status decode_magic_string(DecodeInfo *decInfo)
{
    char arr[8];  //buffer to hold 8 bytes read from image
    char decoded_char;  //variable to store decoded character
    char magic_string[3];  //buffer to hold decoded magic string ("#*", plus null terminator)

    for (int i=0;i<2;i++)  //loop to decode 2 characters of the magic string
    {
        fread(arr,8,1,decInfo->fptr_stego_image);  //read 8 bytes from stego image
        decoded_char=decode_byte_from_lsb(arr);  //extract one character using LSB decoding
        magic_string[i]=decoded_char;  //store decoded character in magic string
    }

    magic_string[2]='\0';  //null-terminate the decoded string

    if (strcmp(magic_string,"#*")==0)  //compare decoded string with expected magic string
    {
        return e_success;  //return success if magic string matches
    }
    else
    {
        printf("Error: Magic string mismatch. Expected \"#*\", got \"%s\"\n", magic_string);  //print error if mismatch
        return e_failure;  //return failure status
    }
}

//Decode_secret_file_extn Function: decode the size of the secret file extension
Status decode_secret_file_extn_size(DecodeInfo *decInfo, int *size) 
{
    char arr[32];  //buffer to hold 32 bytes read from stego image

    fread(arr,32,1,decInfo->fptr_stego_image);  //read 32 bytes from stego image for size decoding

    *size=decode_size_from_lsb(arr);  //decode extension size from LSBs and store in size

    printf("STATUS: Extension size decoded → %d bytes\n", *size);  //log decoded size for verification

    return e_success;  //return success status
}

//Decode_secret_file_extn Function: decode secret file extension and open output file
Status decode_secret_file_extn(DecodeInfo *decInfo, int extn_size)
{
    char arr[8];  //buffer to hold 8 bytes for LSB decoding
    char extn[5];  //buffer to store decoded extension (e.g., ".txt" + null terminator)

    for (int i=0;i<extn_size;i++)  //loop through each character in the extension
    {
        fread(arr,8,1,decInfo->fptr_stego_image);  //read 8 bytes from stego image
        extn[i]=decode_byte_from_lsb(arr);   //decode one character from LSBs
    }
    extn[extn_size]='\0';  //null-terminate the decoded extension

    char full_fname[100];  //buffer to hold full output filename
    strcpy(full_fname,decInfo->output_fname);  //copy base name (e.g., "secretdata")
    strcat(full_fname,extn);  //append decoded extension (e.g., ".txt")

    decInfo->fptr_output=fopen(full_fname, "wb");  //open output file in binary write mode
    if (decInfo->fptr_output==NULL)  //check if file opening failed
    {
        perror("fopen");  //print system error message
        fprintf(stderr, "ERROR: Unable to open output file %s\n", full_fname);  //custom error message
        return e_failure;  //return failure status
    }

    return e_success;  //return success status if file opened successfully
}

//Decode_secret_file_size Function: decode the size of the secret file from stego image
Status decode_secret_file_size(DecodeInfo *decInfo, long *file_size)
{
    char arr[32];  //buffer to hold 32 bytes for LSB decoding

    fread(arr,32,1,decInfo->fptr_stego_image);  //read 32 bytes from stego image

    *file_size=decode_size_from_lsb(arr);  //decode 32 bits from LSBs into long file size

    return e_success;  //return success status
}

//Decode_secret_file_data Function: decode secret file data from stego image
Status decode_secret_file_data(DecodeInfo *decInfo)
{
    long secret_size=decInfo->size_secret_file;  //retrieve total size of secret data to decode
    char arr[8];  //buffer to hold 8 bytes for LSB decoding

    for (long i=0;i<secret_size;i++)  //decode each byte of the secret data
    {
        fread(arr,8,1,decInfo->fptr_stego_image);   //read 8 bytes from stego image
        char secret_char=decode_byte_from_lsb(arr);  //decode one character from LSBs
        fputc(secret_char,decInfo->fptr_output);      //write decoded character to output file
    }

    printf("STATUS: File pointer position after decoding data: %ld\n", ftell(decInfo->fptr_stego_image));  //log current file pointer position
    return e_success;  //return success status
}

//Decode_byte_from_lsb Function: decode one byte from 8 LSBs of image data
char decode_byte_from_lsb(char *image_data)
{
    char ch=0;  //initialize result byte
    for (int i=0;i<8;i++)  //loop through 8 bits
    {
        ch=(ch<<1)|(image_data[i]&1);  //extract LSB and shift into result byte
    }
    return ch;  //return decoded character
}

//Decode_size_from_lsb Function: decode 32-bit integer from 32 LSBs of image data
int decode_size_from_lsb(char *image_data) 
{
    int size=0;  //initialize result integer
    for (int i=0;i<32;i++)  //loop through 32 bits
    {
        size=(size<<1)|(image_data[i]&1);  //extract LSB and shift into result integer
    }
    return size;  //return decoded size
}

Status do_decoding(DecodeInfo *decInfo)
{
    // Step 1: Open stego image
    if (open_decode_files(decInfo) == e_success)
    {
        printf("STATUS: Stego image loaded → %s\n", decInfo->stego_image_fname);
    }
    else
    {
        printf("ERROR: Failed to open stego image file. Please check the path and try again.\n");
        return e_failure;
    }
    printf("STATUS: Stego image successfully opened. Proceeding to next step...\n");

    // Step 2: Skip BMP header
    printf("STATUS: Skipping BMP header (54 bytes)...\n");
    fseek(decInfo->fptr_stego_image, 54, SEEK_SET);
    printf("STATUS: BMP header skipped. Ready to decode embedded data.\n");

    // Step 3: Decode magic string
    printf("STATUS: Verifying magic string...\n");
    if (decode_magic_string(decInfo) == e_success)
    {
        printf("STATUS: Magic string verified successfully.\n");
    }
    else
    {
        printf("ERROR: Magic string mismatch. Stego image may not contain valid encoded data.\n");
        return e_failure;
    }

    // Step 4: Decode extension size
    int extn_size;
    printf("STATUS: Decoding secret file extension size...\n");
    if (decode_secret_file_extn_size(decInfo, &extn_size) == e_success)
    {
        printf("STATUS: Extension size decoded → %d bytes\n", extn_size);
    }
    else
    {
        printf("ERROR: Failed to decode extension size.\n");
        return e_failure;
    }

    // Step 5: Decode extension and open output file
    printf("STATUS: Decoding secret file extension and opening output file...\n");
    if (decode_secret_file_extn(decInfo,extn_size) == e_success)
    {
        printf("STATUS: Output file opened successfully.\n");
    }
    else
    {
        printf("ERROR: Failed to decode extension or open output file.\n");
        return e_failure;
    }

    // Step 6: Decode secret file size
    long secret_size;
    printf("STATUS: Decoding secret file size...\n");
    if (decode_secret_file_size(decInfo, &secret_size) == e_success)
    {
        printf("STATUS: Secret file size decoded → %ld bytes\n", secret_size);
        decInfo->size_secret_file = secret_size; 
    }
    else
    {
        printf("ERROR: Failed to decode secret file size.\n");
        return e_failure;
    }

    // Step 7: Decode secret file data
    printf("STATUS: Decoding secret file data...\n");
    if (decode_secret_file_data(decInfo) == e_success)
    {
        printf("STATUS: Secret file data decoded and written to output file.\n");
    }
    else
    {
        printf("ERROR: Failed to decode secret file data.\n");
        return e_failure;
    }

    // Final status
    printf("STATUS: ## Decoding completed successfully ##\n");
    return e_success;
}