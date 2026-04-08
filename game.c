
#include"game.h"
#include<stdlib.h>
#include<string.h>
#include<stdio.h>
#include"server.h"
#include <sys/types.h>
#include <sys/socket.h>
#include<unistd.h>
#include<signal.h>

client** clients;
void initialize_game(board* b,client* p1, client* p2)
{

    b->piles = calloc(5,sizeof(int));
    b->turn = 1;
    b->player_1 = p1;
    b->player_2 = p2;
    p1->number = 1;
    p2->number = 2;

    b->piles[0] = 1;
    b->piles[1] = 1;
    for (int i = 0;i<5;i++) 
    {
        b->piles[i] = (2*i) +1;
    }
   
}


void handle_forfeit(board*b , int i)
{   if (clients == NULL) return;
     client* winner = clients[i];
     if (winner== NULL) 
     {
        printf("NULL");
        return;
     }

     else 
     {
        
     }
     rio_t rp;
     r_init(&rp,winner->fd);
     clients[winner->index]->state = '1';
     char* message = calloc(50,sizeof(char));
     strcat(message,"0|25|OVER|");
     sprintf(message+strlen(message),"%d|",winner->number);
     sprintf(message+strlen(message),"%d %d %d %d %d|FORFEIT|",b->piles[0],b->piles[1],b->piles[2],b->piles[3],b->piles[4]);

    
    printf("%s\n",message);
    rio_writen(winner->fd, message,strlen(message));

    printf("%s won by forfeit\n",winner->name);
  
}

void remove_client(int index)
{
    if (index<0) return;
    if (clients == NULL) return;
    if (clients[index] == NULL) return;
    if (clients[index]->fd>0) 
    {
        close(clients[index]->fd);
        clients[index]->fd = -1;

    }
    free(clients[index]);
    clients[index] = NULL;
}



int make_move(board* b, int pile ,int n, client* p)
{   


    if (b == NULL) 
    {   
        printf("MOVE sent before NAME\n");
       //return -1;
    }

    
    
    if (p->state == '0') 
        {   char* error = "0|20|FAIL|24 Not playing|";
           
            rio_writen(p->fd,error,strlen(error));
            remove_client(p->index);
            return 24;
        }

    
    if (p->number != b->turn) 
    {   //printf(" from the game-> client %d    board %d\n",p->number,b->turn);
        char* error = "0|18|FAIL|31 Impatient|";
        rio_writen(p->fd,error,strlen(error));
        return 31;
    }

    if (pile >4 || pile<0) 
    {
        //fprintf(stderr, "invalid pile number\n");
        char* error = "0|19|FAIL|32 Pile Index|";
        rio_writen(p->fd,error,strlen(error));
        return 32;
    }

    if ( n > b->piles[pile] || n<1 )
    {
     
        char* error = "0|17|FAIL|33 Quantity|";
        rio_writen(p->fd,error,strlen(error));
        return 33;
    }

    b->piles[pile]-= n;
    int valid_pile = 0;
    
    for (int i = 0; i<5 ; i++) if (b->piles[i] != 0) valid_pile+=1;
    if (valid_pile == 0) 
    {
        // this player won
        printf("%s (player %d) won\n",p->name,p->number);
        
        rio_t rp;
        r_init(&rp,p->fd);
        
        char* message = calloc(50,sizeof(char));
        strcat(message,"0|18|OVER|");
        sprintf(message+strlen(message),"%d|",p->number);
        sprintf(message+strlen(message),"%d %d %d %d %d||",b->piles[0],b->piles[1],b->piles[2],b->piles[3],b->piles[4]);

        printf("\n%s\n",message);
        rio_writen(rp.rio_fd, message,strlen(message));
        remove_client(b->player_1->index);
        remove_client(b->player_2->index);
       

        free(message);
        return 99;
    }

    
    b->turn = b->turn == 1 ?  2: 1;

    char* body = calloc(205,sizeof(char*));
    sprintf(body,"|%d|%d %d %d %d %d",b->turn,b->piles[0],b->piles[1],b->piles[2],b->piles[3],b->piles[4]);
    char* message = compose("PLAY",body);



    
    rio_t rp1;
    rio_t rp2;
    r_init(&rp1, p->number == b->player_1->number ? b->player_1->fd : b->player_2->fd);
    r_init(&rp2, p->number == b->player_1->number ? b->player_2->fd : b->player_1->fd);
    
    int written = rio_writen( rp1.rio_fd , message,strlen(message));
    int written2 = rio_writen( rp2.rio_fd ,message,strlen(message));
    
    
    if (written <=0)
    {
        //player making the move left           forfeit
    
         remove_client(p->index);
         handle_forfeit(b,p->index);
         free(b);
         free(message);
         free(body);
         b=NULL;
         return 0;
    }
    
    if (written2 <=0)
    {   // the other player left                forfeit
        remove_client(p->number == b->player_1->number ? b->player_2->index : b->player_1->index);
        handle_forfeit(b,p->index);
        free(b);
        free(message);
        free(body);
        b=NULL;
        return 0;
    }


    free(body);
    free(message);

    return 0;
}

void print(board* b)
{
    for (int i = 0; i<5 ; i++) printf("%d ",b->piles[i] );
    printf("\n");
}

void cleanup_game(board** b)
{   

    free((*b)->player_1);
    free((*b)->player_2);
    free((*b)->piles);
    free(*b);
}