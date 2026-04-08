#define _POSIX_C_SOURCE 200809L
#include<stdio.h>
#include"game.h"
#include<stdlib.h>
#include<string.h>
#include"server.h"
#include<pthread.h>
#include <sys/select.h>
#include <sys/types.h>
#include<unistd.h>
#include<stdbool.h>
#include<pthread.h>
#define BUFFSIZE 256
#include<signal.h>




void handle_client_message(char* word, client* cur_client,int client_index,board** game) 
{   
        
        rio_t rp;
        r_init(&rp,cur_client->fd);
        int numparts = 10;
        char** parts = calloc(numparts,sizeof(char*));
        
        int res = validate_message(word,numparts,parts);
        if (res == 10) 
        {
            char* error = "0|16|FAIL|10 Invalid|";

            int winner_index;
            
            if (game!=NULL && (*game)->player_1->number == cur_client->number) 
            {
                winner_index = (*game)->player_2->index;
            } 
            
            else if (game!=NULL)
            {
                winner_index = (*game)->player_1->index;
            }
            

            rio_writen(rp.rio_fd, error, strlen(error));
            remove_client(client_index);
            
            if (game!=NULL)
            {
            handle_forfeit(*game,winner_index);
            remove_client(winner_index);
            *game = NULL;  
            }

            
            
            free(parts); 
            return;
        }

        else if (res == 21) 
        {
            char* error = "0|18|FAIL|21 Long Name|";
            rio_writen(rp.rio_fd,error,strlen(error));
            remove_client(client_index);
            free(parts);
            return;
        }

        if (strcmp(parts[2],"PLAY") == 0) 
        {
            //printf("@here\n");
        }

        if (strcmp( parts[2],"OPEN") == 0) 
        {
            if (cur_client->state == '1' || cur_client->state == '2') 
            {   char* error = "0|21|FAIL|23 Already Open|";
                
                int winner;
                   if ((game)!=NULL)
                   {

                 winner = (*game)->player_1->number == cur_client->number ? (*game)->player_2->index : (*game)->player_1->index;
                   }
                rio_writen(rp.rio_fd,error,strlen(error));
                bool forfeit = cur_client->state == '2';
                
                remove_client( client_index);
                free(parts);
                if (game == NULL) 
                {
                   // printf("NULL");
                }
                else 
                {
                    //printf("no %d\n",winner);
                }
               // printf("##%d\n",forfeit);
                if (game!=NULL && forfeit == 1) 
                {   //handle forfeit
                     handle_forfeit(*game,winner); 
                     remove_client(winner);
                    *game = NULL;

                   
                }
                
               //printf("%s\n",error);
                return;
            }

            
            else if (cur_client->state == '0') 
            {   bool arl_playing = 0;
                for (int h = 0;h<MAX_CLIENTS;h++)
                {

                    if (clients[h]!=NULL && clients[h]->state == '2' && strcmp(clients[h]->name,parts[3]) == 0 ) 
                    {   arl_playing =1;
                        break;
                    }
                }


                if (arl_playing == 1) 
                {
                    char* error = "0|24|FAIL|22 Already Playing|";
                    printf("%s is already playing\n",parts[3]);
                    rio_writen(rp.rio_fd,error,strlen(error));
                    remove_client(client_index);
                    for (int p =0;p<numparts;p++) free(parts[p]);
                    free(parts);
                    return;
                }
                
                char* resp = "0|05|WAIT|";
                printf("sending wait\n");
                strcpy(cur_client->name,parts[3]);
                rio_writen(rp.rio_fd,resp,strlen(resp));
                cur_client->state = '1';
            }
        }

        else if (strcmp("MOVE",parts[2]) == 0)
        {   
           
                //printf("attempting to make a move\n");
                if (game == NULL) 
                {
                    make_move(NULL,atoi( parts[3]),atoi(parts[4]),cur_client);
                }
                //printf("$%s %s %d %d %s is making a move boar %d p1 %d   p2 %d\n",(*game)->player_1->name,(*game)->player_2->name, atoi(parts[3]),atoi(parts[4]),cur_client->name,(*game)->turn,(*game)->player_1->number,(*game)->player_2->number);
                else 
                {
                   int res =  make_move(*game,atoi( parts[3]),atoi(parts[4]),cur_client);
                   if (res == 99) 
                   {
                    //free(*game);
                    *game = NULL;
                    return;
                   }
                }
            
        }

         for (int h = 0;h<numparts;h++) 
        {  if (parts[h]!=NULL)
            {
           // printf("%s\n",parts[h]);
            free(parts[h]);
            }
        }
        free(parts);
        
    
}
    

void* func(void* arg)
{
   
   

   board game = *((board*) (arg));
   board* game_ptr = &game;
   
   if ( game.player_1->fd == 0 || game.player_2->fd == 0 ) 
   {
   // printf("here");
    return NULL;
   }

   initialize_game(&game,game.player_1,game.player_2);



   //printf("\nbeginning %d  p1 %d  p2 %d\n",game.turn,game.player_1->number,game.player_2->number);
   printf("\nstarting game between %s vs %s\n\n",game.player_1->name,game.player_2->name);

   rio_t rp1 , rp2 ;
   r_init(&rp1,game.player_1->fd);
   r_init(&rp2,game.player_2->fd);

  
   char usr_buff[BUFFSIZE];
  
   int max_fd = STDIN_FILENO;
   if (game.player_1->fd>max_fd) max_fd = game.player_1->fd;
   if (game.player_2->fd>max_fd) max_fd = game.player_2->fd;

   

// send player's name
  char*body = calloc(200,sizeof(char));
  sprintf(body,"|1|%s",game.player_2->name);
  char* opp_name = compose("NAME",body);
  body = realloc(body,(strlen(body)+1) * sizeof(char*));

  rio_writen(game.player_1->fd,opp_name,strlen(opp_name));
 
  sprintf(body,"|2|%s",game.player_1->name);
  opp_name = compose("NAME",body);
  rio_writen(game.player_2->fd,opp_name,strlen(opp_name));
  
   

   free(opp_name);
   free(body);

//alert player1 to start
    char* body1 = calloc(100,sizeof(char*));
    sprintf(body1,"|%d|%d %d %d %d %d",game.turn,game.piles[0],game.piles[1],game.piles[2],game.piles[3],game.piles[4]);
    body1 = realloc(body1,(strlen(body1)+1) * sizeof(char));
    char* message = compose("PLAY",body1);
    rio_t rp;
    r_init(&rp,game.player_1->fd);
   
    ssize_t bytes_written = rio_writen(game.player_1->fd ,message,strlen(message));
    //printf("$$ %s %ld\n",message,bytes_written);
    if (bytes_written <=0) 
    {   pthread_t pid = pthread_self();
        free(body1);
        pthread_exit(&pid);
    }
   
    printf("%s was alerted to debut\n",game.player_1->name);

    clients[game.player_1->index]->state = '2';
    clients[game.player_2->index]->state = '2';
    game.player_1->state = '2';
    game.player_2->state ='2';
    free(body1);

   while (1)
   {
      //printf("%d\n",game.player_1->fd);
      if (game.player_1->fd<=0) break;
      char usr1_buff[BUFFSIZE];
      char usr2_buff[BUFFSIZE];
     fd_set read_set;
     FD_ZERO(&read_set);
     FD_SET( STDIN_FILENO,&read_set);
     FD_SET(game.player_1->fd,&read_set);
     FD_SET(game.player_2->fd,&read_set);

     int ready = select(max_fd+1,&read_set,NULL,NULL,NULL);
     if (ready == -1) 
        {   printf("there\n");
            continue;
        }
     if (FD_ISSET(game.player_1->fd,&read_set))
    {
        ssize_t n = read(game.player_1->fd,usr1_buff,BUFFSIZE);
        if (n<=0) 
        {   printf("%s just disconnected\n",game.player_1->name);
            remove_client(game.player_1->index);
            handle_forfeit(game_ptr, game.player_2->index);
            remove_client(game.player_2->index);
            free((board*)arg);
            
           return NULL;
        }
        usr1_buff[n]='\0';

        printf("\n%s sent %s\n",game.player_1->name, usr1_buff);
        handle_client_message(usr1_buff,game.player_1,game.player_1->index,&game_ptr);
        if (game_ptr == NULL) 
            {   pthread_t pid = pthread_self();
                pthread_exit(&pid);
            }
      
    }

     if (FD_ISSET(game.player_2->fd,&read_set))
    {
        ssize_t n = read(game.player_2->fd,usr2_buff,BUFFSIZE);
        if (n<=0) 
        {
            printf("%s just disconnected\n",game.player_2->name);
            remove_client(game.player_2->index);
            handle_forfeit(game_ptr, game.player_1->index);
            remove_client(game.player_1->index);
            free((board*)arg);
            return NULL;
        }
        usr2_buff[n] = '\0';
       // printf("moves came from the game running in thread\n");
       printf("\n%s sent %s\n",game.player_2->name, usr2_buff); 
       handle_client_message(usr2_buff,game.player_2,game.player_2->index,&game_ptr);
        
        if (game_ptr == NULL) 
            {   pthread_t pid = pthread_self();
                pthread_exit(&pid);
            }
       
    }

    if (FD_ISSET(STDIN_FILENO,&read_set))
    {   
       
        int q = 0;
        while (!q)
        {
            ssize_t n = read(STDIN_FILENO,usr_buff,BUFFSIZE);
            if (n<=0) break;
            if (usr_buff[n-1]!= '|')
            {
                for (int i = 0;i<n;i++)
                    {
                        if (usr_buff[i]  == '\n') 
                        {
                            usr_buff[i] = '\0';
                            q = 1;
                            break;
                        }
                    }
            }   
        }
       // printf("\n\nwritten %s\n\n",usr_buff);
        rio_writen(STDIN_FILENO, usr_buff,strlen(usr_buff));
    }



   }



   free((board*)arg);
   return NULL;
}

int add_client(int fd,client** arr)
{   
    client* new_client = calloc(1,sizeof(client));
    new_client->state = '0';
    new_client->name[0] ='\0';
    new_client->fd = fd;

    for (int i = 0; i<MAX_CLIENTS; i++)
    {
        if (arr[i]==NULL) 
        {
            arr[i] = new_client;
            new_client->index  = i;
            return 1;
        }
    }


    return -1;
}





   
    


int main(int argc,char** argv)
{
    
   
  if (argc != 2) 
   {
        fprintf(stderr, "Usage: %s <port>\n", argv[0]);
        exit(1);
   }
    
    if (all_digit(argv[1])!=0)
    {
        fprintf(stderr,"port must contains only digit\n");
        exit(1);
    }
    
    char* port = argv[1];  
   
   int listen_fd = open_listen(port);
   if (listen_fd == -1)
   {
    perror("failed to listen");
    exit(1);
   }

   

   
   clients = calloc(MAX_CLIENTS,sizeof(client*));
   if (clients == NULL)
   {
    perror("failed allocation");
    exit(1);
   }

   
   
  int nfd = listen_fd+1;
   
   while (1)
   {
        fd_set read_set;
        FD_ZERO(&read_set);
        FD_SET(listen_fd,&read_set);
        FD_SET(STDIN_FILENO,&read_set);

        for (int h = 0 ;h< MAX_CLIENTS;h++)
        {
            if (clients[h]!=NULL && clients[h]->fd>0 && clients[h]->state!='2') 
            {
                FD_SET(clients[h]->fd,&read_set);
                if (clients[h]->fd>= nfd) nfd = clients[h]->fd+1;
            }
        }

        int ready = select(nfd,&read_set,NULL,NULL,NULL);
        if (ready == -1)
        {
            perror("not ready") ;
            continue;
        }

        if (FD_ISSET(listen_fd,&read_set)) 
        {
            struct sockaddr_storage client_addr;
            socklen_t client_len = sizeof(client_addr);
            int client_fd = accept(listen_fd,(struct sockaddr*) &client_addr,&client_len);
            int added = add_client(client_fd,clients);
            if (client_fd == -1 || added == -1) 
            {
                continue;
            }
        }

        for (int h = 0; h<MAX_CLIENTS; h++)
        {
            if (clients[h]!=NULL && FD_ISSET(clients[h]->fd,&read_set) && clients[h]->state!='2')
            {   int max_bytes = 200;
                rio_t rp ;
                r_init(&rp,clients[h]->fd);
                
                char* word = calloc(max_bytes,sizeof(char));
                if (word == NULL)
                {
                    perror("failed allocation");
                    exit(1);
                }

                int bytes_read ;
            
                bytes_read =  read(clients[h]->fd, word, max_bytes - 1);
                printf("Received from client %d: %s\n", clients[h]->fd, word);
                //too long
                if (bytes_read>109) continue;
                if (bytes_read <= 0) 
                {
                    printf("Client %d disconnected\n", clients[h]->fd);
                    remove_client(h);
                    continue;
                }
                
                word[bytes_read] = '\0';
                //printf("move came from outside\n");
                handle_client_message(word,clients[h],h,NULL);
                free(word);
               
            }
        }


       client* client1 = NULL;
       client* client2 = NULL;
       for (int h = 0; h<MAX_CLIENTS; h++)
        { 
            if (clients[h]!=NULL && clients[h]->state == '1')
            {
                if (client1 == NULL) 
                {
                    client1 = clients[h];
                   
                }
                else if (client2 == NULL) 
                {
                    client2 = clients[h];
                  
                }

                if (client1!=NULL && client2!=NULL) 
                {
                    board* new_game = calloc(1,sizeof(board));
                    new_game->player_1 = client1;
                    new_game->player_2 = client2;

                  

                    pthread_t thread_id;
                    int created = pthread_create(&thread_id,NULL,func,new_game);
                    if (created ==0)
                    {
                        pthread_detach(thread_id);
                       
                    }
                }
            }
        }
        
        
            
    }
    close(listen_fd);
    for (int h = 0; h<MAX_CLIENTS; h++)
    {
        if (clients[h]!=NULL) 
        {
            free(clients[h]);
        }
    }
    free(clients);
    
}

