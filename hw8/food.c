#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <assert.h>
#include "linked-list.h"
#include <errno.h>
#define MAX 10

enum {WAIT, READY};

void die(char *s){
	if(errno)
		perror(s);
	else
		fprintf(stderr, "Error: %s\n", s);
	exit(EXIT_FAILURE);
}

typedef struct {
	int count;
	pthread_mutex_t mutex;
} count_t;

typedef struct {
    node    *head, *tail;
    pthread_mutex_t mutex;
} list_t;

typedef struct {
	int size;
        int buf[MAX][3];
        int remain;
		int c_status;
		int p_status;
        int counts[3];            //current indexes
        pthread_mutex_t mutex;
        pthread_cond_t produce_cond;
        pthread_cond_t consume_cond;
}two_d_buffer;

void add_to_buffer(int item, int col, two_d_buffer *p)
{
	//TODO only make consumer wait if buffer is completely empty
	//fill in code below
	//lock mutex
	if(pthread_mutex_lock(&p->mutex) != 0)
		die("lock fail");
	//wait for buffer to not be full
	while(p->p_status != READY){
		if(pthread_cond_wait(&p->produce_cond, &p->mutex) != 0)
			die("wait fail");
	}
	//add item to buffer
	p->buf[p->counts[col]][col] = item;
	p->counts[col] += 1;
	
	//signal to any waiting consumers that there are three items in the buffer
	if(p->counts[0] > 0
		&& p->counts[1] > 0 
		&& p->counts[2] > 0){
		p->c_status = READY; //ready if three items in buffer
		if(pthread_cond_broadcast(&p->consume_cond) != 0)
			die("broadcast fail");
	} else {
		p->c_status = WAIT; //wait if no items filled yet	
	}
	//check if room for more production	
	p->p_status = WAIT;
	for(int i = 0; i < 3; i++){
		if(p->counts[i] < p->size) {
			p->p_status = READY;
			break;
		}
	}

	//unlock the mutex
	if(pthread_mutex_unlock(&p->mutex) != 0)
		die("unlock fail");
}

void remove_from_buffer(int *a, int *b, int *c, two_d_buffer *p)
{
	//TODO
	//fill in code below
	//get mutex
	if(pthread_mutex_lock(&p->mutex) != 0)
		die("lock fail");
	//wait for c_status
	while(p->c_status != READY){
		if(pthread_cond_wait(&p->consume_cond, &p->mutex) != 0)
			die("wait fail");
	}
	//find last filled row if all three there
	//take the items and update counts
	//possible deadlock if done making burgers and get here ect
	while(p->c_status != READY){
		if(pthread_cond_wait(&p->consume_cond, &p->mutex) != 0)
			die("wait fail");
	}
	//get food
	*a = p->buf[0][0];
	*b = p->buf[0][1];
	*c = p->buf[0][2];
	
	for(int col = 0; col < 3; col++){
		for(int row = 0; row < p->counts[col] - 1; row++){
			p->buf[row][col] = p->buf[row + 1][col];
		}
		p->counts[col] -= 1;
	}
	//check if nothing left
	if(p->counts[0] > 0
		&& p->counts[1] > 0
		&& p->counts[2] > 0){
		p->c_status = READY;
		if(pthread_cond_broadcast(&p->consume_cond) != 0)
			die("broadcast fail");
	} else {
		p->c_status = WAIT;
	}

	//signal to producer that space available
	p->p_status = READY;
	if(pthread_cond_broadcast(&p->produce_cond) != 0)
		die("broadcast fail");
	//unlock mutex
	if(pthread_mutex_unlock(&p->mutex) != 0)
		die("unlock fail");
}

void prepare(int item)
{
	usleep((item + 1)*100);
}

struct thread_data
{
	int id;
    	list_t *p;                  
    	two_d_buffer *q;
		count_t *counter;
	int total;			//total items produced by a producer
	pthread_barrier_t *p_barrier;
};

void* thread_consume(void* threadarg)
{
	//
	
    	struct thread_data* my_data = (struct thread_data*) threadarg;
	int id = my_data->id;
	list_t *p = my_data->p; //all orders ll
	
	//nodes float in space, to be linked in shared struct
	node *n1 = create_node(0);
	node *n2 = create_node(1);
	node *n3 = create_node(2);
	
	//fill in code below to add n1, n2, and n3 to the linked-list pointed by p
	//lock the mutex
	if(pthread_mutex_lock((&p->mutex)) != 0)
		die("lock fail");
		
	//add nodes to ll
	//TODO: fix refrencing warning
	add_last(&p->head, &p->tail, n1);
	add_last(&p->head, &p->tail, n2);
	add_last(&p->head, &p->tail, n3);
	
	//unlock ll, we are done ordering
	if(pthread_mutex_unlock(&p->mutex) != 0)
		die("unlock fail");

	//localize barrier and wait for it to open
	pthread_barrier_t *p_barrier = my_data->p_barrier;
	pthread_barrier_wait(p_barrier);

	//get food from tray
	two_d_buffer *q = my_data->q;
	int a, b, c;
	remove_from_buffer(&a, &b, &c, q);
	printf("consumer %04d (%d %d %d)\n", id, a, b, c);		
	pthread_exit(NULL);
}

void* thread_produce(void* threadarg)
{   
	struct thread_data* my_data = (struct thread_data*) threadarg;
        list_t *p = my_data->p;
        pthread_barrier_t *p_barrier = my_data->p_barrier;
        pthread_barrier_wait(p_barrier);
	two_d_buffer *q = my_data->q;

	int done = 0;
	node *active_items[3];
	while(!done)
	{
		//fill in code below
		//need to retreive order from ll if not done
		if(pthread_mutex_lock(&p->mutex) != 0)
			die("lock fail");
		
		for(int i = 0; i < 3; i++){
			active_items[i] = remove_first(&p->head, &p->tail);
			//mutex is held for all 3 item ops, gaurenteed 3 multiple
			if(active_items[i] == NULL)
				done = 1;
		}
		
		if(pthread_mutex_unlock(&p->mutex) != 0)
			die("unlock fail");
		
		if(!done){
			//prepare the items
			for(int i = 0; i < 3; i++){
				prepare(active_items[i]->v);
				//write finished item to shared buffer
				//column should coorespond to i
				add_to_buffer(active_items[i]->v, i, q);
				//update count for this thread
				my_data->total += 1;
				free(active_items[i]);
			}
		}
	 }
		if(pthread_mutex_lock(&my_data->counter->mutex) != 0)
			die("lock fail");
		my_data->counter->count += my_data->total;
		if(pthread_mutex_unlock(&my_data->counter->mutex) != 0)
			die("lock fail");
	
        pthread_exit(NULL);
}
int main(int argc, char *argv[])
{
	if(argc < 4) {
		printf("Usage: %s n_consumer n_producer buffer_size\n", argv[0]);
		return -1;
	}
	int n_consumer = atoi(argv[1]);
	assert(n_consumer <= 3000);
	int n_producer = atoi(argv[2]);
	assert(n_producer <= 3000);
	int size = atoi(argv[3]);
	assert(size <= MAX);
	//initilize the list
	list_t *p = (list_t *)malloc(sizeof(list_t));
	if(p==NULL)
	{
		perror("Cannot allocate memory.\n");
		return -1;
	}
	p->head = NULL;
	p->tail = NULL;
	pthread_mutex_init(&p->mutex, NULL);
  	
	//init counter struct
	count_t *counter = (count_t *)malloc(sizeof(count_t));
	if (counter==NULL){
		perror("cannot allocate memory.\n");
		return -1;
	}

	counter->count = 0;
	pthread_mutex_init(&counter->mutex, NULL);

	//initilize the 2d buffer
	two_d_buffer *q = malloc(sizeof(two_d_buffer));
        q->size = size;
		q->c_status = WAIT;
		q->p_status = READY;
        q->remain = 3*n_consumer;
        q->counts[0] = 0; q->counts[1] = 0; q->counts[2] = 0;
	pthread_mutex_init(&q->mutex, NULL);
    	pthread_cond_init (&q->produce_cond, NULL);
    	pthread_cond_init (&q->consume_cond, NULL);

	pthread_barrier_t barrier;
	pthread_barrier_init(&barrier, NULL, n_consumer + n_producer); 
    	pthread_t threads[n_consumer + n_producer];
    	struct thread_data thread_data_array[n_consumer + n_producer];
    	int rc, t;

	for(t=0; t<n_consumer; t++ ) {
        	thread_data_array[t].id = t;
		thread_data_array[t].p = p;
		thread_data_array[t].q = q;
		thread_data_array[t].total = 0;
		thread_data_array[t].counter = counter;
		thread_data_array[t].p_barrier = &barrier;
		//TODO
		//complete the following line of code

		rc = pthread_create(&threads[t], NULL, thread_consume, &thread_data_array[t]);
        	if (rc) {
            		printf("ERROR; return code from pthread_create() is %d\n", rc);
            		exit(-1);
        	}
    	}

        for(t=0; t<n_producer; t++ ) {
                thread_data_array[n_consumer + t].id = t;
                thread_data_array[n_consumer + t].p = p;
                thread_data_array[n_consumer + t].q = q;
		thread_data_array[n_consumer + t].total = 0;
		thread_data_array[n_consumer + t].counter = counter;
		thread_data_array[n_consumer + t].p_barrier = &barrier;
		//TODO
		//complete the follow line of code
                rc = pthread_create(&threads[n_consumer + t], NULL, thread_produce, &thread_data_array[n_consumer + t]);
                if (rc) {
                        printf("ERROR; return code from pthread_create() is %d\n", rc);
                        exit(-1);
                }
        }

    	for(t=0; t<n_consumer + n_producer; t++ ) 
    	{
        	rc = pthread_join( threads[t], NULL );
        	if( rc ){
            	printf("ERROR; return code from pthread_join() is %d\n", rc);
            	exit(-1);
        	}
    	}

	int total = 0;
	//TODO
	//fill in code below
	//read back the total items produced count
	total = counter->count;
	printf("total = %d\n", total);
 
    	pthread_mutex_destroy(&p->mutex);
    	free(p);

	pthread_mutex_destroy(&q->mutex);
	pthread_cond_destroy(&q->consume_cond);
	pthread_cond_destroy(&q->produce_cond);
	free(q);
	free(counter);
	pthread_barrier_destroy(&barrier);	
    	return 0;
}
