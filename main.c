#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>


#define UZH_RL_BUFSIZE 1024
 /////////
///LOOP//
////////

// the main loop of the uzh shell.

  // function prototypes
char *uzh_read_line(void);
char **uzh_split_line(char *line);
int uzh_launch(char **args);
int uzh_execute(char **args);
int uzh_cd(char **args);
int uzh_help(char **args);
int uzh_exit(char **args);


void uzh_loop(void)
{
  char *line;
  char **args;
  int status;

  do {
    printf("> ");
    line = uzh_read_line();
    if (line ==NULL){
      printf("\n");
      break;
    }
    args = uzh_split_line(line);
    status = uzh_execute(args);

    free(line);
    free(args);
  } while (status);
} 

 ///////////////
// INPUT //////
/////////////

// the uzh_read_line for reading the input in the shell which will be dynamic in nature.


char *uzh_read_line(void)
{
  int bufsize = UZH_RL_BUFSIZE;
  int position = 0;
  char *buffer = malloc(sizeof(char) * bufsize);
  int c;

  // for failing to allocate any memory for input by user.

    if (!buffer) {
    fprintf(stderr, "uzh: allocation error\n");
    exit(EXIT_FAILURE);
  }

  while (1) {
    // Reads a character using getchar stdin

    c = getchar();
    
    // here ctrl+D will not run a ">" loop on a empty line gobbling CPU but exits the shell.
    if (c == EOF && position == 0) {   
     free(buffer);
     return NULL;
    }
    // If we hit EOF, replace it with a null character and return.
    if (c == EOF || c == '\n') {
      buffer[position] = '\0';
      return buffer;
    } else {
      buffer[position] = c;
    }
    position++;

    // If we have exceeded the buffer, 
    // reallocate more to the bufsize according to the 
    // position increase of the stdin getting from the user.

    if (position >= bufsize) {
      bufsize += UZH_RL_BUFSIZE;
      buffer = realloc(buffer, bufsize);
      if (!buffer) {
        fprintf(stderr, "uzh: allocation error\n");
        exit(EXIT_FAILURE);
        // yeah yeah i could have used the getline of stdin and got all this in few lines 
        // but this looks more exaplaning.
      }
    }
  }
}
  ///////////
  //PARSING//
  ///////////

// parsing the stdin(input) in the shell.
  #define UZH_TOK_BUFSIZE 64
#define UZH_TOK_DELIM " \t\r\n\a"
char **uzh_split_line(char *line)
{
  int bufsize = UZH_TOK_BUFSIZE, position = 0;
  char **tokens = malloc(bufsize * sizeof(char*));
  char *token;

    // checks for the memory allocation for tokens generated from the stdin str.
    if (!tokens) {
    fprintf(stderr, "uzh: allocation error\n");
    exit(EXIT_FAILURE);
  }

  // breaking the str to tokens using the strtok.
    token = strtok(line, UZH_TOK_DELIM);

    while (token != NULL) {
    tokens[position] = token;
    position++;
   
  // increasing the memory quota for the bufsize & tokens. 
      if (position >= bufsize) {
      bufsize += UZH_TOK_BUFSIZE;
      tokens = realloc(tokens, bufsize * sizeof(char*));

      if (!tokens) {
        fprintf(stderr, "uzh: allocation error\n");
        exit(EXIT_FAILURE);
      }
    }
  // this part is the delimiter part.
      token = strtok(NULL, UZH_TOK_DELIM);
  }
  tokens[position] = NULL;
  return tokens;
}

/////////////////////
///SHELL PROCESS ///
///////////////////

// some info about fork(), exec() n wait().
  // the fork() process starts the first process that runs but comes with 
  // a copy process that is then tranformed into a new process by exec() 
  // then fork() can keep tabs mon its children by using wait()


int uzh_launch(char **args)
{
  pid_t pid, wpid;
  int status;

  pid = fork();
  if (pid == 0) {
    // Child process
    if (execvp(args[0], args) == -1) {
      perror("uzh");
    }
    exit(EXIT_FAILURE);
  } else if (pid < 0) {
    // Error forking
    perror("uzh");
  } else {
    // Parent process
    do {
      wpid = waitpid(pid, &status, WUNTRACED);
    } while (!WIFEXITED(status) && !WIFSIGNALED(status));
  }

  return 1;
}

/*
  Function Declarations for builtin shell commands:
 */
int uzh_cd(char **args);
int uzh_help(char **args);
int uzh_exit(char **args);

/*
  List of builtin commands, followed by their corresponding functions.
 */
char *builtin_str[] = {
  "cd",
  "help",
  "exit"
};

int (*builtin_func[]) (char **) = {
  &uzh_cd,
  &uzh_help,
  &uzh_exit
};

int uzh_num_builtins() {
  return sizeof(builtin_str) / sizeof(char *);
}

/*
  Builtin function implementations.
*/
int uzh_cd(char **args)
{
  if (args[1] == NULL) {
    fprintf(stderr, "uzh: expected argument to \"cd\"\n");
  } else {
    if (chdir(args[1]) != 0) {
      perror("uzh");
    }
  }
  return 1;
}

int uzh_help(char **args)
{
  int i;
  printf("Ujjwal Mishra's uzh\n");
  printf("Type program names and arguments, and hit enter.\n");
  printf("The following are built in:\n");

  for (i = 0; i < uzh_num_builtins(); i++) {
    printf("  %s\n", builtin_str[i]);
  }

  printf("Use the man command for information on other programs.\n");
  return 1;
}

int uzh_exit(char **args)
{
  return 0;
}

int uzh_execute(char **args)
{
  int i;

  if (args[0] == NULL) {
    // An empty command was entered.
    return 1;
  }

  for (i = 0; i < uzh_num_builtins(); i++) {
    if (strcmp(args[0], builtin_str[i]) == 0) {
      return (*builtin_func[i])(args);
    }
  }

  return uzh_launch(args);
}

int main(int argc, char **argv)

{ 
  uzh_loop();
  return EXIT_SUCCESS;

  }









