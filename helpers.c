#ifndef HELPERS_C
#define HELPERS_C

#include <stdio.h>
#include <stdlib.h>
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

void clearEntry(int sec, int index) {
	sector[sec].directory.dir[index].type = 'F';
	sector[sec].directory.dir[index].name[0] = '\0';
	sector[sec].directory.dir[index].link = 0;
	sector[sec].directory.dir[index].size = 0;
	sector[sec].directory.free++;
}

/* Free every data sector that holds the file's size bytes. */
void freeFileSectors(int link, int size) {
	int s = link;
	int remaining = size;

	while (s > 0 && remaining > 0) {
		int next = 0;
		if (remaining > DATA_SIZE) {
			next = sector[s].data.frwdf;
		}
		insert(s);
		remaining -= DATA_SIZE;
		s = next;
	}
}

/* True when every entry in the directory chain is free. */
int directoryIsEmpty(int dirSector) {
	int s = dirSector;

	while (s > 0) {
		for (int i = 0; i < DIRECTORY_ENTRIES; i++) {
			if (sector[s].directory.dir[i].type != 'F') {
				return 0;
			}
		}
		if (sector[s].directory.frwd <= 0) {
			break;
		}
		s = sector[s].directory.frwd;
	}
	return 1;
}

void freeDirectorySectors(int dirSector) {
	int s = dirSector;

	while (s > 0) {
		int next = sector[s].directory.frwd;
		insert(s);
		if (next <= 0) {
			break;
		}
		s = next;
	}
}

/* Remainder of the current input line, without the trailing newline. */
char *readRestOfLine(void) {
	size_t cap = 128;
	size_t len = 0;
	char *buf = malloc(cap);
	int c;

	if (buf == NULL) {
		return NULL;
	}

	while ((c = getchar()) != '\n' && c != EOF) {
		if (c == '\r') {
			continue;
		}
		if (len + 1 >= cap) {
			size_t ncap = cap * 2;
			char *grown = realloc(buf, ncap);
			if (grown == NULL) {
				free(buf);
				while ((c = getchar()) != '\n' && c != EOF) {
				}
				return NULL;
			}
			buf = grown;
			cap = ncap;
		}
		buf[len++] = (char)c;
	}
	buf[len] = '\0';
	return buf;
}

#endif
