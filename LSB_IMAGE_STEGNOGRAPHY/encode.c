#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "encode.h"
#include "types.h"
#include "common.h"

/* Function Definitions */

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;

    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    // Return image capacity
    return width * height * 3;
}

uint get_file_size(FILE *fptr)
{
    // Find the size of secret file data
    fseek(fptr,0,SEEK_END);
    uint size = ftell(fptr);
    fseek(fptr,0,SEEK_SET);
    return size;
}

/*
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
*/

//Read_and_validate_encode_args function: Validate input arguments and store filenames in encInfo
Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    int valid=1;  //flag to track overall validity of arguments

    const char *ext1=strrchr(argv[2], '.');  //get the file extension of the source image
    if((ext1!=NULL)&&(strcmp(ext1,".bmp")==0))  //check if extension exists and is ".bmp"
    {
        encInfo->src_image_fname = argv[2];  //store source image filename
    }
    else
    {
        printf("Error: Source file must be a .bmp image.\n");  //error message for invalid source file
        valid=0;  //mark validation as failed
    }

    const char *ext2=strrchr(argv[3],'.');  //get the file extension of the secret file 
    if((ext2!=NULL)&&(strcmp(ext2,".txt")==0||strcmp(ext2,".c")==0||strcmp(ext2,".sh")==0))  //check if extension is one of the allowed types
    {
        encInfo->secret_fname = argv[3];  //store secret file name
    }
    else
    {
        printf("Error: Secret file must be a .txt, .c, or .sh file.\n");  //error message for invalid secret file
        valid=0;  //mark validation as failed
    }

    if(argv[4]==NULL)  //check if output file argument is missing
    {
        encInfo->stego_image_fname="default.bmp";  //use default output filename
    }
    else
    {
        const char *ext = strrchr(argv[4], '.');  //get the file extension of the output file
        if ((ext == NULL)||(strcmp(ext,".bmp")!=0))  //validate that the extension is ".bmp"
        {
            printf("Error: Output file must have a .bmp extension.\n");  //error message for invalid output file
            valid=0;  //mark validation as failed
        }
        else
        {
            encInfo->stego_image_fname=argv[4];  //store output file name
        }
    }

    if(!valid)  //final check for validation status
    {
        printf("Error: Validation of encode arguments failed.\n");  //general validation failure message
        return e_failure;  //return failure status
    }

    return e_success;  //return success status if all validations passed
}

//Open_encode_files function: Open source, secret, and stego files for encoding
Status open_encode_files(EncodeInfo *encInfo)
{

    encInfo->fptr_src_image=fopen(encInfo->src_image_fname,"rb");  //open source image file in read mode
    if(encInfo->fptr_src_image==NULL)
    {
        perror("fopen");
        fprintf(stderr,"ERROR: Unable to open file %s\n",encInfo->src_image_fname);  //log error if source file couldn't be opened

        return e_failure;
    }

    encInfo->fptr_secret=fopen(encInfo->secret_fname, "r");  //open secret image file in read mode
    if(encInfo->fptr_secret==NULL)
    {
        perror("fopen");
        fprintf(stderr,"ERROR: Unable to open file %s\n", encInfo->secret_fname);  //log error if secret file couldn't be opened

        return e_failure;
    }

    encInfo->fptr_stego_image=fopen(encInfo->stego_image_fname,"wb");  //open stego image file in write mode

    if(encInfo->fptr_stego_image==NULL)
    {
        perror("fopen");
        fprintf(stderr,"ERROR: Unable to open file %s\n",encInfo->stego_image_fname);  //log error if stego image file couldn't be created

        return e_failure;
    }

    return e_success;  //all files opened successfully
}

//Check_capacity function: Verify if source image can hold encoded secret file and metadata
Status check_capacity(EncodeInfo *encInfo)
{
    uint img_size=get_image_size_for_bmp(encInfo->fptr_src_image);  //get total image capacity in bytes from BMP file
    encInfo->image_capacity=img_size;

    uint file_size=get_file_size(encInfo->fptr_secret);  //get size of the secret file in bytes

    if(file_size==0)  //exit if secret string is empty
    {
        printf("STATUS: Secret file is empty. Nothing to encode.\n");
        return e_failure;
    }
    encInfo->size_secret_file=file_size;

    char *extn=strrchr(encInfo->secret_fname,'.');  //extract and validate the extension of the secret file
    if (extn==NULL||(strcmp(extn, ".txt")!=0&&strcmp(extn, ".c")!=0&&strcmp(extn,".sh")!=0))
    {
        printf("ERROR: Unsupported file extension → %s\n", extn ? extn : "NULL");
        return e_failure;
    }

    strcpy(encInfo->extn_secret_file,extn);  //store the valid extension in encInfo and log it
    printf("Secret file extension → %s\n",extn);

    int size=54+(strlen(MAGIC_STRING)*8)+(4*8)+(strlen(encInfo->extn_secret_file)*8)+(4*8)+(file_size*8);  //calculate total encoding size needed: header + magic string + extn size + file size

    if(encInfo->image_capacity>size)  //compare image capacity with required size for encoding
    {
        printf("STATUS: Capacity check passed. Sufficient space available in source image.\n");
        return e_success;
    }
    else
    {
        printf("ERROR: Capacity check failed. Source image does not have enough space to embed the secret file.\n");
        return e_failure;
    }
}

//Copy_bmp_header function: Copy 54-byte BMP header from source to destination image
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    fseek(fptr_src_image,0,SEEK_SET);  //set file pointer to beginning of source image
    fseek(fptr_dest_image,0,SEEK_SET);  //set file pointer to beginning of destination image

    char header[54];  
    fread(header,54,1,fptr_src_image);  //read 54-byte BMP header from source image 
    fwrite(header,54,1,fptr_dest_image);  //write BMP header to destination image

    if(ftell(fptr_src_image)==ftell(fptr_dest_image))  //header copied successfully
    {
        printf("STATUS: BMP header (54 bytes) copied from source to stego image\n");
        return e_success;
    }
    else  //header copy failed
    {
        printf("ERROR: Failed to copy BMP header.\n");
        return e_failure;
    }
    fseek(fptr_src_image, 0, SEEK_SET);
    fseek(fptr_dest_image, 0, SEEK_SET);
}

//Encode_magic_string function: Embed each byte of magic string into LSBs of image data
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    char arr[8];  //buffer to hold 8 bytes of image data
    for(int i=0;i<strlen(magic_string);i++)  //loop through each character of the magic string
    {
        fread(arr,8,1,encInfo->fptr_src_image);  //read 8 bytes from source image

        encode_byte_to_lsb(magic_string[i],arr);  //function call to encode one character into LSBs of image data

        fwrite(arr,8,1,encInfo->fptr_stego_image);  //write modified bytes to stego image
    }
    return e_success;  //return success after encoding all characters
}

//Encode_secret_file_extn_size function: Embed extension size into LSBs of image data
Status encode_secret_file_extn_size(int size, EncodeInfo *encInfo)
{
    char arr[32];  //buffer to hold 32 bytes of image data
    fread(arr,32,1,encInfo->fptr_src_image);  //read 32 bytes from source image
    encode_size_to_lsb(size,arr);  //function call to encode extension size into LSBs of image data
    fwrite(arr,32,1,encInfo->fptr_stego_image); //write modified bytes to stego image

    return e_success;  //return success after encoding extension size
}

//Encode_secret_file_extn function: Embed secret file extension into LSBs of image data
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    char arr[8];  //buffer to hold 8 bytes of image data

    for(int i=0;i<strlen(file_extn);i++)  //loop through each character of the file extension
    {
        fread(arr,8,1,encInfo->fptr_src_image);  //read 8 bytes from source image
        encode_byte_to_lsb(file_extn[i],arr);  //function call to encode one character of extension into LSBs

        fwrite(arr,8,1,encInfo->fptr_stego_image);  //write modified bytes to stego image
    }
    return e_success;  //return success after encoding extension
}

//Encode_secret_file_size function: Embed secret file size into LSBs of image data
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    char arr[32];  //buffer to hold 32 bytes of image data
    fread(arr,32,1,encInfo->fptr_src_image);  //read 32 bytes from source image
    encode_size_to_lsb(file_size,arr);  //function call to encode secret file size into LSBs of image data
    fwrite(arr,32,1,encInfo->fptr_stego_image);  //write modified bytes to stego image

    return e_success;  //return success after encoding file size
}

//Encode_secret_file_data function: Embed secret file content byte-by-byte into LSBs of image data
Status encode_secret_file_data(EncodeInfo *encInfo)
{
    rewind(encInfo->fptr_secret);  //reset secret file pointer to beginning

    for (int i=0;i<encInfo->size_secret_file;i++)  //loop through each byte of the secret file
    {
        int secret_byte_int=fgetc(encInfo->fptr_secret);  //read one byte from secret file
        if (secret_byte_int == EOF)  //check for unexpected EOF
        {
            printf("ERROR: Unexpected EOF encountered while reading secret file data.\n");
            return e_failure;
        }
        
        char ch_byte=(char)secret_byte_int;  //cast byte to char for encoding
        char byte_buff[8];  //buffer to hold 8 bytes of image data

        fread(byte_buff, 8, 1, encInfo->fptr_src_image);  //read 8 bytes from source image
        encode_byte_to_lsb(ch_byte, byte_buff);   //function call to encode secret byte into LSBs of image data
        fwrite(byte_buff, 8, 1, encInfo->fptr_stego_image);  //write modified bytes to stego image
    }

    return e_success;  //return success after encoding all secret data
}

//Copy_remaining_img_data function: Copy remaining image data from source to destination
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char buffer[1024];  //buffer to hold chunks of image data
    size_t bytes;

    while((bytes=fread(buffer, 1, sizeof(buffer), fptr_src))>0)  //read and write remaining image data in chunks
    {
        fwrite(buffer, 1, bytes, fptr_dest);
    }

    return e_success;  //return success after copying all remaining data
}

//Encode_byte_to_lsb function: Embed one byte into LSBs of 8 image bytes
Status encode_byte_to_lsb(char data, char *image_buffer)
{
    for(int i=7;i>=0;i--)  //loop through each bit of the data byte (MSB to LSB)
    {
        image_buffer[7-i]=image_buffer[7-i]&~1;  //clear the LSB of the current image byte

        image_buffer[7-i]=image_buffer[7-i]|((data >> i)&1);  //set the LSB with the corresponding bit from data

    }

    return e_success;  //return success after encoding the byte
}

//Encode_size_to_lsb function: Embed 32-bit integer size into LSBs of 32 image bytes
Status encode_size_to_lsb(int size, char *image_buffer)
{
    for(int i=31;i>=0;i--)  //loop through each bit of the size integer (MSB to LSB)
    {
        image_buffer[31-i]=image_buffer[31-i]&~1;  //clear the LSB of the current image byte
        image_buffer[31-i]=image_buffer[31-i]|((size >> i)&1);  //set the LSB with the corresponding bit from size
    }

    return e_success;  //return success after encoding the size
}

Status do_encoding(EncodeInfo *encInfo)
{
    //Step 1: Open files
    if(open_encode_files(encInfo)==e_success)
    {
        printf("STATUS: Source image loaded → %s\n",encInfo->src_image_fname);
        printf("STATUS: Secret file loaded → %s\n",encInfo->secret_fname);
        printf("STATUS: Stego image ready → %s\n",encInfo->stego_image_fname);
    }
    else
    {
        printf("ERROR: Failed to open one or more files. Please check the source image,secret file,and stego image paths.\n");
        return  e_failure; 
    }
    printf("STATUS: All required files successfully opened. Proceeding to next step...\n");

    //Step 2: Capacity check
    if(check_capacity(encInfo)==e_success)
    {
        printf("STATUS: Capacity verified. Proceeding with encoding...\n");
    }
    else
    {
        printf("ERROR: Insufficient capacity. The secret file is too large for the given source image.\n");
    }
    
    //Step 3: Copy BMP header
    printf("STATUS: Copying BMP header from source to stego image...\n");
    if(copy_bmp_header(encInfo->fptr_src_image,encInfo->fptr_stego_image)==e_success)
    {
        printf("STATUS: BMP header copied successfully.\n");
        fseek(encInfo->fptr_src_image, 54, SEEK_SET);
        fseek(encInfo->fptr_stego_image, 54, SEEK_SET);
    }
    else
    {
        printf("ERROR: Failed to copy BMP header.\n%s may not support embedding %s\n",encInfo->src_image_fname,encInfo->secret_fname);
        return e_failure;
    }
    
    //Step 4: Encode magic string
    printf("STATUS: Encoding magic string → \"%s\"\n", MAGIC_STRING);
    if(encode_magic_string(MAGIC_STRING,encInfo)==e_success)
    {
        printf("STATUS: Magic string encoded successfully.\n");
    }
    else
    {
        printf("ERROR: Failed to encode magic string.\n");
        return e_failure;
    }

    //Step 5: Encode secret file extension size to image
    int extn_size = strlen(encInfo->extn_secret_file); // or however you compute it
    if (encode_secret_file_extn_size(extn_size, encInfo) == e_success)
    {
        printf("STATUS: Secret file extension size encoded successfully.\n");
    }
    else
    {
        printf("ERROR: Failed to encode secret file extension size.\n");
        return e_failure;
    }

    //Step 6: Encode secret file extension
    printf("STATUS: Encoding file extension → %s\n", encInfo->extn_secret_file);
    if(encode_secret_file_extn(encInfo->extn_secret_file,encInfo)==e_success)
    {
        printf("STATUS: File extension encoded successfully.\n");  
    }
    else
    {
        printf("ERROR: Failed to encode file extension.\n");
        return e_failure;
    }
    

    //Step 7: Encode secret file size
    printf("STATUS: Encoding secret file size → %u bytes\n", encInfo->size_secret_file);
    if(encode_secret_file_size(encInfo->size_secret_file,encInfo)==e_success)
    {
        printf("STATUS: File size encoded successfully.\n");
    }
    else
    {
        printf("ERROR: Failed to encode file size.\n");
        return e_failure;
    }
    
    //Step 8: Encode secret file data 
    printf("STATUS: Encoding secret file data → %s\n",encInfo->secret_fname);
    if(encode_secret_file_data(encInfo)==e_success)
    {
        printf("STATUS: Secret file data encoded successfully.\n");  
    }
    else
    {
        printf("ERROR: Failed to encode secret file data.\n");
        return e_failure;
    }
    
    //Step 9: Copy remaining image data
    printf("STATUS: Copying remaining image data to stego image...\n");
    if(copy_remaining_img_data(encInfo->fptr_src_image,encInfo->fptr_stego_image)==e_success)
    {
        printf("STATUS: Remaining image data copied successfully.\n");
    }
    else
    {
        printf("ERROR: Failed to copy remaining image data.\n");
        return e_failure;
    }
    
    //Final status
    printf("STATUS: ## Encoding completed successfully ##\n");
    return e_success;

}