#include "Parser.h"
#include "Steg.h"
#include "Builder.h"
#include <stdio.h>
int main(){
    jpgimage* input_image = InitializeJpgStruct();
    
    char buffer[1000];
    printf("Enter Jpg file name\n(remember to include .jpg): ");
    scanf("%s",buffer);
    if(JPGParser(input_image,buffer)){
       return 1;
    }
    if (Steg(input_image)){
        return 0;
    }
    printf("Enter output jpg file name\n(remember to include .jpg): ");
    scanf("%s",buffer);

    buildjpg(buffer,input_image);
    return 0;
}