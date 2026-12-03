#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <assert.h>
#include "linked-list.h"
#include <errno.h>
#define NUM_ARGS 3 //change based on assignment; placeholder value
void die(char * s){
	if(errno)
		perror(s);
	else
		fprintf(stderr, "Error: %s\n", s);
	exit(EXIT_FAILURE);
}


int main(int argc, char *argv[]){
	if(argc < NUM_ARGS) {
		printf("usage: %s <arguments> did you forget to change the NUM_ARGS macro?". argv[0]);
		return -1;
	}
	//code goes here
	

	}
	return 0;
}
