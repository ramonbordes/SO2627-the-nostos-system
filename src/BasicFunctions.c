#define _GNU_SOURCE
#include <sys/types.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>

#define print(x)        write(STDOUT_FILENO, x, strlen(x))
#define print_fd(fd, x) write(fd, x, strlen(x))


char *read_until(int fd, char delimiter){
    int count = 0, bytes_read;
    char aux = delimiter + 1;
    char *buffer = NULL;

    while(aux != delimiter){

        bytes_read = read(fd, &aux, 1);
        
        if(bytes_read <= 0) {
            if(buffer) free(buffer);
            return NULL;
        }
        
        buffer = realloc(buffer, sizeof(char) * (count + 2)); 
        if(!buffer) return NULL;
        
        buffer[count] = aux;
        count++;
    }
    buffer[count - 1] = '\0'; 

    return buffer;
}