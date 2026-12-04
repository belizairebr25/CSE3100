#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <assert.h>
#include <errno.h>
#define NUM_ARGS 3 //change based on assignment; placeholder value
void die(char * s){
	if(errno)
		perror(s);
	else
		fprintf(stderr, "Error: %s\n", s);
	exit(EXIT_FAILURE);
}
void random_sleep(){
	sleep(rand() %1 + 1);
}

typedef struct {
	int student_count; //num students seen
	int students_knocked;
	int num_students;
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
	office_t *office;
	pthread_barrier_t *barrier;
} student_data;

void *student_threadf(void *threadarg){
	student_data* my_data = (student_data*) threadarg;
	if(pthread_mutex_lock(&my_data->office->mutex) != 0)
		die("lock fail");
	pthread_barrier_t *barrier = my_data->office->barrier;
	if(pthread_mutex_unlock(&my_data->office->mutex) != 0)
		die("unlock fail");
	pthread_barrier_wait(barrier); //TODO maybe no barrier is good
	float w_time = (float)(my_data->id + 1);
	usleep(w_time * 100.0);
	//try to fill seats if not taken
	if(pthread_mutex_lock(&my_data->office->mutex) != 0)
		die("lock fail");

	printf("Student %d knocks on the door\n", my_data->id);
	if(my_data->office->done){
		if(pthread_mutex_unlock(&my_data->office->mutex) != 0)
			die("unlock fail");
		printf("Student %d leaves because no more consultations today\n", my_data->id);
		pthread_exit(NULL);
	}

	if(my_data->office->waiting_student == -1){
		my_data->office->waiting_student = my_data->id;
	} else {
		if(pthread_mutex_unlock(&my_data->office->mutex) != 0)
			die("unlock fail");
		printf("Student %d leaves because no chairs left to wait\n", my_data->id);
		pthread_exit(NULL);
	}
	//by this point only waiting students left
	printf("Student %d is waiting in the chair\n", my_data->id);

	while(my_data->office->active_student != -1){
		if(pthread_cond_wait(&my_data->office->student_cond, &my_data->office->mutex) != 0)
			die("wait fail");
	}

	if(my_data->office->done){
		printf("Student %d leaves because no more consultations today\n", my_data->id);
		my_data->office->waiting_student = -1;
		if(pthread_mutex_unlock(&my_data->office->mutex) != 0)
			die("unlock fail");
		pthread_exit(NULL);
	}
	else {
		my_data->office->active_student = my_data->id;
		my_data->office->waiting_student = -1;
		if(pthread_cond_broadcast(&my_data->office->prof_cond) != 0)
             die("broadcast fail");
	}

	//exit
	if(pthread_mutex_unlock(&my_data->office->mutex) != 0)
		die("unlock fail");
		
	pthread_exit(NULL);

}

void professor(office_t *office){
	//open office struct
	//TODO check pointer level
	if(pthread_mutex_lock(&office->mutex) != 0)
		die("lock fail");
	pthread_barrier_t *barrier = office->barrier;
	if(pthread_mutex_unlock(&office->mutex) != 0)
		die("unlock fail");
	//wait for threads
	//pthread_barrier_wait(barrier);
	//wait for seat to fill
	pthread_barrier_wait(barrier);
	if(pthread_mutex_lock(&office->mutex) != 0)
		die("lock fail");

	while(!office->done && office->students_knocked < office->num_students){
		while(office->active_student == -1){
			if(pthread_cond_wait(&office->prof_cond, &office->mutex) != 0)
				die("wait fail");
		}
	
		//by this point we have the mutex and a student in the active seat, 
		office->student_count++;
		printf("Professor is talking to student %d, consultation %d\n", office->active_student, office->student_count);
		random_sleep(); 
		printf("Professor is done talking to student %d\n", office->active_student);
		office->active_student = -1; //student can terminate when it has the active seat
		if(office->student_count == office->max){
			office->done = 1;
			office->waiting_student = -1; //TODO this kicks one student out preemptively
		}
		if(pthread_cond_broadcast(&office->student_cond) != 0){
			die("broadcast fail");
		}
	}
	if(pthread_mutex_unlock(&office->mutex) != 0)
		die("unlock fail");
	pthread_exit(NULL);
}

int main(int argc, char *argv[]){
	if(argc < NUM_ARGS) {
		printf("usage: %s <arguments> did you forget to change the NUM_ARGS macro?", argv[0]);
		return -1;
	}
	//code goes here
	int seed = atoi(argv[1]);
	srand(seed);
	int num_students = atoi(argv[2]);
	num_students += 1;
	int max = atoi(argv[3]);	
	pthread_barrier_t barrier;
	pthread_barrier_init(&barrier, NULL, num_students + 1);

	//init office struct
	office_t *office = malloc(sizeof(office_t));
		if(office==NULL)
			die("malloc fail"); 
	office->student_count = 0;
	office->students_knocked = 0;
	office->num_students = num_students - 1;
	office->max = max;
	office->waiting_student = -1;
	office->active_student = -1;
	office->barrier = &barrier;
	office->done = 0;
	pthread_cond_init (&office->prof_cond, NULL);
	pthread_cond_init (&office->student_cond, NULL);
	pthread_mutex_init(&office->mutex, NULL);

	pthread_t threads[num_students];
	student_data student_data_array[num_students];

	//create students
	for(int i = 0; i < num_students; i++){
		student_data_array[i].id = i;
		student_data_array[i].office = office;
		student_data_array[i].barrier = &barrier;
		int rc = pthread_create(&threads[i], NULL, student_threadf, &student_data_array[i]);
			if(rc)
				die("create fail");
	}

	professor(office); //TODO check pointer level
	
	for(int i = 0; i < num_students; i++){
		int rc = pthread_join(threads[i], NULL);
		if(rc)
			die("join fail");
	}

	pthread_mutex_destroy(&office->mutex);
	pthread_cond_destroy(&office->prof_cond);
	pthread_cond_destroy(&office->student_cond);
	pthread_barrier_destroy(&barrier);
	free(office);
	return 0;
}

















