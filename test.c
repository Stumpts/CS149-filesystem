#include <stdio.h>
#include <string.h>
#include "fileSystem.h"

/**
 * Add a test file with 2 sectors s1 and s2 since we don't have CREATE command yet
 */
void addFile(int i, const char *name, int len, int s1, int s2)
{
	sector[0].directory.dir[i].type = 'U';
	strcpy(sector[0].directory.dir[i].name, name);
	sector[0].directory.dir[i].link = s1;
	sector[0].directory.dir[i].size = len;
	sector[0].directory.free--;

	sector[s1].data.frwdf = s2;
	sector[s2].data.backf = s1;

	const char *pattern = "HelloWorld!ThisIsMyPattern!abcdefghijklmnopqrstuvwxyz1234567890qwertyuiopasdfghjklzxcvbnmGoodbyeWorld!";
	for (int b = 0; b < len; b++) {
		int s = (b < 504) ? s1 : s2; // which sector
		sector[s].data.userdata[b % 504] = pattern[b % strlen(pattern)];
	}
}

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
	addFile(0, "A", 600, 5, 6); // file with two sectors
	addFile(1, "B", 30, 9, 0); // file with one sector

	char cmd[16];
	char name[16];
	char mode;
	int n;
	char dirName[16];

	printCmds();
	do {
		
		//getDirName(currDir, dirName);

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
			deleteCmd();
		} else if (strcmp(cmd, "READ") == 0) {
			scanf("%d", &n);
			readCmd(n);
		} else if (strcmp(cmd, "WRITE") == 0) {
			writeCmd();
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

