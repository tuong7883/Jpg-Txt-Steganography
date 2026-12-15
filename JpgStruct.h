#ifndef JPG_STRUCT_H
#define JPG_STRUCT_H
typedef unsigned char byte;
typedef struct {
    //FF DB
    int* Qtables[3];
    int Qtablesize[3];
    
    //FF C0 or FF C2
    int precision;
    int height;
    int width;
    int Ncomp;

    int CompRatio[3][2];
    int Qtabledest[3];
    //FF C4

    int HuffmanCounts[2][4][16];
    byte HuffmanDictionary[2][4][0xFFFF + 1][2];

    //Scan info
    int nMCUs;
    int blocks[3];

    // Decoded Values
    int** CoefficientDiffs[3];
    //Huffmantable use for encoding
    int EncodeHuffTable[2][2][256][2];
    int EncodeHuffLength[2][2][16];
} jpgimage;
#endif