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

typedef struct{
	int curr;
}curr_t;

typedef struct{
	int *arr;
	int capacity;
	int index; //num items currently in list
	pthread_mutex_t mutex;
}list_t;

typedef struct{
	int id;
	list_t *list;
	int element;
	pthread_barrier_t *barrier;
}thread_data_t;

int list_len(list_t *list){
	return list->index;	
}

int append(list_t *list, int element){
	//realloc if too big
	if(list->index == list->capacity){
		list->capacity *= 2;
		int *temp = realloc(list->arr, list->capacity * sizeof(int));
		if(temp == NULL){
			free(list->arr);
			return(-1);
		}
		list->arr = temp;
	}
	//append element
	list->arr[list->index++] = element;
	return(0);
}

int get(list_t *list, int index, curr_t *curr){
	//TODO return -1 if unsecessul
	if(index > list->index){
		index = list->index;
	} else if(index < 0){
		index = list->index + index;
	}
	
	curr->curr = list->arr[index];
	return 0;
}

curr_t *put(list_t *list, int index, curr_t *curr){
	if(index > list->index){
		index = list->index;
	} else if(index < 0){
		index = list->index + index;
	}

	list->arr[index] = curr->curr;
	return curr;
}

void free_list(list_t *list){
	free(list->arr);
	free(list);
}

void *thread_worker(void *threadarg){
	thread_data_t* my_data = (thread_data_t*) threadarg;
	list_t* list = (list_t*) my_data->list;
	//init stuff
	lock(&list->mutex);
	pthread_barrier_t *barrier = my_data->barrier;
	//append elements
	for(int i = 0; i < my_data->element; i++){
		if(append(list, i) != 0)
			die("append fail");
	}
	unlock(&list->mutex);
	//wait for everyone else to append
	pthread_barrier_wait(barrier); 
	//exit
	free(my_data);
	pthread_exit(NULL);	
}
list_t *init(){
	list_t *list = malloc(sizeof(list_t));
	if(list==NULL)
		return NULL;
	return list;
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

	int num_threads = args[0];
	int max = args[1];
	pthread_barrier_t barrier;
	pthread_barrier_init(&barrier, NULL, num_threads);

	list_t *list = init(); //make list
	list->capacity = 100;
	list->index = 0; 
	int *arr = malloc(list->capacity * sizeof(int));
	list->arr = arr;
	pthread_mutex_init(&list->mutex, NULL);
	
	pthread_t threads[num_threads];
	for(int i = 0; i < num_threads; i++){
		thread_data_t *thread_data = malloc(sizeof(thread_data_t));
		if(thread_data == NULL)
			die("malloc fail");
		thread_data->id = i;
		thread_data->list = list;
		thread_data->element = max + 1; //elemnt is max value
		thread_data->barrier = &barrier;
		//make threads
		if(pthread_create(&threads[i], NULL, thread_worker, thread_data) != 0){
			free(thread_data);
			die("thread create fail");
		}
	}

	for(int i = 0; i < num_threads; i++){
		if(pthread_join(threads[i], NULL) != 0)
			die("join fail");
	}
	//get sum
	int sum = 0;
	curr_t *curr = malloc(sizeof(curr_t));
		if(curr == 0)
			die("malloc fail");
	int len = list_len(list);

	for(int i = 0; i < len; i++){
		if(get(list, list->arr[i], curr) != 0)
			die("get fail");
		sum += curr->curr;
	}
	printf("sum=%d\n", sum);
	
	free(curr);
	pthread_barrier_destroy(&barrier);
	pthread_mutex_destroy(&list->mutex);
	free_list(list);
	return 0;
}
