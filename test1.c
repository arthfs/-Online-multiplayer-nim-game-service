#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include "server.h"
#include<ctype.h>
#include<unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include<sys/select.h>
#include <sys/wait.h>
#include <netdb.h>
#include "game.h"

#include<assert.h>

#define BUFFSIZE 256

void test_intialize()
{
    board * game  = calloc(1,sizeof(board));
    client* client1 = calloc(1,sizeof(client));
    client* client2 = calloc(1,sizeof(client));

    char* name1 = "arthur";
    char* name2 = "john";

   
    strcpy(client1->name,name1);
    strcpy(client2->name , name2);
    client1->fd = 11;
    client1->fd = 12;

   

    initialize_game(game,client1,client2);

    assert(game->turn == 1);
    for (int i = 0;i<5;i++) assert(game->piles[i] == (2*i) +1);
    
    assert(game->player_1->number == 1);
    assert(strcmp(name1,game->player_1->name) == 0);
    assert(strcmp(name2,game->player_2->name) == 0);
    assert(game->player_2->number == 2);

    printf("\nTest Initialized game passed\n");


    cleanup_game(&game);
    
    
}

void test_long_name()
{
    char** parts = calloc (20,sizeof(char*));
    char* command = "0|13|OPEN|ARTHURARTHURARTHURARTHURARTHURARTHURARTHURARTHURARTHURARTHURARTHURARTHURARTHUR|";
    int num_parts = 10;
    
    int return_code  = validate_message(command,num_parts,parts);
    assert(return_code == 21);
    for (int h =0 ;h<num_parts;h++) free(parts[h]);
    
    free(parts);
    printf("\nTest long name passed\n");
}

void test_quantity()
{
    board * game  = calloc(1,sizeof(board));
    client* client1 = calloc(1,sizeof(client));
    client* client2 = calloc(1,sizeof(client));

    char* name1 = "arthur";
    char* name2 = "john";

   
    strcpy(client1->name,name1);
    strcpy(client2->name , name2);
    client1->fd = 11;
    client2->fd = 12;

    initialize_game(game,client1,client2);

   
    int return_code[3] = {-11,-11,-11};
    int test[3] = {-2,2,0};

    for ( int i = 0;i<3;i++) return_code[i] = make_move(game,0,test[i], game->player_1);
        
    for (int i = 0; i<3; i++) assert(return_code[i] == 33);


    cleanup_game(&game);
    printf("\nTest quantity passed\n");
}

void test_impatient()
{
    board * game  = calloc(1,sizeof(board));
    client* client1 = calloc(1,sizeof(client));
    client* client2 = calloc(1,sizeof(client));

    char* name1 = "arthur";
    char* name2 = "john";

   
    strcpy(client1->name,name1);
    strcpy(client2->name , name2);
    client1->fd = 61;
    client2->fd = 62;


    initialize_game(game,client1,client2);
   
    int return_code;
    return_code = make_move(game,0,1, game->player_2);
    
    
    assert(return_code == 31);

   
   // make_move(game,1,1, game->player_1);

   // return_code = make_move(game,1,1, game->player_1);
    //assert (return_code == 31) ;


    cleanup_game(&game);
    printf("\nTest impatient passed\n");
}

void test_pile_index()
{
    board * game  = calloc(1,sizeof(board));
    client* client1 = calloc(1,sizeof(client));
    client* client2 = calloc(1,sizeof(client));

    char* name1 = "arthur";
    char* name2 = "john";

   
    strcpy(client1->name,name1);
    strcpy(client2->name , name2);
    client1->fd = 11;
    client2->fd = 12;

   

    initialize_game(game,client1,client2);
    int return_code;
    return_code = make_move(game,-1,1, game->player_1);
        
    assert(return_code == 32);

    

    return_code = make_move(game,10,1, game->player_1);
    assert (return_code == 32) ;
    
    cleanup_game(&game);
    printf("\nTest pile index passed\n");
}

void test_not_playing()
{
    board* game  = calloc(1,sizeof(board));
    client* client1 = calloc(1,sizeof(client));
    client* client2 = calloc(1,sizeof(client));
    client1->state = '0';
   
    client1->fd = 11;
    client2->fd = 12;

    
    int return_code = make_move(game,0,2, client1);
    assert(return_code == 24);

    free(client1);
    free(client2);
    cleanup_game(&game);
    
    printf("\nTest not playing passed\n");
}

void test_invalid()
{
    //wrong type
    
    char* wrong_type[] = {"0|13|OPE|ARTHUR|","0|13|PLA|ARTHUR|","0|13|PED|ARTHUR|"};
    int num_parts = 10;
    int n = sizeof(wrong_type)/ sizeof(wrong_type[0]);
    int w[n];

    for (int i =0 ;i<n;i++)
    {
        char** parts = calloc (10,sizeof(char*));
        w[i] = validate_message(wrong_type[i],num_parts,parts);
        assert(w[i] == 10);
        for (int h =0 ;h<num_parts;h++) free(parts[h]);
        free(parts);
    }
    
   


    // wrong move format
    
    char* wrong_formatted_move[] = {"0|09|MOVE|3a|5|","0|09|MOVE|3#|5|","0|09|MOVE|3|5f|"};
    n = sizeof(wrong_formatted_move)/ sizeof(wrong_formatted_move[0]);
    int wm[n];
     for (int i =0 ;i<n;i++)
    {   char** parts = calloc (10,sizeof(char*));
        wm[i] = validate_message(wrong_formatted_move[i],num_parts,parts);
        assert(wm[i] == 10);
        for (int h =0 ;h<num_parts;h++) free(parts[h]);
        free(parts);
    }
    

   //mixed
    char* minimum[] = {"1|09|MOVE|3|5|","0|9|MOVE|3|5|","0|01|","0|09|OPEN|3|5|JOHN|"};
    n = sizeof(minimum)/ sizeof(minimum[0]);
    int code_m[n] ;
    for (int h = 0;h<n;h++) 
    {   char** parts = calloc (10,sizeof(char*));
        code_m[h] = validate_message(minimum[h],num_parts,parts);
        for (int i =0 ;i<num_parts;i++)  if (parts[i] !=NULL) free(parts[i]);
        free(parts);
    }
    
    for (int h = 0;h<n;h++) 
        {
           // printf("%d\n",code_m[h]);
            assert(code_m [0] == 10);
          

        }

   
    
    printf("\nTest invalid passed\n");
}

int main()
{

    test_intialize();
    test_long_name();
    test_quantity();
    test_pile_index();
    test_not_playing();
    test_invalid();

    

}