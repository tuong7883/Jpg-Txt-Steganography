#include "Steg.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>




unsigned long long PRNG(){
    static unsigned long long seed = 0XFAB6709112FAECDB; //random kid
    seed = (unsigned long long)(0x28E72193108A8FE9) * seed;
    return seed;
}



                                            //0 = extract only 1 = extract & insert
int BitsOp(jpgimage* image,byte bits,int** gridtable,int mode ){
    static int comp = 0;
    int block = PRNG() % (image->blocks[comp] * image->nMCUs);

    int extractedbits = (image->CoefficientDiffs[comp][block][gridtable[comp][block] +1]) & 0b11;
    if (mode == 1){
        int C = image->CoefficientDiffs[comp][block][gridtable[comp][block] +1];
        image->CoefficientDiffs[comp][block][gridtable[comp][block] +1] = ((C >> 2) << 2) | bits;
    }
    gridtable[comp][block]++;
    comp = (comp +1) %3;
    return extractedbits;
}

int BytesOp(jpgimage* image,byte _byte,int** gridtable,int mode){
    byte o = 0;
    for (int i = 0 ; i < 4 ; i ++){
        o = (o << 2) |  BitsOp(image,(_byte >> (2*(3-i)))&0b11,gridtable,mode);
    }
    return o;

}

int StegDecode(jpgimage* image,int** gridtable){
    char txtname[0xFFFF];
    int nsize = 0;
    int txtlength = (BytesOp(image,0 ,gridtable,0) << 8) | BytesOp(image,0 ,gridtable,0);
    for (int i = 0 ; i <txtlength ; i++){
        txtname[nsize] = BytesOp(image,0 ,gridtable,0);
        nsize++;
    }
    txtname[nsize] = 0;
    FILE* outputtxt = fopen("ou.txt","wb");
    int payloadlength = (BytesOp(image,0 ,gridtable,0) << 16) | (BytesOp(image,0 ,gridtable,0) << 8)| (BytesOp(image,0 ,gridtable,0));
    for (int i = 0 ; i <payloadlength ; i++){
        int a = BytesOp(image,0 ,gridtable,0);
        fputc(a,outputtxt);
    }
    fclose(outputtxt);
}
int StegEncode(jpgimage* image,int** gridtable){
    char buffer[0xFFFF];
    
    printf("Image's not encoded, enter txt name to encode (remember to include .txt): ");
    scanf("%s",buffer);
    FILE* txtfile = fopen(buffer,"rb");
    if (txtfile == NULL){
        return 0;
    }
    
    unsigned int filenamelength  = strlen(buffer);
    unsigned long long payloadlength = 0;
    byte* Payload = calloc(0xFFFFFF,sizeof(byte));
    while (1){
        int c = getc(txtfile);
        if (c == -1){
            break;
        }
        Payload[payloadlength] = c;
        payloadlength++;
    }
    
    BytesOp(image,filenamelength >> 8,gridtable,1 );
    BytesOp(image,filenamelength & 0xFF,gridtable,1 );


    for (int i = 0 ; i < filenamelength ; i++){
        BytesOp(image,buffer[i],gridtable,1 );
    }

    BytesOp(image,(payloadlength >> 16 ) & 0xFF,gridtable,1 );
    BytesOp(image,(payloadlength >> 8 ) & 0xFF,gridtable,1 );
    BytesOp(image,payloadlength  & 0xFF,gridtable,1 );

    for (int i = 0 ; i < payloadlength ; i++){
        BytesOp(image,Payload[i],gridtable,1 );
    }
    free(Payload);
    fclose(txtfile);
}

int Steg(jpgimage* image){
    int comp = 0;
    unsigned long long magic = 0x85EBCD941FACC829;
    unsigned long long MagicbytesCheck = 0;
    int* gridtable[3] =
    {
        calloc(image->blocks[0] * image->nMCUs,sizeof(int)),
        calloc(image->blocks[1]* image->nMCUs,sizeof(int)),
        calloc(image->blocks[2]* image->nMCUs,sizeof(int)),
    }
    ;
    for (int i = 0 ; i < 8 ; i++){
        MagicbytesCheck =  (MagicbytesCheck << 8) | BytesOp(image,(magic >> (8*(7-i)))&0xFF,gridtable,1);
    }
    
    
    if (magic != MagicbytesCheck){
        StegEncode(image, gridtable);
    } else {
        StegDecode(image, gridtable);
        return 1;
    }
    free(gridtable[0]);
    free(gridtable[1]);
    free(gridtable[2]);
    return 0;
}
