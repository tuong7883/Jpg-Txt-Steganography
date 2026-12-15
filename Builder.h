#ifndef BUILDER_H
#define BUILDER_H
#include "JpgStruct.h"


int buildjpg(char* outputname, jpgimage* image);
jpgimage* InitializeJpgStruct();
#endif