#include <stdio.h>
#include <string.h>
#include "fileSystem.h"

void printCmds()
{
	printf("=========== SIMPLIFIED FILE SYSTEM =============\n");
		printf("Currently supports: \n");
		printf("- CREATE [U/D] [filename]\n");
		printf("- DELETE [filename]\n");
		printf("- OPEN [I/O/U] [filename]\n");
		printf("- CLOSE\n");
		printf("- READ [number]\n");
		printf("- WRITE [number] [data]\n");
		printf("- SEEK [number]\n");
		printf("- CD\n");
		printf("- DIR\n");
		printf("- ROOT\n");
		printf("- CMDS (reprints command list)\n");
		printf("- EXIT\n\n");
}

int main(void)
{
	initSystem();
	initDir(0, -1);

	char cmd[16];
	char name[16];
	char mode;
	int n;

	// Test loop to fill up the file system
	/*int NUMFILES = 100;
	for (int i = 0; i < NUMFILES; ++i)
	{
		char fname[8] = "F";
		snprintf(fname, sizeof(fname), "F%d", i);
		createCmd('U', fname);
		openCmd('U', fname);
		writeCmd("5 HELLO");
		seekCmd(0);
		readCmd(10);
		closeCmd();
	}*/

	printCmds();
	do {
		

		printf("%s> ", getPath());
		
		// prevent infinite loop if scanf fails
		if (scanf("%15s", cmd) != 1) {
            strcpy(cmd, "EXIT");
        } else if (strcmp(cmd, "CREATE") == 0) {
			scanf(" %c %15s", &mode, name);
			createCmd(mode, name);
		} else if (strcmp(cmd, "DIR") == 0) {
			dirCmd();
		} else if (strcmp(cmd, "CLOSE") == 0) {
			closeCmd();
		} else if (strcmp(cmd, "OPEN") == 0) {
			scanf(" %c %15s", &mode, name);
			openCmd(mode, name);
		} else if (strcmp(cmd, "DELETE") == 0) {
			scanf("%15s", name);
			deleteCmd(name);
		} else if (strcmp(cmd, "READ") == 0) {
			scanf("%d", &n);
			readCmd(n);
		} else if (strcmp(cmd, "WRITE") == 0) {
			char *line = readRestOfLine();
			writeCmd(line);
			free(line);
		} else if (strcmp(cmd, "SEEK") == 0) {
			scanf("%d", &n);
			seekCmd(n);
		} else if (strcmp(cmd, "CD") == 0) {
			scanf("%s", name);
			cdCmd(name);
		} else if (strcmp(cmd, "ROOT") == 0) {
			rootCmd();
		} 
		else if (strcmp(cmd, "CMDS") == 0) {
			printCmds();
		} 
		else if (strcmp(cmd, "EXIT") != 0) {
			printf("ERROR: Please enter a valid command.\n");
		}
		printf("\n");
	} while (strcmp(cmd, "EXIT") != 0);
	release();
	return 0;
}

