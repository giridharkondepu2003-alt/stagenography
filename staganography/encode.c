#include <stdio.h>
#include "encode.h"
#include "types.h"
#include <string.h>
#include "common.h"

/* Function Definitions */

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */

OperationType check_operation_type(char *argv[])
{
    if(strcmp(argv[1],"-e")==0)
        return e_encode;
    else if(strcmp(argv[1],"-d")==0)
        return e_decode;
    else
        return e_unsupported;
}

/* Function: Read and validation for encode
 * Description: To check the command line arguments given by the user
   and saving them in the variables
 * Checking: ".bmp" ,".txt" is given by the user
*/
Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    if((strstr(argv[2],".bmp")==NULL))
    {
        printf("Image file 1 must end with .bmp!\n");
        return e_failure;
    }
    encInfo->src_image_fname=argv[2];

    if(strstr(argv[3],".txt")==NULL)
    {
        printf("Secrete file must end with .txt!\n");
        return e_failure;
    }
    

    // Extract and store extension
    char *extn = strchr(argv[3], '.');
    if (extn == NULL)
    {
        printf("ERROR: Secret file has no extension\n");
        return e_failure;
    }
    strcpy(encInfo->extn_secret_file,extn);
    encInfo->secret_fname=argv[3];
    encInfo->file_extn_size=strlen(encInfo->extn_secret_file);


    //printf("Secret file extension: %s\n", extn);

    if(argv[4]==NULL)
    {
        encInfo->stego_image_fname="stego.bmp";
    }
    else
    {
        if(strstr(argv[4],".bmp")==NULL)
        {
            printf("Stego file 3 must end with .bmp!");
            return e_failure;
        }
        encInfo->stego_image_fname=argv[4];
    }

    return e_success;
}
/*
 * Function : Do encoding 
 * Description: To do encoding step by step by calling each function 
   and checking each step is encoded successfully or return e_failure if not done.
 * Output: if all steps success it returns e_success

*/

Status do_encoding(EncodeInfo *encInfo)
{
    printf("STEP::\tStart Encoding Data \n");
    if(open_files(encInfo)!=e_success)
        return e_failure;
    
    if(check_capacity(encInfo)!=e_success)
        return e_failure;
    printf("DONE:\theck capacity is successfull\n");

    if(copy_bmp_header(encInfo->fptr_src_image,encInfo->fptr_stego_image)!=e_success)
        return e_failure;
    printf("DONE:\tCopied bmp header successfully\n");
    
    if(encode_magic_string(MAGIC_STRING,encInfo)!=e_success)
        return e_failure;
    printf("DONE:\tEncoded Magic string successfully\n");

    if(encode_secret_file_extn_size(strlen(encInfo->extn_secret_file),encInfo)!=e_success)
        return e_failure;
    printf("DONE:\tSecret File Extn successfull\n");

    if(encode_secret_file_extn(encInfo->extn_secret_file,encInfo)!=e_success)
        return e_failure;
    printf("DONE:\tEncodeing Secret file Extn successfull\n");

    if(encode_secret_file_size(encInfo->size_secret_file,encInfo)!=e_success)
        return e_failure;
    printf("DONE:\tEncode of secret data size successfull\n");

    if(encode_secret_file_data(encInfo)!=e_success)
        return e_failure;
    
    
    
    if(copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image) != e_success)
        return e_failure;
    
    
    return e_success;
}
/*
 * Description: Get the dimensions of the bmp image to check the image capacity
 * Output : width and height of the image
*/

uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("INFO::Width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("INFO::Height = %u\n", height);

    // Return image capacity
    return width * height * 3;
}


uint get_file_size(FILE *fptr)
{
    fseek(fptr,0,SEEK_END);

    return ftell(fptr);
}

/* 
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */
Status open_files(EncodeInfo *encInfo)
{
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "r");
    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR:\tUnable to open file %s\n", encInfo->src_image_fname);

    	return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "r");
    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);

    	return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "w");
    // Do Error handling
    if (encInfo->fptr_stego_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);

    	return e_failure;
    }
    printf("INFO:\tOpened %s\n",encInfo->src_image_fname);
    printf("INFO:\tOpened %s\n",encInfo->secret_fname);
    printf("INFO:\tOpened %s\n",encInfo->stego_image_fname);
    printf("INFO:\tDone\n");
    printf("DONE:\tFiles are opened successful \n");

    // No failure return e_success
    return e_success;
}

/*
 *Description: Get the image capacity and size of secret file and 
  check the image capacity is greater than secret file and return 
  e_success if greater

*/
Status check_capacity(EncodeInfo *encInfo)
{
    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);
    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);

    if(encInfo->image_capacity > 16+32+32+32+(encInfo->size_secret_file*8))
    {
        return e_success;
    }
    else{
        printf("Error: Not enough space available\n");
        return e_failure;
    }
}

/*
 Description: Read the header from source image to destination image
 successfully copied return e_success
*/
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    char arr[54];

    fseek(fptr_src_image,0,SEEK_SET);
    fread(arr,54,1,fptr_src_image);
    fwrite(arr,54,1,fptr_dest_image);

    return e_success;
}
/*
 *Decription: Read the data from the source image header and encode the bytes 
  and write then in the destination image file header
*/
Status encode_data_to_image(char *data, int size, FILE *fptr_src_image, FILE *fptr_stego_image)
{
    unsigned char buffer[8];
    for(int i=0;i<size;i++)
    {
        fread(buffer,8,1,fptr_src_image);
        if(encode_byte_to_lsb(data[i],buffer)!=e_success)
            return e_failure;
        fwrite(buffer,8,1,fptr_stego_image);
    }

    return e_success;
}

/*
 * Description: Encode the data by byte
*/
Status encode_byte_to_lsb(char data, char *image_buffer)
{
    for(int i=0;i<8;i++)
    {
        image_buffer[i]=(image_buffer[i] & 0xFE) | ((data >> i) & 1);
    }

    return e_success;
}

/*
 *Description: Encode the size to lsb
*/
Status encode_size_to_lsb(int data, char *buffer)
{
    for(int i=0;i<32;i++)
    {
        buffer[i]=(buffer[i] & 0xFE) | ((data >>i) & 1);
    }
    return e_success;
}

/*
 *Description: Get a magic string from user and encode it and insert it in 
  destination image
*/
Status encode_magic_string(char *magic_string, EncodeInfo *encInfo)
{
    printf("INFO:\tEncoding Magic String Signature\n");
    if(encode_data_to_image(magic_string,strlen(magic_string),encInfo->fptr_src_image,encInfo->fptr_stego_image)==e_success)
        return e_success;
}

/*
 *Description: Get the extn file size and encode the size 
 and write it in destination image header 
*/
Status encode_secret_file_extn_size(long file_size,EncodeInfo *encInfo)
{
    printf("INFO:\tEncoding %s File extension size\n",encInfo->secret_fname);
    char buffer[32];
    fread(buffer,1,32,encInfo->fptr_src_image);
    if(encode_size_to_lsb(file_size,buffer)!=e_success)
        return e_failure;
    fwrite(buffer,1,32,encInfo->fptr_stego_image);
    
    return e_success;
}

/*
 *Description: Get the secret file extn and encode the data in it
 */
Status encode_secret_file_extn(char *file_extn, EncodeInfo *encInfo)
{
    printf("INFO:\tEncoding %s File Extension\n",encInfo->secret_fname);
    if(encode_data_to_image(file_extn,strlen(file_extn),encInfo->fptr_src_image,encInfo->fptr_stego_image)==e_success)
        return e_success;
}

/*
 *Description: Get the secret file data size and encode the size 
  and write in the destination file
  fread->from source image
  encode the size with source image bytes
  fwrite->Into the destination image
*/
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    printf("INFO:\tEncoding %s File Size\n",encInfo->secret_fname);
    unsigned char buffer[32];

    fread(buffer,1,32,encInfo->fptr_src_image);
    if(encode_size_to_lsb(file_size,buffer) != e_success)
        return e_failure;
    fwrite(buffer,1,32,encInfo->fptr_stego_image);

    return e_success;
}

/*
 *Description: Get the bits from source image and encode with secret data
 and write the encoded data in the destination data
*/

Status encode_secret_file_data(EncodeInfo *encInfo)
{
    printf("INFO:\tEncoding %s File data\n",encInfo->secret_fname);
    fseek(encInfo->fptr_secret,0,SEEK_SET);
    unsigned char buffer[8];
    char data_byte;
    for(int i=0;i<encInfo->size_secret_file;i++)
    {
        fread(&data_byte,1,1,encInfo->fptr_secret);
        fread(buffer,1,8,encInfo->fptr_src_image);
        encode_byte_to_lsb(data_byte,buffer);
        fwrite(buffer,1,8,encInfo->fptr_stego_image);
    }
    return e_success;
}
/*
 * Description: Copy the remaining bits after the header from source image
   and write it in the Destination image
*/

Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    printf("INFO:\tCopying Leftover Data\n");
    char ch;
    while (fread(&ch, 1, 1, fptr_src) == 1)
    {
        fwrite(&ch, 1, 1, fptr_dest);
    }

    return e_success;
}
