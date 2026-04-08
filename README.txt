Name  : Marc-Arthur  Saint Louis
NetID : MS4050



I did single game , concurrent games and extra credit

                                                    ** My Approach

To begin I ensured the user provided the correct arguments for the server and the port number only contains digit ( I created a function all_digits() ).
On success , the server is started and listening. When a new connection has arrived, I used the function add_clients() to add it to my clients global array.
This array contain a struct of clients with field such as name, player_number, file descriptor,state ('0' if just connected, '1' if he/she has already sent his/her name, '2' if currently playing game ).
Right after this client was added, I iterated over the array to find two players that are not playing to start a game. Once i find these players, I start the game in a thread and called pthread_detach().
To avoid data races, the code in main only listen for clients that are not in a game yet . I used select(), to know when a client wants to send something in the terminal. 

The function called func is responsible for maintaining the game. It's argument is of type board* , this strucutre has the current state of the game and the players involved, the turn of the player that should play next (1 or 2).
Similarly to the code in main , I use select() to quickly receive input sent by the users. I used a function called validated message to break the inputs in parts and 
verify if any rule was violated with the return code. If it's 10 meaning "FAIL" , I close the connection,  remove this client and/or call the function forfeit to alert the remaining player he/she won.
I also have a function call make_move ; If there's no violation it makes the move, change the variable turn in the game struct, send the message play to both players.
This functions send error code if there's violation. The function called func who's handling the game also detects when someone disconnected. If the game was already started it's considered forfeit. 

When the games ends, the winner is notified and I close the connection for both clients;

server.c has important functions related to the server such as :
        open_listen, the server opens and listens on the specified port 

        validate_message , with the return code I can detect if the input didn't violate any rules of the nim game.

        all_digits, to verify if a string contains only digit .

        open_client , to accept connections from the clients 
        
        and other functions that are helpful to read from a file descriptor and write to a file descriptor.

game.c has functions related to the game , it has :
        initialize_game, when I am about to start a game , I initialize the game struct and the clients with this function 

        handle_forfeit , sends the final state of the board to the winner 

        remove_clients , close the file descriptor ,free the memory

        make_move, tries to make a move otherwise return the error code and call forfeit if necessary. It also change game->turn 

        cleanup_game, free allocated space by game ( the clients, the game itself)
        
nimd.c  has :
    add_clients , try to add a client in my global array 

    func , to handle game (run inside a thread)

    handle_client_message  with the help of validate_message's return code, I reply to the client or close the close the connection if 
    there was violation (s)

                                                        Test plan 

I created a file called test1.c that have these functions :
       - test_intialize()
         I created a game variable of type board * , 2 clients structures ( I gave each clients  : player_number,file_decriptor_number,name,state)
         I called the function initialize with board and the clients. 
         I used assert to verify that board->player1's fields match the fields of the first client. I did the same for board->player_2
         I verify the state of the board was 1 3 5 7 9 and board->turn was set to 1
         test passed succefully. 

       - test_long_name()
           I always use my function validate() to process a message. In this test , I used OPEN with a with a name that was longer than 73.
           I used assert to verify the return code was 21.
           test passed succefully. 

       - test_quantity()
           I created a game variable of type board * , 2 clients structures ( I gave each clients  : player_number,file_decriptor_number,name,state)
           I tried to make a move (using my function make_move) that involved removing -2 , 2 and 0 stones on the first file (the first pile has 1 stone at the beginning). 
           I used assert to verify that the return code was 33 for each attempt.
           Even tough i didn't test the other piles I know this function is correct because I used it a lot using ./rawc 
             test passed succefully. 

       - test_pile_index()
          I created a game variable of type board * , 2 clients structures ( I gave each clients  : player_number , file_decriptor_number , name , state)
          I tried to make a move (using my function make_move) that involved removing stones from the -1 th pile and from the and from the 10 th piles.
          I used assert to verify that the return code was 32 for each attempt.
          test passed succefully

       - test_not_playing()
          I created a game variable of type board * , 2 clients structures ( I gave each clients  : file_decriptor_number, state = '0')
          I called my function make_move 
          It returned 24, a client can't make a move without sending a name first. 
          When a client just connects the state is '0', when they sent their name , the state is '1', when they are playing its 2'
          here I set the state to 0 to see how my program would behave.
          test passed succefully
          *I also tested this function when using rawc, I got the expected resulted.

       - test_invalid()
          I divided this test in 3 parts 
          1- handles wrong message type 
             I created char* wrong_type[] = {"0|13|OPE|ARTHUR|","0|13|PLA|ARTHUR|","0|13|PED|ARTHUR|"}; and called the function validate .
             the return code for each of them was 10 , meaning it's invalid.

          2- handles wrong moves 
              I created  char* wrong_formatted_move[] = {"0|09|MOVE|3a|5|","0|09|MOVE|3#|5|","0|09|MOVE|3|5f|"}; and called the function validate .
              the return code was 10 for each of them.
          
          3- mixed 
             I tested messages that had the wrong protocol number , had more fields that it supossed to have, had symbol in the filed for the 
              pile index when using move.

          The return code for each of these was 10, meaning invalid. 
          test passed succefully


                                          handle forfeit 

          I didn't have code to test how my program should handle forfeit but I implemented the logic and used ./rawc to test it.
          I considered forfeit when a player received:
                                          - the name of his opponents but this player disconnected later.
                                          - when sending "PLAY" to a player and the game has already started , but the number of bytes sent is 0.
                                          - make_move () or validate() return 10, according to the writeup the connection must be closed .
        I got the expected result.


                                          handle OVER 

          I didn't have code to test how my program should handle forfeit but I implemented the logic and used ./rawc to test it.
          The game is over when the opponent was disconnected or the game ended succefully (every stones were removed)
          In this case , I send the requireds fields and  the state of the board to the winner if the game ended nicely otherwise I send FORFEIT. 
          I got the expected result.


                                          handle already playing

          I wrote the code for it in my handle_client_message function , I tested its behavior with rawc. I got the expected result.


** helpful notes
    - I mostly connect on the server with ./rawc and ./testc on the port 6969 using the service localhost
    - to test concurrent games and extra credit, I opened multiple terminals and ran ./rawc localhost 6969 or ./testc localhost 6969 player_name
    - player 1 always start first
    - To get the players to start a game, I iterated through the clients array and find the first two players not in a game, the first one is considered player 1 and the second one player 2
    - max_clients 128
    - to run my test : you can do make test1 and then ./client
    - during testing, I've used these progam a lot ./rawc and ./testc (provided by the teacher) to see if my functions work as expected I didn't
        rely too much on test1.c because it doesn't involve connections with the server  . 
    - after the end of a game , I send the state of the board to the winner and removed (closed connection) both players : winner and looser 
    - any messages sent by a client that are not "OPEN" or "MOVE" are considered invalid, from the write up I concluded the other types of messages 
      are only sent by the server.