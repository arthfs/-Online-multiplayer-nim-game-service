#ifndef GAME_H
#define GAME_H

#include<stdbool.h>
typedef struct 
{
    char state;
    char name[73];
    int fd;
    int number;
    int index;
} client;

extern client** clients ;
typedef  struct 
{
    client player1;
    client player2;
} players;


typedef struct board_impl 
{
    int* piles;
    int turn;
    client* player_1;
    client* player_2;
} board;

void initialize_game (board*,client*,client*);
int make_move(board* , int ,int,client* );
void remove_client(int index);
void print(board*);
void handle_forfeit(board* ,int winner);
void cleanup_game(board**);
#endif