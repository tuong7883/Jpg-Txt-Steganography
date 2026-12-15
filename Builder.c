#include "Builder.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
int DQTwrite(FILE *newimage, jpgimage *image)
{
    fputc(0xFF, newimage);
    fputc(0xDB, newimage);
    int length = 2;
    for (int i = 0; i < 3; i++)
    {
        if (image->Qtables[i] != NULL)
        {
            if (image->Qtablesize[i] == 0)
            {
                length += 65;
            }
            else
            {
                length += (65 + 64);
            }
        }
    }
    fputc(length / 256, newimage);
    fputc(length % 256, newimage);

    for (int i = 0; i < 3; i++)
    {
        if (image->Qtables[i] != NULL)
        {
            fputc((image->Qtablesize[i] << 4) | i, newimage);
            if (image->Qtablesize[i] == 0)
            {
                for (int j = 0; j < 64; j++)
                {
                    fputc(image->Qtables[i][j], newimage);
                }
            } else {
                for (int j = 0; j < 64; j++)
                {
                    fputc(image->Qtables[i][j] / 256, newimage);
                    fputc(image->Qtables[i][j] %256, newimage);
                }
            }
        }
    }
    return 0;
}
int SOFwrite(FILE *newimage, jpgimage *image)
{
    fputc(0xFF, newimage);
    fputc(0xC0, newimage);
    int length = 8;
    length += image->Ncomp * 3;
    fputc(length / 256, newimage);
    fputc(length % 256, newimage);
    fputc(image->precision, newimage);
    fputc(image->height / 256, newimage);
    fputc(image->height % 256, newimage);
    fputc(image->width / 256, newimage);
    fputc(image->width % 256, newimage);
    fputc(image->Ncomp, newimage);
    for (int i = 0; i < image->Ncomp; i++)
    {

        fputc(i + 1, newimage);
        fputc((image->CompRatio[i][0] << 4) | (image->CompRatio[i][1]), newimage);
        fputc(image->Qtabledest[i], newimage);
    }
}
int DHTwrite(FILE *newimage, jpgimage *image)
{
    fputc(0xFF, newimage);
    fputc(0xC4, newimage);
    int length = 2 + 4 + 16 * 4;
    int Counttable00[16] = {0};
    int Counttable01[16] = {0};
    int Counttable10[256] = {0};
    int Counttable11[256] = {0};
    int HT00[16] = {0};
    int HT01[16] = {0};
    int HT10[256] = {0};
    int HT11[256] = {0};

    int size[2][2] = {{0, 0}, {0, 0}};

    for (int comp = 0; comp < image->Ncomp; comp++)
    {
        if (image->CoefficientDiffs[comp] != NULL)
        {
            for (int i = 0; i < (image->nMCUs) * (image->blocks[comp]); i++)
            {
                int Coef = image->CoefficientDiffs[comp][i][0];
                if (Coef == 0)
                {
                    if (Counttable00[0] == 0 && comp == 0)
                    {
                        Counttable00[0]++;
                        HT00[size[0][0]] = 0;
                        size[0][0]++;
                        length++;
                    }
                    else if (Counttable01[0] == 0 && comp != 0)
                    {
                        Counttable01[0]++;
                        HT01[size[0][1]] = 0;
                        size[0][1]++;
                        length++;
                    }
                }
                else
                {
                    int sym = 0;
                    if (Coef < 0)
                    {
                        sym = (int)log2(abs(Coef)) + 1;
                    }
                    else
                    {
                        sym = (int)log2(Coef) + 1;
                    }

                    if (Counttable00[sym] == 0 && comp == 0)
                    {
                        Counttable00[sym]++;
                        HT00[size[0][0]] = sym;
                        size[0][0]++;
                        length++;
                    }
                    else if (Counttable01[sym] == 0 && comp != 0)
                    {
                        Counttable01[sym]++;
                        HT01[size[0][1]] = sym;
                        size[0][1]++;
                        length++;
                    }
                }
                int R = 0;
                for (int grid = 1; grid < 64; grid++)
                {
                    Coef = image->CoefficientDiffs[comp][i][grid];
                    if (Coef == 0)
                    {
                        R++;
                    }
                    else
                    {

                        int sym = 0;
                        while (R >= 16)
                        {
                            R -= 16;
                            if (Counttable10[0xF0] == 0 && comp == 0)
                            {
                                Counttable10[0xF0]++;
                                HT10[size[1][0]] = 0xF0;
                                size[1][0]++;
                                length++;
                            }
                            else if (Counttable11[0xF0] == 0 && comp != 0)
                            {
                                Counttable11[0xF0]++;
                                HT11[size[1][1]] = 0xF0;
                                size[1][1]++;
                                length++;
                            }
                        }
                        if (Coef < 0)
                        {
                            sym = (R << 4) | ((int)log2(abs(Coef)) + 1);
                        }
                        else
                        {
                            sym = (R << 4) | ((int)log2(Coef) + 1);
                        }

                        if (Counttable10[sym] == 0 && comp == 0)
                        {
                            Counttable10[sym]++;
                            HT10[size[1][0]] = sym;
                            size[1][0]++;
                            length++;
                        }
                        else if (Counttable11[sym] == 0 && comp != 0)
                        {
                            Counttable11[sym]++;
                            HT11[size[1][1]] = sym;
                            size[1][1]++;
                            length++;
                        }
                        R = 0;
                    }
                }
                if (R > 0)
                {
                    if (Counttable10[0] == 0 && comp == 0)
                    {
                        Counttable10[0]++;
                        HT10[size[1][0]] = 0;
                        size[1][0]++;
                        length++;
                    }
                    else if (Counttable11[0] == 0 && comp != 0)
                    {
                        Counttable11[0]++;
                        HT11[size[1][1]] = 0;
                        size[1][1]++;
                        length++;
                    }
                }
            }
        }
    }

    for (int class = 0; class < 2; class++)
    {
        for (int dest = 0; dest < 2; dest++)
        {
            int curbit = 0;
            int curbitsize = 1;
            int remainspace = 0xFFFF + 1;
            for (int i = 0; i < size[class][dest]; i++)
            {
                int sym;
                if (class == 1 && dest == 1)
                {
                    sym = HT11[i];
                }
                else if (class == 0 && dest == 1)
                {
                    sym = HT01[i];
                }
                else if (class == 1 && dest == 0)
                {
                    sym = HT10[i];
                }
                else if (class == 0 && dest == 0)
                {
                    sym = HT00[i];
                }
                if ((remainspace - (0xFFFF + 1) / (1 << (curbitsize)) >= (size[class][dest] - i)))
                {
                    image->EncodeHuffTable[class][dest][sym][0] = curbit;
                    image->EncodeHuffTable[class][dest][sym][1] = curbitsize;
                    image->EncodeHuffLength[class][dest][curbitsize - 1]++;
                    remainspace = remainspace - (0xFFFF + 1) / (1 << (curbitsize));
                    curbit++;
                }
                else
                {
                    curbitsize++;
                    curbit = curbit << 1;
                    i -= 1;
                }
            }
        }
    }
    fputc(length / 256, newimage);
    fputc(length % 256, newimage);

    for (int class = 0; class < 2; class++)
    {
        for (int dest = 0; dest < 2; dest++)
        {
            fputc((class << 4) | dest, newimage);
            for (int i = 0; i < 16; i++)
            {
                fputc(image->EncodeHuffLength[class][dest][i], newimage);
            }
            for (int i = 0; i < size[class][dest]; i++)
            {
                int sym;
                if (class == 1 && dest == 1)
                {
                    sym = HT11[i];
                }
                else if (class == 0 && dest == 1)
                {
                    sym = HT01[i];
                }
                else if (class == 1 && dest == 0)
                {
                    sym = HT10[i];
                }
                else if (class == 0 && dest == 0)
                {
                    sym = HT00[i];
                }
                fputc(sym, newimage);
            }
        }
    }
}
void insertbits(int *stream, int *streamlength, int bit, int bitlength)
{
    *stream = (*stream << bitlength) | (bit & ((1 << bitlength) - 1));
    *streamlength += bitlength;
}
void putbittofile(int *stream, int *streamlength, FILE *newimage)
{
    while (*streamlength >= 8)
    {
        int byt = *stream >> (*streamlength - 8);

        fputc(byt, newimage);
        if (byt == 0xFF)
        {
            fputc(0x00, newimage);
        }
        *stream = *stream & ((1 << (*streamlength - 8)) - 1);
        *streamlength -= 8;
    }
}
int Startscan(FILE *newimage, jpgimage *image)
{
    // FF DA 00 0C 03 01 00 02 11 03 11 00 3F 00
    fputc(0xFF, newimage);
    fputc(0xDA, newimage);
    fputc(0x00, newimage);
    fputc(0x0C, newimage);
    fputc(0x03, newimage);
    fputc(0x01, newimage);
    fputc(0x00, newimage);
    fputc(0x02, newimage);
    fputc(0x11, newimage);
    fputc(0x03, newimage);
    fputc(0x11, newimage);
    fputc(0x00, newimage);
    fputc(0x3F, newimage);
    fputc(0x00, newimage);

    int bitstream = 0;
    int streamlength = 0;
    for (int curMCU = 0; curMCU < image->nMCUs; curMCU++)
    {
        for (int comp = 0; comp < 3; comp++)
        {
            int Dest = 0;
            if (comp != 0)
            {
                Dest = 1;
            }
            for (int block = 0; block < (image->blocks[comp]); block++)
            {
                int R = 0;
                for (int grid = 0; grid < 64; grid++)
                {
                    int S = 0;
                    int coef = image->CoefficientDiffs[comp][curMCU * (image->blocks[comp]) + block][grid];

                    if (grid == 0)
                    {
                        if (coef == 0)
                        {
                            insertbits(&bitstream, &streamlength, image->EncodeHuffTable[0][Dest][0x00][0], image->EncodeHuffTable[0][Dest][0x00][1]);
                            putbittofile(&bitstream, &streamlength, newimage);
                        }
                        else
                        {
                            if (coef < 0)
                            {
                                S = (int)log2(abs(coef)) + 1;
                            }
                            else
                            {
                                S = (int)log2(coef) + 1;
                            }
                            insertbits(&bitstream, &streamlength, image->EncodeHuffTable[0][Dest][S][0], image->EncodeHuffTable[0][Dest][S][1]);
                            putbittofile(&bitstream, &streamlength, newimage);
                            if (coef < 0)
                            {
                                insertbits(&bitstream, &streamlength, ~(abs(coef) - (1 << (S - 1))), S);
                                putbittofile(&bitstream, &streamlength, newimage);
                            }
                            else
                            {
                                insertbits(&bitstream, &streamlength, coef - (1 << (S - 1)), S);
                                putbittofile(&bitstream, &streamlength, newimage);
                            }
                        }
                    }
                    else
                    {
                        if (coef == 0)
                        {
                            R++;
                        }
                        else
                        {
                            while (R >= 16)
                            {
                                insertbits(&bitstream, &streamlength, image->EncodeHuffTable[1][Dest][0xF0][0], image->EncodeHuffTable[1][Dest][0xF0][1]);
                                putbittofile(&bitstream, &streamlength, newimage);
                                R -= 16;
                            }
                            if (coef < 0)
                            {
                                S = (int)log2(abs(coef)) + 1;
                            }
                            else
                            {
                                S = (int)log2(coef) + 1;
                            }
                            int RS = (R << 4) | S;
                            insertbits(&bitstream, &streamlength, image->EncodeHuffTable[1][Dest][RS][0], image->EncodeHuffTable[1][Dest][RS][1]);
                            putbittofile(&bitstream, &streamlength, newimage);
                            if (coef < 0)
                            {
                                insertbits(&bitstream, &streamlength, ~(abs(coef) - (1 << (S - 1))), S);
                                putbittofile(&bitstream, &streamlength, newimage);
                            }
                            else
                            {
                                insertbits(&bitstream, &streamlength, coef - (1 << (S - 1)), S);
                                putbittofile(&bitstream, &streamlength, newimage);
                            }
                            R = 0;
                        }
                    }
                }
                if (R > 0)
                {
                    insertbits(&bitstream, &streamlength, image->EncodeHuffTable[1][Dest][0][0], image->EncodeHuffTable[1][Dest][0][1]);
                    putbittofile(&bitstream, &streamlength, newimage);
                }
            }
        }
    }
}
int buildjpg(char *outputname, jpgimage *image)
{
    FILE *newimage = fopen(outputname, "wb+");
    fputc(0xFF, newimage);
    fputc(0xD8, newimage);

    DQTwrite(newimage, image);
    SOFwrite(newimage, image);
    DHTwrite(newimage, image);
    Startscan(newimage, image);
    fputc(0xFF, newimage);
    fputc(0xD9, newimage);
    fclose(newimage);
    return 0;
}

jpgimage *InitializeJpgStruct()
{
    jpgimage *newstruct = malloc(sizeof(jpgimage));
    newstruct->Qtables[0] = NULL;
    newstruct->Qtables[1] = NULL;
    newstruct->Qtables[2] = NULL;
    newstruct->blocks[0] = 0;
    newstruct->blocks[1] = 0;
    newstruct->blocks[2] = 0;
    newstruct->CoefficientDiffs[0] = NULL;
    newstruct->CoefficientDiffs[1] = NULL;
    newstruct->CoefficientDiffs[2] = NULL;
    for (int class = 0; class < 2; class++)
    {
        for (int dest = 0; dest < 2; dest++)
        {
            for (int i = 0; i < 16; i++)
            {
                newstruct->EncodeHuffLength[class][dest][i] = 0;
            }
        }
    }
    return newstruct;
}