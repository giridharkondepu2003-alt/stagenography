#include <stdio.h>
#include "encode.h"
#include "types.h"
#include "decode.h"
#include <string.h>

int main(int argc,char *argv[])
{
    EncodeInfo encInfo;
    DecodeInfo decInfo;
    uint img_size;
    OperationType op_type = check_operation_type(argv);
    if(op_type == e_encode)
    {
        if(read_and_validate_encode_args(argv,&encInfo)==e_success)
        {
            //printf("text:%s\n",encInfo.extn_secret_file);
            //printf("size:%ld\n",encInfo.file_extn_size);
            printf("STEP: Read and Validation is successfull ::---\n");
            if(do_encoding(&encInfo)!=e_success)
                return e_failure;
            printf("DONE:\tEncoding is successfull \n");

            fclose(encInfo.fptr_src_image);
            fclose(encInfo.fptr_secret);
            fclose(encInfo.fptr_stego_image);
            
            printf("DONE:\tFiles closed successfully \n");
        }
        else{

            printf("DONE:\tValidation is unsuccessfull\n");

            return 0;
        }
    }
    else if(op_type == e_decode)
    {
        if(read_and_validate_decode_args(argv,&decInfo)==e_success)
        {
            
            printf("STEP: Read and Validation is successfull\n");
            do_decoding(&decInfo);
            //printf("Decoding is successfull\n");


        }
    }


    return 0;

}
