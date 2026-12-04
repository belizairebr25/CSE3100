#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <assert.h>
#include <errno.h>
#define lock(m) do {if (pthread_mutex_lock(m) != 0) die("lock fail"); } while(0)
#define unlock(m) do {if (pthread_mutex_unlock(m) != 0) die("unlock fail"); } while(0)
#define wait(c, m) do {if (pthread_cond_wait(c, m) != 0) die("wait fail"); } while(0)
#define signal(c) do {if (pthread_cond_signal(c) != 0) die("signal fail"); } while(0)
#define broadcast(c) do {if (pthread_cond_broadcast(c) != 0) die("broadcast fail"); } while(0)

#define NUM_ARGS 3 //change based on assignment; placeholder value
void die(char * s){
	perror(s);
	exit(EXIT_FAILURE);
}


int main(int argc, char *argv[]){
	if(argc < NUM_ARGS) {
		printf("usage: %s <arguments> did you forget to change the NUM_ARGS macro?", argv[0]);
		return -1;
	}
	int args[NUM_ARGS - 1];
	for(int i = 0; i < NUM_ARGS - 1; i++){
		args[i] = atoi(argv[i + 1]);
	}
	//args[0] is first parameter after ./program name

	//code goes here
	

	}
	return 0;
}
