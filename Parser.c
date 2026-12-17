#include <stdio.h>
#include <stdlib.h>
#include "Parser.h"
#include <math.h>

typedef struct
{
    int ncomps;
    int order[3];
    int HuffmanDest[2][3];
    int SS;
    int SE;
    int Ah;
    int Al;
} scaninfo;

//Parsing DQT section (starts with byte FF DB)
int Qtablereader(jpgimage *image, FILE *originaljpg)
{
    int payloadlength = fgetc(originaljpg) * 256 + fgetc(originaljpg);
    byte payload[payloadlength];
    for (int i = 2; i < payloadlength; i++)
    {
        payload[i] = fgetc(originaljpg);
    }
    int index = 2;
    while (1)
    {
        if (index == payloadlength)
        {
            return 0;
        }
        
        byte SD = payload[index]; 
        byte S = SD >> 4;
        byte D = SD & 0x0F; // D: Destination
        image->Qtablesize[D] = S;
        image->Qtables[D] = malloc(sizeof(int) * 64);
        index++;
        if (S == 0)
        {

            for (int i = 0; i < 64; i++)
            {
                image->Qtables[D][i] = payload[index];
                index++;
            }
        }
        else if (S == 1)
        {
            
            for (int i = 0; i < 64; i++)
            {
                image->Qtables[D][i] = payload[index] * 256 + payload[index];
                index++;
                index++;
            }
        }
    }
}

//Parsing SOF section (starts with byte FF C_)
int SOFreader(jpgimage *image, FILE *originaljpg)
{
    int payloadlength = fgetc(originaljpg) * 256 + fgetc(originaljpg);
    byte payload[payloadlength];
    for (int i = 2; i < payloadlength; i++)
    {
        payload[i] = fgetc(originaljpg);
    }
    int index = 2;
    image->precision = payload[index];
    index++;
    image->height = payload[index] * 256 + payload[index + 1];
    index += 2;
    image->width = payload[index] * 256 + payload[index + 1];
    index += 2;
    image->Ncomp = payload[index];
    index++;
    int maxH = -1;
    int maxW = -1;
    // Assuming Comp 1 = Y Comp 2 = Cr Comp 3 = Cb
    for (int i = 0; i < image->Ncomp; i++)
    {
        int comp = payload[index] - 1;
        index++;
        int _H = payload[index] >> 4;
        int _W = payload[index] & 0x0F;
        image->CompRatio[comp][0] = _H;
        image->CompRatio[comp][1] = _W;
        maxH = ((maxH == -1) || (_H > maxH)) ? _H : maxH;
        maxW = ((maxW == -1) || (_W > maxW)) ? _W : maxW;
        image->blocks[comp] = _H * _W;
        index++;
        image->Qtabledest[comp] = payload[index];
        index++;
    }
    image->nMCUs = ceil((double)(image->height) / (double)(maxH * 8)) * ceil((double)(image->width) / (double)(maxW * 8));
    
    
    
    if (image->blocks[0] != 0) {
        image->CoefficientDiffs[0] = malloc(image->nMCUs * sizeof(int *) * image->blocks[0]);
        for (int i = 0; i < (image->nMCUs) * image->blocks[0]; i++)
        {
            image->CoefficientDiffs[0][i] = calloc(64,sizeof(int));
        }
    }
    if (image->blocks[1] != 0) {
        image->CoefficientDiffs[1] = malloc(image->nMCUs * sizeof(int *) * image->blocks[1]);
        for (int i = 0; i < (image->nMCUs) * image->blocks[1]; i++)
        {
            image->CoefficientDiffs[1][i] = calloc(64,sizeof(int));
        }
    }
    if (image->blocks[2] != 0) {
        image->CoefficientDiffs[2] = malloc(image->nMCUs * sizeof(int *) * image->blocks[2]);
        for (int i = 0; i < (image->nMCUs) * image->blocks[2]; i++)
        {
            image->CoefficientDiffs[2][i] = calloc(64,sizeof(int));
        }
    }
    return 0;
}

//Parsing DHT section (starts with byte FF C4)
int Huffmanreader(jpgimage *image, FILE *originaljpg)
{
    int payloadlength = fgetc(originaljpg) * 256 + fgetc(originaljpg);
    byte payload[payloadlength];
    for (int i = 2; i < payloadlength; i++)
    {
        payload[i] = fgetc(originaljpg);
    }
    int index = 2;
    while (1)
    {
        if (index == payloadlength)
        {
            return 0;
        }
        else if (index > payloadlength)
        {
            return 1;
        }
        int CD = payload[index];
        int Class = CD >> 4; // 0 is DC 1 is AC
        int Dest = CD & 0x0F;
        index++;

        for (int i = 0; i < 16; i++)
        {
            image->HuffmanCounts[Class][Dest][i] = (int)payload[index];

            index++;
        }
        int cur = 0;
        for (int i = 0; i < 16; i++)
        {
            for (int j = 0; j < image->HuffmanCounts[Class][Dest][i]; j++)
            {
                for (int k = (cur << (16 - i - 1)); k <= ((cur << (16 - i - 1)) | ((1 << 16 - i - 1) - 1)); k++)
                {
                    image->HuffmanDictionary[Class][Dest][k][0] = payload[index];
                    image->HuffmanDictionary[Class][Dest][k][1] = i + 1;
                }
                cur++;
                index++;
            }
            cur = cur << 1;
        }
    }
}

//filling the bitstream buffer during Scan
void fillbitstream(int* stream, int* bitstreamlength,FILE *originaljpg)
{
    while (*bitstreamlength < 16)
    {
        *bitstreamlength += 8;
        int c = fgetc(originaljpg);
        if (c == 0xFF)
        {
            if (fgetc(originaljpg) != 0){
                printf("tripped");
                *bitstreamlength += 8;
                *stream = (*stream << 16) | 0xFFFF;
                fseek(originaljpg,-2,SEEK_CUR);
                return;
            } else {

            }
        }
        *stream = (*stream << 8) | c;
    }
}

//chopping off part of bitstream (returned value can be the Coefficients in 8x8 tables)
int streamextract(int* stream,int* bitstreamlength,int extractlength){
    int o = *stream >> (*bitstreamlength - extractlength);
    *stream = *stream & ((1 << (*bitstreamlength - extractlength )) - 1);
    *bitstreamlength -= extractlength;
    
    return o;
}

//Entropy data scanning
int Scann(jpgimage *image, FILE *originaljpg, scaninfo info)
{
    int bitstreamlength = 0;
    int stream = 0;
    int EObandruns = 0;
    for (int curMCU = 0; curMCU < image->nMCUs; curMCU++)
    {
        for (int curcomp = 0; curcomp < info.ncomps; curcomp++)
        {
            int comp = info.order[curcomp];
            for (int block = 0; block < image->blocks[comp]; block++)
            {
                if (EObandruns > 0){
                    EObandruns -= 1;
                    continue;
                }
                for (int grid = info.SS; grid <= info.SE; grid++)
                {
                    fillbitstream(&stream,&bitstreamlength,originaljpg);
                    if (grid == 0)
                    {
                        int sixteenindex = (stream) >> (bitstreamlength - 16);

                        int S = image->HuffmanDictionary[0][info.HuffmanDest[0][comp]][sixteenindex][0];
                        int huffsymlength = image->HuffmanDictionary[0][info.HuffmanDest[0][comp]][sixteenindex][1];
                        streamextract(&stream,&bitstreamlength,huffsymlength);
                        
                        if (S == 0)
                        {

                        }
                        else
                        {
                            fillbitstream(&stream,&bitstreamlength,originaljpg);
                            int a =   streamextract(&stream,&bitstreamlength,S);
                            if (a >> (S - 1)  == 0){
                                image->CoefficientDiffs[comp][curMCU * (image->blocks[comp]) + block][grid] += (- ((1 << S) -1) + a) << info.Al;
                            } else {
                                image->CoefficientDiffs[comp][curMCU * (image->blocks[comp]) + block][grid] +=  ((1 << (S -1)) + (a &(( 1 << (S-1)) - 1)))<< info.Al;
                            }
                        }

                    }
                    else
                    {
                        int sixteenindex = (stream) >> (bitstreamlength - 16);

                        int RS = image->HuffmanDictionary[1][info.HuffmanDest[1][comp]][sixteenindex][0];

                        int R = RS >> 4;
                        int S = RS & 0x0F;

                        int huffsymlength = image->HuffmanDictionary[1][info.HuffmanDest[1][comp]][sixteenindex][1];

                        streamextract(&stream,&bitstreamlength,huffsymlength);
                        if (RS == 0)
                        {
                            grid = info.SE;
                        }
                        else if (RS == 0xF0)
                        {
                            
                            grid = grid + 15;
                            
                            
                        }
                        else if (S == 0)
                        {
                            fillbitstream(&stream,&bitstreamlength,originaljpg);
                            int a = streamextract(&stream,&bitstreamlength,R);
                            EObandruns =    (1 << (R-1 ))+ a - 1;
                            grid = info.SE;
                        }
                        else
                        {
                            grid += R;
                            
                            fillbitstream(&stream,&bitstreamlength,originaljpg);
                            int a =  streamextract(&stream,&bitstreamlength,S);
                            if (a >> (S - 1)  == 0){
                                image->CoefficientDiffs[comp][curMCU * (image->blocks[comp]) + block][grid] += (- ((1 << S) -1) + a) << info.Al;
                            } else {
                                image->CoefficientDiffs[comp][curMCU * (image->blocks[comp]) + block][grid] +=  ((1 << (S -1)) + (a &(( 1 << (S-1)) - 1)))<< info.Al;
                            }
                            
                            
                            
                        }
                        
                    }
                    
                    
                }
            }
        }
    }
}

//Parsing SOS section (starts with byte FF DA)
int SOSread(jpgimage *image, FILE *originaljpg)
{
    int payloadlength = fgetc(originaljpg) * 256 + fgetc(originaljpg);
    byte payload[payloadlength];
    for (int i = 2; i < payloadlength; i++)
    {
        payload[i] = fgetc(originaljpg);
    }
    int index = 2;
    scaninfo info;
    info.ncomps = payload[index];
    index++;
    for (int i = 0; i < info.ncomps; i++)
    {
        int comp = payload[index] - 1;
        info.order[i] = comp;
        index++;
        int DA = payload[index];
        info.HuffmanDest[0][comp] = DA >> 4;
        info.HuffmanDest[1][comp] = DA & 0xF;
        index++;
    }
    info.SS = payload[index];
    index++;
    info.SE = payload[index];
    index++;
    info.Ah = payload[index] >> 4;
    info.Al = payload[index] & 0x0F;
    index++;
    if (index == payloadlength)
    {
        Scann(image, originaljpg, info);
        return 0;
    }
    else
    {
        return 1;
    }
}



//Soul of this whole file
int JPGParser(jpgimage *newimage, char *imagepath)
{
    FILE *originaljpg = fopen(imagepath, "rb");
    if (originaljpg == NULL){
        printf("File not found");
        return 1;
    }
    byte b1 = fgetc(originaljpg);
    byte b2 = fgetc(originaljpg);
    if (!(b1 == 0xFF && b2 == 0xD8))
    {
        printf("this is not jpeg");
        return 1;
    }

    while (1)
    {
        b1 = fgetc(originaljpg);
        b2 = fgetc(originaljpg);
        if ((b1 == 0xFF && b2 == 0xDB))
        {
            if (Qtablereader(newimage, originaljpg)){
                printf("Parsing failed\n");
            }
        }
        else if ((b1 == 0xFF && b2 == 0xC0) || (b1 == 0xFF && b2 == 0xC2))
        {
            if (SOFreader(newimage, originaljpg)){
                printf("Parsing failed\n");
            }
            
        }
        else if (b1 == 0xFF && b2 == 0xC4)
        {
            if (Huffmanreader(newimage, originaljpg)){
                printf("Parsing failed\n");
            }
            
        }
        else if (b1 == 0xFF && b2 == 0xDA)
        {
            SOSread(newimage, originaljpg);
        }
        else if (b1 == 0xFF && b2 == 0xD9)
        {
            printf("success");
            return 0;
        } 
        else if (b1 == 0xFF){
            int payloadlength = fgetc(originaljpg) * 256 + fgetc(originaljpg);
            fseek(originaljpg,payloadlength - 2,SEEK_CUR);
        }
        else
        {
            unsigned long long a = ftell(originaljpg);
            printf("Parsing failed\n");
            return 1;
        }
    }
}
