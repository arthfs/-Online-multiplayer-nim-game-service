#define _POSIX_C_SOURCE 200112L 
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include<unistd.h>
#include <errno.h>
#include<ctype.h>
#include"server.h"

int buff_size = 1024;
int all_digit(char* ss) 
{
    for (int h = 0 ; ss[h]!='\0';h++) if (!isdigit(ss[h])) return -1;
    return 0;
}

char* compose(char* type,char* body)
{

  char* base = "0|";
  char* test = calloc(200,sizeof(char));
  strcat(test,base);
  sprintf(test+strlen(test),"%ld|",strlen(body)+4+1);
  
  
  sprintf(test+strlen(test),"%s",type);

 
  strcat(test+strlen(test),body);
  sprintf(test+strlen(test),"|");
  test = realloc(test,(strlen(test)+1)* sizeof(char));

  return test;
}
// "|OPEN|John Nim-Example|"
int validate_message(char* message,int numparts,char** parts) 
{
    int num_vertical_bar = 0, n = 109;
    for (int h = 0;h< strlen(message);h++) if (message[h] == '|') num_vertical_bar+=1;
    if (num_vertical_bar<4 || num_vertical_bar>5 ) return 10;
     //printf("here %s %d",message,n);
    if (message[0]!='0' || message[strlen(message)-1]!='|') return 10;
    
 
    
    char* temp = calloc(n,sizeof(char));

    for (int k = 0; k<numparts; k++) 
    {       if (num_vertical_bar == 4) parts[k] = calloc(n+2,sizeof(char));
           else parts[k] = calloc(n+2,sizeof(char));
    }
    
 
    int i = 0;
    int count = 0;

    for (int h = 0; h<strlen(message);h++)
    {
        if (message[h] == '|') 
        {

            if (strlen(temp) == 0) 
            {   
                continue;
            }

            if (count == 1 && strlen(temp)!=2) 
            {   free(temp);
                return 10;
            }

            else if (count == 3 && strcmp(parts[2],"OPEN") == 0 && strlen(temp)> MAX_LEN_NAME)
            {   free(temp);
                return 21;
            }

            strcpy(parts[count],temp);
           // parts[count] =  realloc(parts[count],(strlen(temp)+1)*sizeof (char));
            memset(temp,'\0',n);
            i = 0;
            count+=1;
           if (count == 5) break;
        }

        else 
        {
        temp [i] = message[h];
        i+=1;
        }
    }

     if (! ( (strcmp("MOVE",parts[2]) == 0) || (strcmp("OPEN",parts[2]) == 0)  )) return 10;
    int actual = strlen(message) - 5;
    //printf("%s\n",message);
    if (actual!=atoi(parts[1])) return 10;
    
    free(temp);
    if (strcmp("MOVE",parts[2]) == 0 && (message[5+ strlen(parts[1])+2]!='|' || message [9+ strlen(parts[3])+1 ] != '|') ) return 10;
    if (strcmp("MOVE",parts[2]) == 0 && (all_digit(parts[3])!=0 || all_digit(parts[4] )!=0)) return 10;
    if (strcmp("OPEN",parts[2]) == 0 && message[5+strlen(parts[1])+2]!='|') return 10;
   
   
    if (strcmp("OPEN",parts[2]) == 0 && num_vertical_bar!=4) return 10;

    if (strcmp("OPEN",parts[2]) == 0) 
    {
        for ( int h = 0; h<strlen(parts[3]);h++) if (!__isascii (parts[3][h]) ) return 10;
    }
  
   
    return 0;
}


int open_listen(char* port)
{
    int fd = -1,optval =1;
   
    
    struct addrinfo hints, *list ,*p ;
    memset(&hints,0,sizeof(hints));
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE|AI_ADDRCONFIG; 
    hints.ai_flags|= AI_NUMERICSERV;
    
    if (getaddrinfo(NULL,port,&hints,&list))
    {
        perror("getaddrinfo failed");
        exit(1);
    }
    
    for (p = list;p!=NULL;p = p->ai_next) 
    {
        fd = socket(p->ai_family,p->ai_socktype,p->ai_protocol);
        if (fd == -1) continue;
        setsockopt(fd,SOL_SOCKET,SO_REUSEADDR,&optval,sizeof(optval)); 
        if (bind(fd,p->ai_addr,p->ai_addrlen) == 0)  break;
        close(fd);
            
        
    }

    freeaddrinfo(list);
    if (p == NULL) return -1;
    if (listen(fd,MAX_CLIENTS) == -1)
    {
        perror("failed to listen");
        close(fd);
        return -1;
    }
        
    return fd;
}


int open_client(char* hostname,char* port)
{
     int fd = -1,optval =1;
    struct addrinfo hints, *list ,*p ;
    memset(&hints,0,sizeof(hints));
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE|AI_ADDRCONFIG; 
    hints.ai_flags|= AI_NUMERICSERV;
    
    if (getaddrinfo(NULL,port,&hints,&list))
    {
        perror("getaddrinfo failed");
        exit(1);
    }
    
    for (p = list;p!=NULL;p = p->ai_next) 
    {
        fd = socket(p->ai_family,p->ai_socktype,p->ai_protocol);
        if (fd == -1) continue;
        setsockopt(fd,SOL_SOCKET,SO_REUSEADDR,&optval,sizeof(optval)); 
        if (connect(fd,p->ai_addr,p->ai_addrlen) == 0)  break; 
        close(fd);
            
        
    }

    freeaddrinfo(list);
    if (p == NULL) return -1;

    return fd;
}

void r_init(rio_t* rp,int fd)
{
    rp->rio_fd =  fd;
    rp->buffptr = rp->buff;
    rp->count = 0;
}

static ssize_t rio_read(rio_t*, char*,int );
static ssize_t rio_read(rio_t* rp, char* usrbuff,int n)
{
    int nread;
    while (rp->count <=0 )
    {   rp->count = read(rp->rio_fd,rp->buffptr,sizeof(rp->buff));
        if (rp->count<0) 
            {
                if (errno!=EINTR) return -1;
            }
        else if (rp->count == 0) 
        {   nread = 0;
            break;
        }
        else rp->buffptr = rp->buff;
    }
    nread = n;
    if (rp->count < nread)
    {
        nread = rp->count;
    }
    memcpy(usrbuff,rp->buffptr,nread);
    rp->buffptr+= nread;
    rp->count-=nread;
    return nread;

}

ssize_t rio_readlineb(rio_t *rp, void *usrbuf, size_t maxlen)
{
        int n, rc;
        char c, *bufp = usrbuf;

        for (n = 1; n < maxlen; n++) 
        {
        if ((rc = rio_read(rp, &c, 1)) == 1) 
        {
            *bufp++ = c;
            if (c == '\n') 
            {
                n++;
                break;
            }
        } 
        
        else if (rc == 0) 
        {
            if (n == 1) return 0; 
            else break; 
        } 

        else return -1; 
        }

        *bufp = 0;
        return n-1;
 }


 ssize_t rio_writen(int fd, void *usrbuf, size_t n)
 {
     size_t left = n;
     ssize_t nwritten;
     char *bufp = usrbuf;
    
     while (left > 0) {
     if ((nwritten = write(fd, bufp, left)) <= 0) 
     {
        if (errno == EINTR) 
        nwritten = 0; 
        else return -1; 
     }

     left -= nwritten;
     bufp += nwritten;
     }

     return n;
 }