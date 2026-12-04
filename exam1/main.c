#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>
#include <stdint.h>

//check for errors from things like read, pipe and fork
#define SYS_CHECK(x) do { if ((x) == -1) die_errno(#x); } while (0)
//assert x not zero
#define CHECK(x) do { if (!(x)) die(#x); } while (0)

//file descriptor macros
#define READ 0
#define WRITE 1
#define MAX 2048 //max num expressions
void die(char *s)
{
    fprintf(stderr, "Error: %s\n", s);
    exit(EXIT_FAILURE);
}

void die_errno(char *s)
{
    perror(s);
    exit(EXIT_FAILURE);
}

typedef struct expression{
	//store value a, value b, and operation
	int a; //first
	int b; //second
	char op; //can be *, /, -, or %
	int result;
} Expression;

static int read_file_to_array(const char *path,
                              unsigned char **data_out,
                              size_t *size_out) {
	//reused starter code

    int fd = -1;
    unsigned char *data = NULL;
    size_t size = 0;
    size_t capacity = 4096;

    fd = open(path, O_RDONLY);
    if (fd == -1) {
        perror("open");
        return -1;
    }

    data = malloc(capacity + 1); /* +1 for optional text terminator */
    if (data == NULL) {
        perror("malloc");
        close(fd);
        return -1;
    }

    for (;;) {
        /* Keep one byte available for the final '\0'. */
        if (size == capacity) {
            if (capacity > SIZE_MAX / 2 - 1) {
                fprintf(stderr, "file is too large to fit in memory\n");
                free(data);
                close(fd);
                return -1;
            }

            size_t new_capacity = capacity * 2;
            unsigned char *tmp = realloc(data, new_capacity + 1);
            if (tmp == NULL) {
                perror("realloc");
                free(data);
                close(fd);
                return -1;
            }
            data = tmp;
            capacity = new_capacity;
        }

        ssize_t n = read(fd, data + size, capacity - size);
        if (n > 0) {
            size += (size_t)n;
        } else if (n == 0) {
            break; /* end of file */
        } else if (errno == EINTR) {
            continue; /* interrupted; retry */
        } else {
            perror("read");
            free(data);
            close(fd);
            return -1;
        }
    }

    data[size] = '\0';

    if (close(fd) == -1) {
        perror("close");
        free(data);
        return -1;
    }

    *data_out = data;
    *size_out = size;
    return 0;
}
int child_main(int ptoc[2], int ctop[]){
	//child 
	//loop reads struct from pipe, until parent writes 'D' char
	Expression current;
	while(read(ptoc[READ], &current, sizeof(current) != -1)){
		if(current.op == '*'){
			current.result = current.a * current.b;
			write(ctop[WRITE], &current, sizeof(current));
		}
		if(current.op == '/'){
			current.result = current.a / current.b;
			write(ctop[WRITE], &current, sizeof(current));
		}
		if(current.op == '-'){
			current.result = current.a - current.b;
			write(ctop[WRITE], &current, sizeof(current));
		}
		if(current.op == '+'){
			current.result = current.a + current.b;
			write(ctop[WRITE], &current, sizeof(current));
		}
		if(current.op == '%'){
			current.result = current.a % current.b;
			write(ctop[WRITE], &current, sizeof(current));
		}
	} 
	//close fds
	close(ptoc[READ]);
	close(ctop[WRITE]);
	if(current.op != 'D')
		die("failed read");
	else
		exit(0);
}
int main(int argc, char **argv){
	if(argc != 2)
		die("usage: ./main <argument>");
	//read file
	unsigned char *contents = NULL;
	size_t length = 0;
	if (read_file_to_array(argv[1], &contents, &length) == -1)
		die("could not read file to array");

	//set up pipes
	int ptoc[2], ctop[2];
	if(pipe(ptoc) == -1 || pipe(ctop) == -1)
		die("pipe creation failed");

	//fork and delegate
	pid_t pid = fork();
	if(pid > 0)
		die("fork() failed");
	if(pid == 0){
		//close unused fds
		close(ptoc[WRITE]);
		close(ctop[READ]);
		child_main(ptoc, ctop);
	} else {
		//close unused fds
		//parent sends structs and receives parsed data from child
		Expression expressions[MAX];
		int total;
		int num_exp = 0;
		ssize_t n;
		for(int i = 0; i < (int)length; i++){
			//get first three chars from array
			//create and fill struct
			expressions[i] = exp; //current instruction
			num_exp++;
			//pass to child
			//find next (
			char target = '(';
			while((char)contents[i] != target){
				i++;
			}
			i++; //at first operand
			exp->a = (int)contents[i];
			exp->op = (char)contents[i+1];//possible over access
			exp->b = (int)contents[i+2];
			exp->result = 0;
			//write exp struct to child
			write(ptoc[WRITE], &exp, sizeof(exp)); //write expression to child
			//receive struct from child
			n = read(ctop[READ], &exp, sizeof(exp));
		}
		Expression final;
		final->op = 'D';
		write(ptoc[WRITE], &final, sizeof(final));
		//close remaining fds
		close(ptoc[WRITE]);
		close(ctop[READ]);
		//calculate total
		for(int i = 0; i <= num_exp; i++){
			total += expressions[i]->result;
		}
		//print input file
		for(int i = 0; i <= (int)length; i++){
			printf("%c", (char)contents[i]); //no newlines
		}
		printf("=%d", result);
	}
	return 0;
}
