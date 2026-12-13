#ifndef COMMANDS_C
#define COMMANDS_C

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "fileSystem.h"



/*
 * TODO: COMMAND_LOOP
 */



void createCmd(char mode, const char *name) {
	int sec, index;

	if (strlen(name) > CHAR_LIM) { 
		printf("ERROR: file name character limit is 8\n");
		return;
	}

	if (findEntry(currDir, name, &sec, &index)) {
		printf("ERROR: directory already contains file with same name\n");
		return;
	}

	if (mode != 'U' && mode != 'D') {
		printf("ERROR: Invalid mode. Must be U or D\n");
		return;
	}

	int s = currDir;
    while (s != -1 && sector[s].directory.free == 0) {
        s = sector[s].directory.frwd;
    }

	int i;
    for (i = 0; i < DIRECTORY_ENTRIES; i++) {
        if (sector[s].directory.dir[i].type == 'F') {
            break;
        }
    }

	if (i == DIRECTORY_ENTRIES) {

		int newDir = removeSector();

		if (newDir == -1) {
			printf("ERROR: No free sectors.\n");
			return;
		}

		initDir(newDir, currDir);

		int prev = currDir;

		while (sector[prev].directory.frwd != -1) {
			prev = sector[prev].directory.frwd;
		}

		sector[prev].directory.frwd = newDir;
		s = newDir;
		i = 0;
	}

	if (mode == 'U') {
		createEntry(s, i, 'U', name, 0, 0);
	}
	else {
		int newSector = removeSector();

		if (newSector == -1) {
			printf("ERROR: No free sectors.\n");
			return;
		}

		initDir(newSector, currDir);
		createEntry(s, i, 'D', name, newSector, 0);
	}
}

/**
 * DELETE removes the specified regular file or empty subdirectory.
 * Reads the name from the command line.
 */
void deleteCmd(char *name) {
	//char name[16];
	int sec, index;

	if ((name == NULL) || (strlen(name) <= 0)) {
		printf("ERROR: Missing file name.\n");
		return;
	}
	if (strlen(name) > CHAR_LIM) {
		printf("ERROR: file name character limit is 8\n");
		return;
	}
	if (!findEntry(currDir, name, &sec, &index)) {
		printf("ERROR: File not found.\n");
		return;
	}
	if (openFile.isOpen && openFile.dirSector == sec && openFile.entry == index) {
		printf("ERROR: Cannot delete the currently open file.\n");
		return;
	}

	char type = sector[sec].directory.dir[index].type;
	int link = sector[sec].directory.dir[index].link;
	int size = sector[sec].directory.dir[index].size;

	if (type == 'D') {
		if (link == 0) {
			printf("ERROR: Cannot delete the root directory.\n");
			return;
		}
		if (link == currDir) {
			printf("ERROR: Cannot delete the current directory.\n");
			return;
		}
		if (!directoryIsEmpty(link)) {
			printf("ERROR: Directory is not empty.\n");
			return;
		}
		freeDirectorySectors(link);
	} else if (type == 'U') {
		freeFileSectors(link, size);
	} else {
		printf("ERROR: Cannot delete this entry.\n");
		return;
	}

	clearEntry(sec, index);
}

/**
 * The OPEN command. Opens a file.
 * mode - the mode
 * name - the name of the file
 */
void openCmd(char mode, const char *name) {
	int sec, index; // If the file is found, sec and index will be filled in with values
	if (openFile.isOpen) {
		printf("ERROR: A file called %s is already open.\n", getOpenFileName());
		return;
	}
	if (mode != 'I' && mode != 'O' && mode != 'U') {
		printf("ERROR: Invalid mode. Must be I, O, or U\n");
		return;
	}
	if (!findEntry(currDir, name, &sec, &index)) {
		printf("ERROR: File not found.\n");
		return;
	}
	if (sector[sec].directory.dir[index].type != 'U') {
		printf("ERROR: Not a regular file.\n");
		return;
	}

	openFile.isOpen = true;
	openFile.dirSector = sec;
	openFile.entry = index;
	openFile.mode = mode;

	// set starting byte position
	if (mode == 'O') {
		// if writing, start at end of file
		openFile.pos = sector[sec].directory.dir[index].size;
	} else {
		openFile.pos = 0;
	}
	printf("File %s has been opened.\n", name);
}

/**
 * The CLOSE command. Closes the open file.
 */
void closeCmd(void) {
	if (!openFile.isOpen) {
		printf("ERROR: No file is open.\n");
		return;
	}
	printf("File %s has been closed.\n", getOpenFileName());
	openFile.isOpen = false;
}



/**
 * The READ command. Reads the currently open file.
 * n - number of bytes to read
 */
void readCmd(int n) {
	if (!openFile.isOpen) {
		printf("ERROR: No file is open.\n");
		return;
	}
	// only I or U mode allows reading
	if ((openFile.mode != 'I') && (openFile.mode != 'U')) {
		printf("ERROR: Opened file %s is not open for reading.\n", getOpenFileName());
		return;
	}
	// get openFile info
	int size = sector[openFile.dirSector].directory.dir[openFile.entry].size;
	int s = sector[openFile.dirSector].directory.dir[openFile.entry].link;
	// set n to only read as much as size - position
	if (n > size - openFile.pos) {
		n = size - openFile.pos;
	}

	// get the current sector
	s = getSector(s, openFile.pos / DATA_SIZE);
	// print n characters from the file starting from the openFile's position
	for (int i = 0; i < n; i++) {
		int p = openFile.pos + i;
		// if the position is past data size for that sector, move to the next sector
		if (p > 0 && p % DATA_SIZE == 0)
		{
			s = sector[s].data.frwdf;
		}
		printf("%c", sector[s].data.userdata[p % DATA_SIZE]);
	}
	printf("\n%d bytes read.\n", n);
	openFile.pos += n;
}

/**
 * WRITE places n bytes at the current position of the open file.
 * Input form: WRITE <count> <data>
 * One space separates the count from the data, so a leading space in the
 * data is preserved (WRITE 6  WORLD writes " WORLD").
 */
void writeCmd(char *line) {
	//char *line = readRestOfLine();
	char *p;
	char *end;
	long count;
	int n;
	char *data;

	if (line == NULL) {
		printf("ERROR: Invalid byte count.\n");
		return;
	}

	p = line;
	while (*p == ' ' || *p == '\t') {
		p++;
	}
	if (*p == '\0') {
		printf("ERROR: Invalid byte count.\n");
		free(line);
		return;
	}

	count = strtol(p, &end, 10);
	if (end == p || count < 0 || count > SHRT_MAX) {
		printf("ERROR: Invalid byte count.\n");
		free(line);
		return;
	}
	n = (int)count;

	data = end;

	if (n > 0) {
		if (*data != ' ' && *data != '\t') {
			printf("ERROR: Fewer data bytes provided than requested.\n");
			free(line);
			return;
		}
		data++;
		if ((int)strlen(data) < n) {
			printf("ERROR: Fewer data bytes provided than requested.\n");
			free(line);
			return;
		}
		for (int i = 0; i < n; i++) {
			unsigned char ch = (unsigned char)data[i];
			if (ch < 32 || ch > 126) {
				printf("ERROR: Data must be printable characters.\n");
				free(line);
				return;
			}
		}
	}

	if (!openFile.isOpen) {
		printf("ERROR: No file is open.\n");
		free(line);
		return;
	}
	if (openFile.mode != 'O' && openFile.mode != 'U') {
		printf("ERROR: Opened file %s is not open for writing.\n", getOpenFileName());
		free(line);
		return;
	}
	if (n == 0) {
		printf("0 bytes written.\n");
		free(line);
		return;
	}

	{
		int oldSize = sector[openFile.dirSector].directory.dir[openFile.entry].size;
		int link = sector[openFile.dirSector].directory.dir[openFile.entry].link;
		int endPos = openFile.pos + n;
		int existing = 0;
		int sectorsNeeded;
		int need;
		int prev;
		int *ids;

		if (endPos > SHRT_MAX) {
			printf("ERROR: Write exceeds maximum file size.\n");
			free(line);
			return;
		}

		if (oldSize > 0 && link > 0) {
			existing = (oldSize + DATA_SIZE - 1) / DATA_SIZE;
		}
		sectorsNeeded = (endPos + DATA_SIZE - 1) / DATA_SIZE;
		need = sectorsNeeded - existing;
		if (need < 0) {
			need = 0;
		}

		prev = 0;
		if (existing > 0) {
			prev = link;
			for (int i = 1; i < existing && prev > 0; i++) {
				prev = sector[prev].data.frwdf;
			}
		}

		ids = NULL;
		if (need > 0) {
			ids = malloc((size_t)need * sizeof(int));
			if (ids == NULL) {
				printf("ERROR: No free sectors.\n");
				free(line);
				return;
			}
			for (int k = 0; k < need; k++) {
				int neu = removeSector();
				if (neu == -1) {
					for (int j = 0; j < k; j++) {
						insert(ids[j]);
					}
					free(ids);
					printf("ERROR: No free sectors.\n");
					free(line);
					return;
				}
				ids[k] = neu;
			}
			for (int k = 0; k < need; k++) {
				int neu = ids[k];
				memset(sector[neu].data.userdata, 0, DATA_SIZE);
				sector[neu].data.backf = prev;
				sector[neu].data.frwdf = 0;
				if (prev == 0) {
					sector[openFile.dirSector].directory.dir[openFile.entry].link = neu;
				} else {
					sector[prev].data.frwdf = neu;
				}
				prev = neu;
			}
			free(ids);
		}

		{
			int s = sector[openFile.dirSector].directory.dir[openFile.entry].link;
			s = getSector(s, openFile.pos / DATA_SIZE);
			if (s <= 0) {
				printf("ERROR: No free sectors.\n");
				free(line);
				return;
			}
			for (int i = 0; i < n; i++) {
				int pos = openFile.pos + i;
				if (i > 0 && pos % DATA_SIZE == 0) {
					s = sector[s].data.frwdf;
					if (s <= 0) {
						printf("ERROR: No free sectors.\n");
						free(line);
						return;
					}
				}
				sector[s].data.userdata[pos % DATA_SIZE] = data[i];
			}
		}

		openFile.pos = endPos;
		if (endPos > oldSize) {
			sector[openFile.dirSector].directory.dir[openFile.entry].size = (short)endPos;
		}
	}

	printf("%d bytes written.\n", n);
	free(line);
}


/**
 * SEEK command. Changes the current byte position of the open file beginning from 0.
 */
void seekCmd(int p)
{
	if (!openFile.isOpen) { 
		printf("ERROR: No file is open.");
		return;
	}
	if ((p < 0) || (p > sector[openFile.dirSector].directory.dir[openFile.entry].size)) {
		printf("ERROR: Position is out of range.");
		return;
	}
	openFile.pos = p;
}

/**
 * DIR command. Displays names and types of all occupied entries in the current directory.
 */
void dirCmd(void)
{
	int shown = 0; // count how many entries get printed
	int s = currDir; // sector being listed (the current directory)
	printf("\n%-5s  %-4s  %-8s  %-5s  %-6s\n", "Entry", "Type", "Name", "Link", "Size");
	int entryNum = 0;
	do {
		for (int i = 0; i < DIRECTORY_ENTRIES; i++) {
			char type = sector[s].directory.dir[i].type;
			const char *name = sector[s].directory.dir[i].name;
			int link = sector[s].directory.dir[i].link;
			int size = sector[s].directory.dir[i].size;

			if (type == 'F') {
				continue;
			}

			printf("%-5d  %-4c  %-8s  %-5d  %-6d\n", entryNum, type, name, link, size);
			entryNum++;
			shown++;
		}
		s = sector[s].directory.frwd; // move to next sector
	} while (s > 0);
	if (shown == 0) {
		printf("\n[This directory is empty.]");
	}
}


void cdCmd(const char *name) {
	int sec, index;

	if (!findEntry(currDir, name, &sec, &index)) {
		printf("ERROR: Directory not found. \n");
		return;
	}

	if (sector[sec].directory.dir[index].type != 'D') {
        printf("ERROR: Not a directory, is a normal file\n");
        return;
    }

    currDir = sector[sec].directory.dir[index].link;
	addToPath(name);
	
}

// ROOT changes the current directory to sector 0.
void rootCmd(void) {
	currDir = 0;
	resetPath();
}

//EXIT terminates the program after releasing dynamically allocated management nodes.
void exitCmd(void) {
	release();
	//break command loop after
}


//for taking commands in terminal
void runCommandLoop(void) {
	while (1) {
		break;
	}
}





#endif
