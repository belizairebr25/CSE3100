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

#define NUM_ARGS 4 //change based on assignment; placeholder value
void die(char * s){
	perror(s);
	exit(EXIT_FAILURE);
}

enum{NORTH, SOUTH, OPEN, CLOSED};

typedef struct{
	int num_cars;
	int direction;
	int mono_counter; //count how many cars have gone the same direction
	pthread_cond_t north;
	pthread_cond_t south;
	pthread_cond_t closure;
	pthread_mutex_t mutex;
}bridge_t;

typedef struct{
	int id;
	int direction;
	bridge_t *bridge;
}thread_data_t;
void traverse(){
	sleep(rand() % 4 + 1);
}

void* thread_car(void* threadarg){
	thread_data_t* car = (thread_data_t*) threadarg;
	bridge_t* bridge = (bridge_t*) car->bridge;
	
	//get mutex and check bridge direction
	lock(&bridge->mutex);
	if(car->direction == NORTH){	
		while((bridge->direction != OPEN && bridge->direction != NORTH) || bridge->num_cars >= 3 || bridge->direction == CLOSED){
			wait(&bridge->north, &bridge->mutex);
		}
	}
	if(car->direction == SOUTH){
		while((bridge->direction != OPEN && bridge->direction != SOUTH) || bridge->num_cars >= 3 || bridge->direction == CLOSED){
			wait(&bridge->south, &bridge->mutex);
		}
	}
	//atp the bridge direction is the car direction and there's room on the bridge
	bridge->direction = car->direction;
	bridge->num_cars++;
	bridge->mono_counter++;
	if(bridge->mono_counter >= 5)
		bridge->direction = CLOSED;
	unlock(&bridge->mutex);
	if(car->direction == NORTH)
		printf("car %d crossing bridge NORTH\n", car->id);
	else
		printf("car %d crossing bridge SOUTH\n", car->id);
	traverse(); //sleep function
	lock(&bridge->mutex);
	bridge->num_cars--;
	if(bridge->num_cars == 0)
		broadcast(&bridge->closure);
	if(bridge->direction == CLOSED){
		//bidirectional during switch
		while(bridge->num_cars > 0){
			wait(&bridge->closure, &bridge->mutex);
		}
		bridge->mono_counter = 0;
		if(car->direction == NORTH){
			broadcast(&bridge->south);
			bridge->direction = OPEN; //south but would deadlock in some cases
		}else if(car->direction == SOUTH){
			broadcast(&bridge->north);
			bridge->direction = OPEN; //north but would deadlock sometimes
		}
	}
	if(bridge->direction == NORTH)
		broadcast(&bridge->north);
	else
		broadcast(&bridge->south);

	unlock(&bridge->mutex);
	printf("car %d done crossing\n", car->id);	

	free(car);
	pthread_exit(NULL);
	
}

int main(int argc, char *argv[]){
	if(argc < NUM_ARGS) {
		printf("usage: %s <arguments> did you forget to change the NUM_ARGS macro?\n", argv[0]);
		return -1;
	}
	int args[NUM_ARGS - 1];
	for(int i = 0; i < NUM_ARGS - 1; i++){
		args[i] = atoi(argv[i + 1]);
	}
	//args[0] is first parameter after ./program name
	//parameters
	int seed = args[0];
	int num_cars = args[1];
	int cross_time = args[2];
	srand(seed);
	//init bridge
	bridge_t *bridge = malloc(sizeof(bridge_t));
	if(bridge == NULL)
		die("malloc fail");

	bridge->direction = OPEN;
	bridge->num_cars = 0;
	bridge->mono_counter = 0;
	pthread_mutex_init(&bridge->mutex, NULL);
	pthread_cond_init(&bridge->north, NULL);
	pthread_cond_init(&bridge->south, NULL);
	pthread_cond_init(&bridge->closure, NULL);
	
	pthread_t threads[num_cars];
	int t_count;	
	for(t_count = 0; t_count < num_cars; t_count++){
		thread_data_t *thread_data = malloc(sizeof(thread_data));
		if(thread_data==NULL)
			die("malloc fail");
		thread_data->bridge = bridge;
		thread_data->id = t_count;
		thread_data->direction = t_count % 2;		
		//printf("created %d", t_count);
		if(pthread_create(&threads[t_count], NULL, thread_car, thread_data) != 0){
			free(thread_data);
			die("thread create fail");
		}
	}
	for(int i = 0; i < num_cars; i++){
		if(pthread_join(threads[i], NULL) != 0)
			die("join fail");
	}
	pthread_mutex_destroy(&bridge->mutex);
	pthread_cond_destroy(&bridge->north);
	pthread_cond_destroy(&bridge->south);
	pthread_cond_destroy(&bridge->closure);
	free(bridge);

	return 0;
}





