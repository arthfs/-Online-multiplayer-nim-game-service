#ifndef SERVER_H
#define SERVER_H

#include<stdlib.h>
#include<string.h>
#include<stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include<stdbool.h>
#define MAX_CLIENTS 128
#define MAX_LEN_NAME 72


#define RIO_SIZE 8192


typedef struct 
{   int rio_fd;
    int count;
    char* buffptr;
    char buff[RIO_SIZE];
} rio_t;




int open_listen(char*);
int open_client(char*,char*);

char* compose(char* , char* );
void r_init(rio_t*,int);
int validate_message(char* ,int, char**) ;
int all_digit(char* ) ;

ssize_t rio_readlineb(rio_t *, void *, size_t );
ssize_t rio_writen(int , void *, size_t );
#endif