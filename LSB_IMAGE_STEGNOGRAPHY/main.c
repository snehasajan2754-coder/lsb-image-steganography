/*
NAME           : SNEHA SAJAN
REG_NO         : 25017_030
START DATE     : 26/09/2025
END DATE       : 13/10/2025

DESCRIPTION    :LSB (Least Significant Bit) image steganography is a technique used to hide secret data within a digital image.
                It works by replacing the least significant bits of pixel values with bits of the secret message.
                Since these bits contribute have small effect on the overall color, the visual quality of the image remains unchanged.
                The hidden data can later be extracted using a decoding algorithm.
                                           The code encodes '.txt','.sh' and '.c' file to the image .Here '.bmp' file is used as image .
    
SAMPLE INPUT   :./a.out -e beautiful.bmp secret.sh // {encoding}
                ./a.out -d default.bmp secretdata  //{decoding}

SAMPLE OUTPUT [encoding] :
STATUS: Source image loaded → beautiful.bmp
STATUS: Secret file loaded → secret.sh
STATUS: Stego image ready → default.bmp
STATUS: All required files successfully opened. Proceeding to next step...
width = 1024
height = 768
Secret file extension → .sh
STATUS: Capacity check passed. Sufficient space available in source image.
STATUS: Capacity verified. Proceeding with encoding...
STATUS: Copying BMP header from source to stego image...
STATUS: BMP header (54 bytes) copied from source to stego image
STATUS: BMP header copied successfully.
STATUS: Encoding magic string → "#*"
STATUS: Magic string encoded successfully.
STATUS: Secret file extension size encoded successfully.
STATUS: Encoding file extension → .sh
STATUS: File extension encoded successfully.
STATUS: Encoding secret file size → 20 bytes
STATUS: File size encoded successfully.
STATUS: Encoding secret file data → secret.sh
STATUS: Secret file data encoded successfully.
STATUS: Copying remaining image data to stego image...
STATUS: Remaining image data copied successfully.
STATUS: ## Encoding completed successfully ##

SAMPLE OUTPUT [decoding] :
STATUS: Stego image loaded → default.bmp
STATUS: Stego image successfully opened. Proceeding to next step...
STATUS: Skipping BMP header (54 bytes)...
STATUS: BMP header skipped. Ready to decode embedded data.
STATUS: Verifying magic string...
STATUS: Magic string verified successfully.
STATUS: Decoding secret file extension size...
STATUS: Extension size decoded → 3 bytes
STATUS: Extension size decoded → 3 bytes
STATUS: Decoding secret file extension and opening output file...
STATUS: Output file opened successfully.
STATUS: Decoding secret file size...
STATUS: Secret file size decoded → 20 bytes
STATUS: Decoding secret file data...
STATUS: File pointer position after decoding data: 318
STATUS: Secret file data decoded and written to output file.
STATUS: ## Decoding completed successfully ##
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "encode.h"
#include "types.h"
#include "decode.h"
OperationType check_operation_type(char *symbol);//Check_operation_type Function to determine operation type based on input symbol

int main(int argc, char *argv[])  //entry point with command-line arguments
{

    // Step 1 : Check the argc >= 4 true - > step 2
    // Step 2 : Call the check_operation_type(argv[1]) == e_encode )) true - > step 3
    // Step 3 : Declare structure variable EncodeInfo enc_info
    // Step 4 : Call the read_and_validate_encode_args(argv,&enc_info)== e_success)
    //  true -> Step 5 , false - > terminate the program
    // Step 5 : Call the do_encoding (&encInfo);
    if(argc<3||argc>5)  //validate argument count for encode/decode operations
    {
        printf("Error: Invalid number of arguments.\n");
        printf("To encode: %s -e <cover_image.bmp> <secret(.txt/.c/.sh)>\n",argv[0]);
        printf("To decode: %s -d <stego_image.bmp> <output(.txt/.c/.sh)>\n",argv[0]);
        return 1;
    }

    OperationType op_type=check_operation_type(argv[1]);  //determine operation type from argument

    if(op_type==e_encode)  //if operation is encoding
    {
        if(argc>=4&&argc<=5)
        {
            EncodeInfo enc_info;  //declare structure to hold encoding info
            if(read_and_validate_encode_args(argv,&enc_info)==e_success)  //validate encode arguments
            {
                do_encoding(&enc_info);  //perform encoding
            }
            else
            {
                printf("Error: Validation of encode arguments failed.");
                return 1;
            }
        }
        else
        {
            printf("Error: Invalid number of arguments for encode operation.\n");
            printf("To encode: %s -e <cover_image.bmp> <secret.txt>\n", argv[0]);
            return 1;
        }
    }
    else if(op_type==e_decode)  //if operation is decoding
    {
        if(argc>=3&&argc<=4)  //validate argument count for decoding
        {
            DecodeInfo dec_info;  //declare structure to hold decoding info
            if(read_and_validate_decode_args(argv,&dec_info)==e_success)  //validate decode arguments
            {
                do_decoding(&dec_info);  //perform decoding
            }
            else
            {
                return 1;
            }
        }
        else
        {
            printf("Error: Invalid number of arguments for decode operation.\n");
            printf("Usage: %s -d <stego_image.bmp> <output.txt>\n", argv[0]);
            return 1;
        }
    }
    else
    {
        printf("Error: Unsupported operation '%s'. Use -e for encode or -d for decode.\n", argv[1]);
        return 1;
    }

    return 0;
}    

OperationType check_operation_type(char *symbol) //Check_operation_typFunction to identify operation type from symbol
{
    // Step 1 : Check whether the symbol is -e or not true - > return e_encode false -> Step 2
    // Step 2 : Check whether the symbol is -d or not true - > return e_decode false -> return e_unsupported
    if(strcmp(symbol,"-e")==0)  //if symbol is "-e", return encode
    {
        return e_encode;
    }
    else if(strcmp(symbol,"-d")==0)  //if symbol is "-d", return decode
    {
        return e_decode;
    }
    else
    {
        return e_unsupported;  //otherwise, return unsupported
    }
}

