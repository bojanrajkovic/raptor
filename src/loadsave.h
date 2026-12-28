#pragma once

#include "rap.h"

// The number of pilot files.
#define MAX_SAVE  10

typedef struct 
{
    int link;
    int slib;
    int x;
    int y;
    int game;
    int level;
}CSPRITE;

typedef struct 
{
    short flats;
    short fgame;
}MAZEDATA;

typedef struct 
{
    int sizerec;
    int spriteoff;
    int numsprites;
    MAZEDATA map[MAP_SIZE];
}MAZELEVEL;

extern int curplr_diff;

extern MAZELEVEL *mapmem;
extern CSPRITE *csprite;

const char* RAP_InitLoadSave(void);
const char* RAP_SetupFilename(void);
void RAP_WriteDefaultSetup(void);
const char* RAP_GetPath(void);
int RAP_CheckFileInPath(const char* filename);

void RAP_ClearPlayer(void);
int RAP_IsSaveFile(PLAYEROBJ *in_plr);
int RAP_FFSaveFile(void);
void RAP_SetPlayerDiff(void);
int RAP_SavePlayer(void);

#ifdef __IPHONEOS__
int RAP_LoadPlayer(void);

// The slot of the pilot that RAP_LoadPlayer and RAP_SavePlayer read and write.
extern int filepos;

// While this is nonzero, RAP_LoadPlayer and RAP_SavePlayer read and write
// RESUME.FIL in place of that pilot's file. ios/resume.cpp sets it.
extern int resumeflag;
#endif //__IPHONEOS__
