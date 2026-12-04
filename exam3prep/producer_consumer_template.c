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

#define NUM_ARGS 3 //TODO: reflect assignment; placeholder value

void die(char * s){
	perror(s);
	exit(EXIT_FAILURE);
}

typedef struct{
	int count;
	int capacity;
	//TODO add problem variables

	pthread_cond_t producer_cond;
	pthread_cond_t consumer_cond;
	pthread_mutex_t mutex;
}shared_data_t;

typedef struct{
	int id;
	shared_data_t *shared_data;
	//TODO add thread specific vars

}thread_data_t;

void* thread_produce(void* threadarg){
	thread_data_t* my_data = (thread_data_t*) threadarg;
	shared_data_t* shared_data = (shared_data_t*) my_data->shared_data;
	//init stuff
	
	lock(&shared_data->mutex);
	while(shared_data->count == shared_data->capacity)
		wait(&shared_data->producer_cond, &shared_data->mutex);

	//TODO: crit section: put item

	//TODO: update count

	signal(&shared_data->consumer_cond); //change to broadcast if more than one consumer
	unlock(&shared_data->mutex);
	//thread over
	free(my_data);
	pthread_exit(NULL);
}

void* thread_consume(void* threadarg){
	thread_data_t* my_data = (thread_data_t*) threadarg;
	shared_data_t* shared_data = (shared_data_t*) my_data->shared_data;
	//init stuff
	
	lock(&shared_data->mutex);
	while(shared_data->count == 0)
		wait(&shared_data->consumer_cond, &shared_data->mutex);
	
	//TODO: crit section: take item	

	//TODO: update count
	
	signal(&shared_data->producer_cond);
	unlock(&shared_data->mutex);
	//thread die
	free(my_data);
	pthread_exit(NULL);
}

int main(int argc, char *argv[]){
	if(argc != NUM_ARGS) {
		printf("usage: %s <arguments> did you forget to change the NUM_ARGS macro?", argv[0]);
		return -1;
	}
	int args[NUM_ARGS - 1];
	for(int i = 0; i < NUM_ARGS - 1; i++){
		args[i] = atoi(argv[i + 1]);
	}
	//REMOVE BEFORE FLIGHT
	int capacity = 5;
	int num_producers = 5;
	int num_consumers = 5;
	//args[0] is first parameter after ./program name
	//TODO define capacity

	//TODO define num_producers

	//TODO define num_consumers

	//TODO define other arg and program data

	shared_data_t *shared_data = malloc(sizeof(shared_data_t));
	if(shared_data==NULL)
		die("malloc fail");
	shared_data->capacity = capacity;
	shared_data->count = 0;
	//TODO add other shared data parameters

	pthread_mutex_init(&shared_data->mutex, NULL);
	pthread_cond_init(&shared_data->producer_cond, NULL);
	pthread_cond_init(&shared_data->consumer_cond, NULL);

	pthread_t threads[num_consumers + num_producers];
	int t_count;
	//create producers
	for(t_count = 0; t_count < num_producers; t_count++){
		thread_data_t *thread_data = malloc(sizeof(thread_data));
		if(thread_data==NULL)
			die("malloc fail");
		thread_data->shared_data = shared_data;
		thread_data->id = t_count;
		//TODO init thread data

		//create threads 
		if(pthread_create(&threads[t_count], NULL, thread_produce, thread_data) != 0){
			free(thread_data);
			die("thread creation fail");
		}
	}	
	//create consumers
	for(int i = 0; i < num_consumers; i++){
		t_count++;
		thread_data_t *thread_data = malloc(sizeof(thread_data));
		if(thread_data==NULL)
			die("malloc fail");
		thread_data->shared_data = shared_data;
		thread_data->id = t_count;
		//TODO init thread data
		
		//create threads
		if(pthread_create(&threads[t_count], NULL, thread_consume, thread_data) != 0){
			free(thread_data);
			die("thread creation fail");
		}
	}

	//join threads
	for(int i = 0; i < (num_consumers + num_producers); i++){
		if(pthread_join(threads[i], NULL) != 0)
			die("join fail");
	}	

	//free and destroy
	pthread_mutex_destroy(&shared_data->mutex);
	pthread_cond_destroy(&shared_data->producer_cond);
	pthread_cond_destroy(&shared_data->consumer_cond);
	free(shared_data);
	return 0;
}
