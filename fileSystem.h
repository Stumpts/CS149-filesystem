#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

//disk params
#define NUM_SECTORS 100
#define DIRECTORY_ENTRIES 25
#define DATA_SIZE 504
#define CHAR_LIM 8

//disk block
union block {
    struct {
        int back;
        int frwd;
        int free;

        struct {
            char type;
            char name[9];
            int link;
            short size;
        } dir[DIRECTORY_ENTRIES];

    } directory;

    struct {
        int backf;
        int frwdf;
        char userdata[DATA_SIZE];

    } data;
};

//free sector list
struct nodeType {
    int info;
    struct nodeType *link;
};

// open file information
typedef struct {
    int isOpen;
    int dirSector;
    int entry;
    char mode;
    int pos;
} OpenFile;

//globals
extern union block sector[NUM_SECTORS];
extern struct nodeType *head;
extern int currDir;
extern OpenFile openFile;

//init stuff
void initSystem(void);
void initDir(int s, int back);

//helpers
bool findEntry(int dir, const char *name, int *sec, int *index);
int getSector(int first, int k);
void release(void);
void createEntry(int s, int i, char type, const char *name, int link, short size);
void getDirName(int dir, char *name);
void resetPath(void);
void addToPath(const char *name);
const char *getPath(void);
const char *getOpenFileName(void);
void clearEntry(int sec, int index);
void freeFileSectors(int link, int size);
int directoryIsEmpty(int dirSector);
void freeDirectorySectors(int dirSector);
char *readRestOfLine(void);

//free sector funcs
void buildList(void);
void insert(int sectorNum);
int removeSector(void);

//commands
void createCmd(char mode, const char *name); //done
void deleteCmd(char *name); //done
void openCmd(char mode, const char *name); //done
void closeCmd(void); //done
void readCmd(int n); //done
void writeCmd(char *line); //done
void seekCmd(int p); //done
void dirCmd(void); //done
void cdCmd(const char *name); //done
void rootCmd(void); //done
void exitCmd(void); //done
void runCommandLoop(void); //no done

#endif