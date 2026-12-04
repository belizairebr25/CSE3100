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
#define MAX = 40
#define NUM_ARGS 3 //change based on assignment; placeholder value
enum{READER, WRITER};
enum{NOT_READY, READY};
void die(char * s){
	perror(s);
	exit(EXIT_FAILURE);
}

typedef struct{
	int status;
	int done;
	int num_written;
	int my_nums[MAX];
	int w_waiting;
	int r_waiting;
	pthread_cond_t r_lock;
	pthread_cond_t w_lock;
	pthread_mutex_t mutex;
}shared_data_t;

typedef struct{
	int id;
	int type;
}thread_data_t;

void* thread_write(void* threadarg){
	thread_data_t* my_data = (thread_data_t*) threadarg;
	shared_data_t* shared_data = (shared_data_t*) my_data->shared_data;
	
	lock(&shared_data->mutex);
	shared_data->w_waiting += 1;
	while(shared_data->status == READY; && !shared_data->done){
		wait(&shared_data->w_lock, &shared_data->mutex);
	}
	if(shared_data->done)
		pthread_exit(NULL);

	//write to buffer
	shared_data->my_nums[num_written] = num_written;
	printf("thread %d wrote %d to shared buffer", my_data->id, shared_data->num_written);
	status = READY;
	broadcast(shared_data->r_lock);
	unlock(&shared_data->mutex);
	pthread_exit(NULL);
}

void* thread_read(void* threadarg){
	thread_data_t* my_data = (thread_data_t*) threadarg;
	shared_data_t* shared_data = (shared_data_t*) my_data->shared_data;
	//init stuff
	lock(&shared_data->mutex);
	shared_data->r_waiting += 1;
	while(shared_data->status == NOT_READY; && !shared_data->done){
		wait(&shared_data->r_lock, &shared_data->mutex);
	} 
	if(shared_data->done)
		pthread_exit(NULL);

	//now we can read
	print("thread %d read %d", my_data->id, shared_data->my_nums[num_written]);
	shared_data->status = NOT_READY;
	broadcast(&shared_data->w_lock);
	unlock(&shared_data->mutex);
	pthread_exit(NULL);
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
