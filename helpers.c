#ifndef HELPERS_C
#define HELPERS_C

#include <stdio.h>
#include <string.h>
#include "fileSystem.h"

static char currPath[1024] = "root";
/**
 * Search a directory for an occupied entry with a given name. Returns true if found.
 * dir - first sector of the directory to search
 * name - file/dir name
 * sec - output; directory sector where entry is found
 * index - output; index of entry in that sector
 */
bool findEntry(int dir, const char *name, int *sec, int *index) {
	int s = dir;
	// for every sector in the directory
	for (int j = 0; j < NUM_SECTORS; j++) {
		// check all 25 entries
		for (int i = 0; i < DIRECTORY_ENTRIES; i++) {
			if (sector[s].directory.dir[i].type != 'F' &&
				       	strcmp(sector[s].directory.dir[i].name, name) == 0) {
				*sec = s;
				*index = i;
				return true;
			}
		}
		// end of chain
		if (sector[s].directory.frwd <= 0) {
			return false;
		}
		s = sector[s].directory.frwd;
	}

	return false;
}

/**
 * Finds a file's kth sector. Returns a sector number that may be 0 if the chain is shorter than k+1 or first is 0 (file empty).
 * first - first data sector of the file (link)
 * k - index of sector wanted (position / 504)
 */
int getSector(int first, int k) {
	int s = first;
	while (k > 0 && s > 0) {
		s = sector[s].data.frwdf; // next sector
		k--;
	}
	return s;
}



void release(void) {
	struct nodeType *temp;

    while (head != NULL) {
        temp = head;
        head = head->link;
        free(temp);
    }
}

void createEntry(int s, int i, char type, const char *name, int link, short size) {
	sector[s].directory.dir[i].type = type;

    strcpy(sector[s].directory.dir[i].name, name);

    sector[s].directory.dir[i].link = link;

    sector[s].directory.dir[i].size = size;

    sector[s].directory.free--;
}


void getDirName(int dir, char *name) {
    if (dir == 0) {
        strcpy(name, "root");
        return;
    }

    int parent = sector[dir].directory.back;

    for (int i = 0; i < DIRECTORY_ENTRIES; i++) {
        if (sector[parent].directory.dir[i].link == dir &&
            sector[parent].directory.dir[i].type == 'D') {

            strcpy(name, sector[parent].directory.dir[i].name);
            return;
        }
    }
}

void resetPath(void) {
	strcpy(currPath, "root");
}

void addToPath(const char *name) {
	int used = strlen(currPath);
	int nameLen = strlen(name);
	if (used + 1 + nameLen + 1 > (int) sizeof currPath) {
		return;
	}
	strcat(currPath, "/");
	strcat(currPath, name);
}

const char *getPath(void) {
	return currPath;
}

const char *getOpenFileName(void) {
	if (!openFile.isOpen) {
		return NULL;
	}
	return sector[openFile.dirSector].directory.dir[openFile.entry].name;
}

#endif
