#include <stdio.h>
#include "decode.h"
#include "types.h"
#include <string.h>
#include "common.h"
#include "encode.h"

EncodeInfo encInfo;

Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    //validating .bmp file
    if((strstr(argv[2],".bmp")==NULL))
    {
        printf("Image file 1 must end with .bmp!\n");
        return e_failure;
    }
    //storing the bmp file name
    decInfo->stego_image_fname=argv[2];

    //validating output file 
    //if not provided, then create by default
    if(argv[3]==NULL)
    {
        decInfo->secret_fname="stego_secret.txt";
        printf("stego,bmp file automatically selected\n");
    }
    else
    {
        //if provided, store the name
        if(strstr(argv[3],".txt")==NULL)
        {
            printf("Secret file 2 must end with .txt!");
            return e_failure;
        }
        decInfo->secret_fname=argv[3];
        printf("Stego file successfull\n");
    }
    //no failures return e_success
    return e_success;
}
/* Start the decoding by calling one by one functions
*/
Status do_decoding(DecodeInfo *decInfo)
{
    printf("STEP::\tStarting Decoding\n");
    //calling open file function
    printf("INFO:\tSKIP the header\n");
    printf("INFO:\tOpening required files\n");
    if(open_files_for_decode(decInfo)!=e_success)
        return e_failure;
    printf("INFO:\tOpened %s\n",decInfo->stego_image_fname);
    printf("INFO:\tOpened %s\n", decInfo->secret_fname);
    printf("DONE:\tFiles opened successfully\n");

    //calling decode magic string function
    if(decode_magic_string(decInfo)!=e_success)
        return e_failure;
    printf("DONE:\tDecoded Magic string\n");

    //Function call to decode size of extn secret file
    if(decode_secret_file_extn_size(decInfo)!=e_success)
        return e_failure;
    printf("DONE:\tExtension size is decoded\n");

    //function call to decode extnsion secret file
    if(decode_secret_file_extn(decInfo)!=e_success)
        return e_failure;
    printf("DONE:\tExtension data is decoded\n");

    //function call to decode secret file size
    if(decode_secret_file_size(decInfo)!=e_success)
        return e_failure;
    printf("DONE:\tSecret file size decoded successfully\n");

    //function call to decode the secret file data
    if(decode_secret_file_data(decInfo)!=e_success)
        return e_failure;
    printf("DONE:\tSecret data is decoded successfully\n");

}

/*
Description: Function to open required files
*/

Status open_files_for_decode(DecodeInfo *decInfo)
{
    //first skip the header of 54 bytes
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "rb");
    
    if (!decInfo->fptr_stego_image)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open %s\n", decInfo->stego_image_fname);
        return e_failure;
    }

    decInfo->fptr_secret = fopen(decInfo->secret_fname, "wb");
    if (!decInfo->fptr_secret)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open %s\n", decInfo->secret_fname);
        return e_failure;
    }

    return e_success;
}


//Description: Function definition to decode the bytes from lsb
char decode_byte_from_lsb(unsigned char *image_buffer)
{
    unsigned char ch = 0;
    for(int i=0;i<8;i++)
    {
        char get =image_buffer[i] & 1;
        ch =ch | (get<<i);
    }
    return ch;
}

//Decription: Function definition to decode the size from lsb
int decode_size_from_lsb(char *buffer)
{
    int size=0;
    for(int i=0;i<32;i++)
    {
        int get = buffer[i] & 1;
        size=size | (get<<i);
    }
    return size;
}


//function definition to decode the magic string from stego image
Status decode_magic_string(DecodeInfo *decInfo)
{
    unsigned char image_buffer[8];

    int i;
    /* Skip BMP header (always 54 bytes) */
    fseek(decInfo->fptr_stego_image, 54, SEEK_SET);

    for(i=0;i<2;i++)
    {
        fread(image_buffer,8,1,decInfo->fptr_stego_image);

        decInfo->magic_str[i]=decode_byte_from_lsb(image_buffer);
    }

    decInfo->magic_str[i]='\0';

    printf("DATA:\tDecoded magic: %s\n",decInfo->magic_str);

    /*if (strcmp(MAGIC_STRING,decInfo->magic_str) != 0)
    {
        printf("ERROR: magic string is not matching!\n");
        return e_failure;
    }
    printf("Magic string decoded is matching successfully\n");
    */
    return e_success;
}

//function definition to decode the size of secret file extension 
Status decode_secret_file_extn_size(DecodeInfo *decInfo)
{
    char buffer[32];

    /* Read next 32 bytes from image (each byte carries 1 bit in its LSB) */
    if(fread(buffer, 1,32, decInfo->fptr_stego_image)!=32)
    {
        printf("ERROR: NOT READING FROM FILE\n");
        return e_failure;
    }
    decInfo->size_of_extn = decode_size_from_lsb(buffer);
    printf("DATA:\tSize of secret file extn:%d\n",decInfo->size_of_extn);
    //printf("size:%ld\n",encInfo.file_extn_size);

    
    
    return e_success;
}

//function definition to decode secret file extension
Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    unsigned char image_buffer[8];

    if (decInfo->size_of_extn <= 0 || decInfo->size_of_extn > 16) 
    {
        printf("ERROR: invalid extension size: %d\n", decInfo->size_of_extn);
        return e_failure;
    }

    for (int i = 0; i < decInfo->size_of_extn; i++)
    {
        if (fread(image_buffer, 8, 1, decInfo->fptr_stego_image) != 1)
        {
            printf("ERROR: unable to read bytes for extn\n");
            return e_failure;
        }
        decInfo->extn_secret_file[i] = decode_byte_from_lsb(image_buffer);
    }
    decInfo->extn_secret_file[decInfo->size_of_extn] = '\0';
    printf("DATA:\tDecoded secret file extn: %s\n", decInfo->extn_secret_file);
    return e_success;
}

//function definition of decode secret file size
Status decode_secret_file_size(DecodeInfo *decInfo)
{
    char buffer[32];

    /* Read next 32 bytes from image (each byte carries 1 bit in its LSB) */
    if(fread(buffer, 1,32, decInfo->fptr_stego_image)!=32)
    {
        printf("ERROR: NOT READING FROM FILE\n");
        return e_failure;
    }
    decInfo->secret_data_size = decode_size_from_lsb(buffer);  
    printf("DATA:\tSize of Secret file:%ld\n",decInfo->secret_data_size);
    return e_success;
}

//function definition for decode secret file data
Status decode_secret_file_data(DecodeInfo *decInfo)
{
    unsigned char image_buffer[8];
    unsigned char ch;

    for (int i = 0; i < decInfo->secret_data_size; i++)
    {
        if (fread(image_buffer, 8, 1, decInfo->fptr_stego_image) != 1)
        {
            printf("ERROR: unable to read bytes\n");
            return e_failure;
        }

        ch = decode_byte_from_lsb(image_buffer);

        // write one byte to output file
        fputc(ch, decInfo->fptr_secret);
    }
    printf("DATA:\t Decoded data Stored in %s\n",decInfo->secret_fname);
    return e_success;
}


