#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>

int main(){
	int p[2];
	pipe(p);
	int a = fork();
	if(a == 0){
		char c;
		read(p[0], &c, 1);
		printf("%c\n", c);
	}
	dup2(p[1], 1);
	printf("1");

	return 0;
}
