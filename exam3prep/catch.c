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
void random_sleep(int seed){
	sleep(rand(seed) %5 + 1);
}

typedef struct {
	int student_count; //num students seen
	int waiting_student;
	int active_student;
	int done; //closed office flag
	int max; //max num students prof will see
	pthread_cond_t prof_cond; //professor waits for student
	pthread_cond_t student_cond; //student waits iff they are in waiting student seat
	pthread_mutex_t mutex;
	pthread_barrier_t *barrier; //init barrier
} office_t;

typedef struct {
	int id;
	pthread_barrier_t *barrier;
} student_data;

void *student_threadf(void *threadarg){
	
}

void professor(*struct office_t office){
	//open office struct
	//TODO check pointer level
	if(pthread_mutex_lock(&office->mutex) != 0)
		die("lock fail");
	pthread_barrier_t *barrier = office->barrier;
	if(pthread_mutex_unlock(&office->mutex) != 0)
		die("unlock fail");
	//wait for threads
	pthread_barrier_wait(barrier);
	//wait for seat to fill
	while(!&office->done){
		if(pthread_mutex_lock(&office->mutex) != 0)
			die("lock fail");
		while(&office->active_student == -1 && office->waiting_student == -1){
			if(pthread_cond_wait(&office->prof_cond, &office->mutex) != 0)
				die("wait fail");
		}
	
		//by this point we have the mutex and a student in the active seat, 
		//as well as a student in the waiting seat
		random_sleep(office->seed); //TODO add seed to office and init
		office->active_student = -1; //student can terminate when it has the active seat
		office->student_cond = 1; //waiting student can move up, entering student can wait
		if(pthread_cond_broadcast(&office->student_cond) != 0)
			die("broadcast fail");
		if(pthread_mutex_unlock(&office->mutex) != 0)
			die("unlock fail");
	}
}

int main(int argc, char *argv[]){
	if(argc < NUM_ARGS) {
		printf("usage: %s <arguments> did you forget to change the NUM_ARGS macro?". argv[0]);
		return -1;
	}
	//code goes here
	int seed = argv[1];
	int num_students = argv[2]
	int max = argv[3]	
	pthread_barrier_t barrier;

	//init office struct
	struct office_t office; 
	office.student_count = 0;
	office.max = max;
	office.waiting_student = -1;
	office.active_student = -1;
	office.barrier = &barrier;
	pthread_mutex_init(&office.mutex, NULL);

	pthread_t threads[num_students];
	struct student_data_array[num_students];

	//create students
	for(int i = 0; i < num_students; i++){
		student_data_array[t].id = t;
		student_data_array[t].barrier = &barrier;
		int rc = pthead_create(&threads[t], NULL, student_threadf, &student_data_array[t]);
			if(rc)
				die("create fail");
	}

	professor(&office); //TODO check pointer level
	
	for(int i = 0; i < num_students; i++){
		int rc = pthread_join(threads[i], NULL);
		if(rc)
			die("join fail")
	}

	pthread_mutex_destroy(&office.mutex);
	pthread_cond_destroy(&office.prof_cond);
	pthread_cond_destroy(&office.student_cond);
	pthread_barrier_destroy(&barrier);
	return 0;
}

















