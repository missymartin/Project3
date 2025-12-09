#include "server.h"

#define DEFAULT_ROOM "Lobby"

// USE THESE LOCKS AND COUNTER TO SYNCHRONIZE
extern int numReaders;
extern pthread_mutex_t rw_lock;
extern pthread_mutex_t mutex;

extern struct node *head;
extern struct room *room_head;
extern struct dm_connection *dm_head;

extern char const *server_MOTD;


/*
 *Main thread for each client.  Receives all messages
 *and passes the data off to the correct function.  Receives
 *a pointer to the file descriptor for the socket the thread
 *should listen on
 */

char *trimwhitespace(char *str)
{
  char *end;

  // Trim leading space
  while(isspace((unsigned char)*str)) str++;

  if(*str == 0){  // All spaces?
    return str;}

  // Trim trailing space
  end = str + strlen(str) - 1;
  while(end > str && isspace((unsigned char)*end)) end--;

  // Write new null terminator character
  end[1] = '\0';

  return str;
}

//helper function for the reader lock
void reader_lock(){
  pthread_mutex_lock(&mutex);
  numReaders++;
  if(numReaders == 1){
    pthread_mutex_lock(&rw_lock);
  }
  pthread_mutex_unlock(&mutex);
}

//helper function for the reader unlock
void reader_unlock(){
  pthread_mutex_lock(&mutex);
  numReaders--;
  if(numReaders == 0){
    pthread_mutex_unlock(&rw_lock);
  }
  pthread_mutex_unlock(&mutex);
}

void *client_receive(void *ptr) {
   int client = *(int *) ptr;  // socket
  
   int received, i;
   char buffer[MAXBUFF], sbuffer[MAXBUFF];  //data buffer of 2K  
   char tmpbuf[MAXBUFF];  //data temp buffer of 1K  
   char cmd[MAXBUFF], username[30];
   char *arguments[80];

   struct node *currentUser;
    
   send(client, server_MOTD , strlen(server_MOTD) , 0 ); // Send Welcome Message of the Day.

   // Creating the guest user name
  
   snprintf(username,sizeof(username), "guest%d", client);

   //modify the global user list using writer lock
   pthread_mutex_lock(&rw_lock);
   head = insertFirstU(head, client , username);
   pthread_mutex_unlock(&rw_lock);
   
   // Add the GUEST to the DEFAULT ROOM (i.e. Lobby)
   pthread_mutex_lock(&rw_lock);
   struct room *lobby = findR(room_head, DEFAULT_ROOM);
   if(lobby != NULL){
    addUserToRoom(lobby, client, username);
   }
   pthread_mutex_unlock(&rw_lock);

   while (1) {
       
      if ((received = read(client , buffer, MAXBUFF)) != 0) {
      
            buffer[received] = '\0'; 
            strcpy(cmd, buffer);  
            strcpy(sbuffer, buffer);
         
            /////////////////////////////////////////////////////
            // we got some data from a client

            // 1. Tokenize the input in buf (split it on whitespace)

            // get the first token 

             arguments[0] = strtok(cmd, delimiters);

            // walk through other tokens 

             i = 0;
             while( arguments[i] != NULL ) {
                arguments[++i] = strtok(NULL, delimiters); 
                if(arguments[i-1]!= NULL){
                strcpy(arguments[i-1], trimwhitespace(arguments[i-1]));
             } }

             // Arg[0] = command
             // Arg[1] = user or room
             
             /////////////////////////////////////////////////////
             // 2. Execute command: TODO

            if(arguments[0] == NULL){
              continue;
            }
            else if(strcmp(arguments[0], "create") == 0)
            {
               printf("create room: %s\n", arguments[1]); 

              if(arguments[1] == NULL){
                snprintf(buffer,sizeof(buffer), "Usage: create <room>\nchat>");
              } else{
                // Use writer lock to modify room list
                pthread_mutex_lock(&rw_lock);
                if(findR(room_head, arguments[1]) != NULL){ //check if room already exists
                  snprintf(buffer, sizeof(buffer), "Room '%s' already exists. \nchat>", arguments[1]);
                }
                else{
                  room_head = insertFirstR(room_head, arguments[1]);
                  sprintf(buffer, "Room '%s' created.\nchat>", arguments[1]);
                }
                
                pthread_mutex_unlock(&rw_lock);
                
              }
             
               send(client , buffer , strlen(buffer) , 0 ); // send back to client
            }

            else if (strcmp(arguments[0], "join") == 0)
            {
               printf("join room: %s\n", arguments[1]);  

              if(arguments[1] == NULL){
                snprintf(buffer,sizeof(buffer), "Usage: join <room>\nchat>");
              } else{
                // Get current user info
                reader_lock();
                struct node *user = findBySocket(head, client);
                char current_username[30] = "";
                if(user != NULL){
                  strncpy(current_username, user->username, sizeof(current_username)-1);
                }
                reader_unlock();

                if(strlen(current_username) > 0){
                  //modify room with writer lock
                  pthread_mutex_lock(&rw_lock);
                  struct room *room = findR(room_head, arguments[1]);
                  if(room!= NULL){
                    //check if user already in room
                  if(isUserInRoom(room, current_username)){
                    snprintf(buffer, sizeof(buffer), "You are already in room '%s'.\nchat>", arguments[1]);
                  }
                  else{
                    addUserToRoom(room, client, user-> username);
                  snprintf(buffer, sizeof(buffer), "Joined room '%s'.\nchat>", arguments[1]);
                  }
                } else{
                  snprintf(buffer,sizeof(buffer), "Room '%s' does not exist.\nchat>", arguments[1]);
                  }
                pthread_mutex_unlock(&rw_lock);
              } else {snprintf(buffer, sizeof(buffer), "Error: User not found.\nchat>"); }}
              send(client, buffer, strlen(buffer), 0);
            }
            else if (strcmp(arguments[0], "leave") == 0)
            {
               printf("leave room: %s\n", arguments[1]); 

              if(arguments[1] == NULL){
                snprintf(buffer, sizeof(buffer), "Usage: leave <room>\nchat>");
              } else{
                // Get current user info
                reader_lock();
                struct node *user = findBySocket(head, client);
                char current_username[30] = "";
                if(user != NULL){
                  strncpy(current_username, user->username, sizeof(current_username)-1);
                }
                reader_unlock();

                if(strlen(current_username) > 0){
                  //modify room with writer lock
                  pthread_mutex_lock(&rw_lock);
                  struct room *room = findR(room_head, arguments[1]);
                  if(room!= NULL){
                    //check if user already in room
                  if(isUserInRoom(room, current_username)){
                  removeUserFromRoom(room, current_username);
                  snprintf(buffer, sizeof(buffer), "Left room '%s'.\nchat>", arguments[1]);
                  }
                  else{
                      snprintf(buffer, sizeof(buffer), "You are not in room '%s'.\nchat>", arguments[1]);
                  }
                } else{
                  snprintf(buffer,sizeof(buffer), "Room '%s' does not exist.\nchat>", arguments[1]);
                  }
                pthread_mutex_unlock(&rw_lock);
              } else{ snprintf(buffer,sizeof(buffer), "Error:User not found.\nchat>");
              }} send(client, buffer, strlen(buffer), 0);}

            else if (strcmp(arguments[0], "connect") == 0)
            {
               printf("connect to user: %s \n", arguments[1]);

              if(arguments[1] == NULL){
                sprintf(buffer, "Usage: connect <user>\nchat>");
              } else{
                // Get current user info
                reader_lock();
                struct node *target = findU(head, arguments[1]);
                int target_socket = -1;
                if(target != NULL){
                  target_socket = target->socket;
                }
                reader_unlock();

                if(target_socket != -1 && target_socket != client){
                  //modify dm list
                  pthread_mutex_lock(&rw_lock);
                  if(areDMConnected(dm_head, client, target_socket)){ //check if its connected
                    snprintf(buffer, sizeof(buffer), "Already connected to user '%s'.\nchat>", arguments[1]);
                  } else{
                   dm_head =addDMConnection(dm_head, client, target->socket);
                    snprintf(buffer, sizeof(buffer), "Connected to user '%s'.\nchat>", arguments[1]);

                  }
                  pthread_mutex_unlock(&rw_lock);

                } else if(target_socket == client){
                  snprintf(buffer, sizeof(buffer), "Cannot connect to yourself.\nchat>");
                }
                else{
                  snprintf(buffer,sizeof(buffer), "User '%s' not found.\nchat>", arguments[1]);
                }
                }
                  
               send(client , buffer , strlen(buffer) , 0 ); // send back to client
            }
            else if (strcmp(arguments[0], "disconnect") == 0)
            {             
               printf("disconnect from user: %s\n", arguments[1]);
               
               if(arguments[1] == NULL){
                snprintf(buffer, sizeof(buffer), "Usage: disconnect <user>\nchat>");
              } else{
                // Get current user info
                reader_lock();
                struct node *target = findU(head, arguments[1]);
                int target_socket =-1;
                if (target != NULL){
                  target_socket = target->socket;
                }
                reader_unlock();

                if(target_socket != -1){
                  //modify dm list
                  pthread_mutex_lock(&rw_lock);

                  //check if connection already exists
                  if(areDMConnected(dm_head, client, target_socket)){
                  dm_head =removeDMConnection(dm_head, client, target->socket);  
                  snprintf(buffer, sizeof(buffer), "Disconnected from user '%s'.\nchat>", arguments[1]);  
                  } else{
                    snprintf(buffer, sizeof(buffer), "Not connected to user '%s'.\nchat>", arguments[1]);
                  }   
                  pthread_mutex_unlock(&rw_lock);
                  
                } 
                else{
                  snprintf(buffer,sizeof(buffer), "User '%s' not found.\nchat>", arguments[1]);
                }
                }
                  
               send(client , buffer , strlen(buffer) , 0 ); // send back to client
            }                  
            else if (strcmp(arguments[0], "rooms") == 0)
            {
                printf("List all the rooms\n");
              
                // must add put list of users into buffer to send to client
                reader_lock(); //reading room list
                //buffer size checking
                int offset = snprintf(buffer,sizeof(buffer), "Available rooms: ");
                struct room *current_room = room_head;

                while(current_room != NULL && offset < sizeof(buffer) -50){
                  int written = snprintf(buffer+offset, sizeof(buffer) - offset, "%s", current_room->roomname);
                  if(written>0){
                    offset += written;
                  }
                  if(current_room != NULL && offset < sizeof(buffer) -3){
                  offset += snprintf(buffer + offset, sizeof(buffer) - offset, ", ");
                  }
                  current_room = current_room->next;
                }

                reader_unlock();
       
                strncat(buffer, "\nchat>", sizeof(buffer) - strlen(buffer) - 1);
                send(client , buffer , strlen(buffer) , 0 ); // send back to client                            
            }   
            else if (strcmp(arguments[0], "users") == 0)
            {
                printf("List all the users\n");
              
                // must add put list of users into buffer to send to client
          
                reader_lock(); //reading room list
                //buffer size check
                int offset = snprintf(buffer,sizeof(buffer), "Connected users: ");
                struct node *current_user = head;

                while(current_user != NULL && offset < sizeof(buffer) - 50){
                  int written = snprintf(buffer+offset, sizeof(buffer) - offset, "%s", current_user->username);
                  if(written>0){
                    offset += written;
                  }
                  if(current_user->next != NULL && offset < sizeof(buffer) -3){
                  offset += snprintf(buffer + offset, sizeof(buffer) - offset, ", ");
                  }
                  current_user = current_user->next;
                }

                reader_unlock();
                
                strncat(buffer, "\nchat>", sizeof(buffer) - strlen(buffer) - 1);
                send(client , buffer , strlen(buffer) , 0 ); // send back to client
            }                           
            else if (strcmp(arguments[0], "login") == 0)
            {
                
                //rename their guestID to username. Make sure any room or DMs have the updated username.
                if(arguments[1] == NULL){
                snprintf(buffer, sizeof(buffer), "Usage: login <username>\nchat>");
              } else{
                // Get current user info
                reader_lock();
                struct node *user = findBySocket(head, client);
                char old_username[30] = "";
                if(user != NULL){
                  strncpy(old_username, user->username, sizeof(old_username)-1);
                }
                reader_unlock();

                if(strlen(old_username)== 0){
                  snprintf(buffer, sizeof(buffer), "Error: User not found.\nchat");
                }
                else{
                //modify usernamer with writer lock
                pthread_mutex_lock(&rw_lock);

                if(findU(head, arguments[1]) != NULL){
                  snprintf(buffer, sizeof(buffer), "Username '%s' already taken.\nchat>", arguments[1]);
                } 
                else{
                  user = findBySocket(head, client);

                  if(user != NULL){
                    strncpy(user->username, arguments[1], sizeof(user->username)-1);

                    //update username in all rooms
                    struct room *room_ptr = room_head;
                    while(room_ptr != NULL){
                      struct node *room_user = findU(room_ptr->users, old_username);
                      if(room_user != NULL){
                      strncpy(room_user->username, arguments[1], sizeof(room_user->username)-1);
                    }
                    room_ptr = room_ptr->next;
                  }
                  snprintf(buffer, sizeof(buffer),"Username changed to '%s' .\nchat>", arguments[1]);
                } else{
                  snprintf(buffer,sizeof(buffer), "Error updating username.\nchat>");
                }} 
                pthread_mutex_unlock(&rw_lock);}}
                send(client , buffer , strlen(buffer) , 0 ); // send back to client
            } 
            else if (strcmp(arguments[0], "help") == 0 )
            {
                sprintf(buffer, "login <username> - \"login with username\" \ncreate <room> - \"create a room\" \njoin <room> - \"join a room\" \nleave <room> - \"leave a room\" \nusers - \"list all users\" \nrooms -  \"list all rooms\" \nconnect <user> - \"connect to user\" \nexit - \"exit chat\" \n");
                send(client , buffer , strlen(buffer) , 0 ); // send back to client 
            }
            else if (strcmp(arguments[0], "exit") == 0 || strcmp(arguments[0], "logout") == 0)
            {
              printf("User disconnecting: socket %d\n", client);
                //Remove the initiating user from all rooms and direct connections, then close the socket descriptor.
                //get user info first
                reader_lock();
                struct node *user = findBySocket(head, client);
                char user_name[30] = "";
                if(user != NULL){
                  strncpy(user_name, user->username, sizeof(user_name)-1);
                }
                reader_lock();

                if(strlen(user_name) >0){
                //modify all the data structres
                pthread_mutex_lock(&rw_lock);

                //remove all the users from rooms
                struct room *room_ptr = room_head;
                while(room_ptr != NULL){
                  removeUserFromRoom(room_ptr, user_name);
                  room_ptr = room_ptr->next;
                }

                //remove all dm connections
                struct dm_connection *dm_ptr = dm_head;
                struct dm_connection *dm_prev = NULL;
                while(dm_ptr != NULL){
                  struct dm_connection *next = dm_ptr->next;
                  if(dm_ptr->socket1 ==client || dm_ptr->socket2 ==client){
                    if(dm_prev == NULL){
                      dm_head = next;
                    }
                    else{
                      dm_prev->next = next;
                    } 
                    free(dm_ptr);}
                    else{
                      dm_prev = dm_ptr;
                    }
                  dm_ptr = next;
                }
                //remove from user list
                head = deleteUserBySocket(head, client);
                pthread_mutex_unlock(&rw_lock);}

                //close socket
                close(client);
                pthread_exit(NULL);
            }                         
            else { 
                 /////////////////////////////////////////////////////////////
                 // 3. sending a message
           
                 // send a message in the following format followed by the promt chat> to the appropriate receipients based on rooms, DMs
                 // ::[userfrom]> <message>

                 //get sender info
                 reader_lock();
                 struct node *sender = findBySocket(head, client);
                 char sender_name[30] = "Unknown";
                 if(sender != NULL){
                  strncpy(sender_name, sender->username, sizeof(sender_name)-1);
                 }
                 
                 //format message before determining receipients
                 snprintf(tmpbuf,sizeof(tmpbuf), "\n::%s> %s\nchat>", sender_name, sbuffer);

                 //decide receipients based on rooms and dms
                 struct node *currentUser = head;
                 while(currentUser != NULL) {
                     
                     if(client != currentUser->socket){  // dont send to yourself 
                        bool should_send = false;

                        //check if in the same room
                        struct room *room_ptr = room_head;
                        while(room_ptr != NULL){
                          if(isUserInRoom(room_ptr, sender_name) && isUserInRoom(room_ptr, currentUser->username)){
                            should_send = true;
                            break;
                          }
                          room_ptr = room_ptr->next;
                        }
                        //check if dm is connected
                        if(!should_send && areDMConnected(dm_head, client, currentUser->socket)){
                          should_send = true;
                        }
                        if(should_send){
                          send(currentUser->socket , tmpbuf , strlen(tmpbuf) , 0 ); 
                        }
                     }
                     currentUser = currentUser->next;
                 }
                 reader_unlock();
            }
 
         memset(buffer, 0, sizeof(1024));
      }
      else{
        printf("Client disconnected unexpectedly: socket %d\n", client);

        //get user info 
        reader_lock();
          struct node *user = findBySocket(head, client);
          char user_name[30] = "";
          if(user != NULL){
            strncpy(user_name, user->username, sizeof(user_name)-1);
          }
          reader_unlock();

          //CLEANUP
        if(strlen(user_name) >0){
          pthread_mutex_lock(&rw_lock);

          //remove from rooms
          struct room *room_ptr = room_head;
          while(room_ptr != NULL){
            removeUserFromRoom(room_ptr, user_name);
            room_ptr = room_ptr->next;
          }
          
          //remove dm connections
          struct dm_connection *dm_ptr = dm_head;
          struct dm_connection *dm_prev = NULL;
          while(dm_ptr != NULL){
            struct dm_connection *next = dm_ptr->next;
            if(dm_ptr-> socket1 == client || dm_ptr->socket2 == client){
              if(dm_prev == NULL){
              dm_head = next;
            }
            else{
              dm_prev->next = next;
            }
            free(dm_ptr);}
            else{
              dm_prev = dm_ptr;
            }
            dm_ptr = next;
          }
          //remove from user list
          head = deleteUserBySocket(head, client);
          pthread_mutex_unlock(&rw_lock);
          }
          close(client);
          pthread_exit(NULL);
      }
   }
   return NULL;
}