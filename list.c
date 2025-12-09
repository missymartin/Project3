#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include "list.h"
//this is list.c
//insert link at the first location
struct node* insertFirstU(struct node *head, int socket, char *username) {
    
   if(findU(head,username) == NULL) {
           
       //create a link
       struct node *link = (struct node*) malloc(sizeof(struct node));

       link->socket = socket;
       strcpy(link->username,username);
       
       //point it to old first node
       link->next = head;

       //point first to new first node
       head = link;
 
   }
   else
       printf("Duplicate: %s\n", username);
   return head;
}

//find a link with given user
struct node* findU(struct node *head, char* username) {

   //start from the first link
   struct node* current = head;

   //if list is empty
   if(head == NULL) {
      return NULL;
   }

   //navigate through list
    while(strcmp(current->username, username) != 0) {
	
      //if it is last node
      if(current->next == NULL) {
         return NULL;
      } else {
         //go to next link
         current = current->next;
      }
   }      
	
   //if username found, return the current Link
   return current;
}


//find user by socket
struct node* findBySocket(struct node *head, int socket){
  struct node* current = head;

  while(current != NULL){
    if(current->socket == socket){
      return current;
    }
    current = current-> next;
  }
  return NULL;
}

//delete user from list
struct node* deleteUser(struct node *head, char* username){
  struct node *current = head;
  struct node *previous = NULL;

  if(head == NULL){
    return NULL;
  }

  while(strcmp(current->username, username) != 0){
    if(current->next == NULL){
      return head;
    } else{
      previous = current;
      current = current->next;
    }
  }
  if(current == head){
    head = head->next;
  } else{
    previous->next = current->next;
  }
  free(current);
  return head;
}

//delete user by socket
struct node* deleteUserBySocket(struct node *head, int socket){
  struct node *current = head;
  struct node *previous = NULL;

  if(head == NULL){
    return NULL;
  }

  while(current!= NULL && current->socket != socket){
    previous = current;
    current = current->next;
  }
  if(current == NULL){
    return head;
  }
  if(current == head){
    head = head->next;
  } else{
    previous->next = current->next;
  }
  free(current);
  return head;
}

//print all users
void printUsers(struct node *head){
  struct node *ptr = head;
   printf("\n[Users]: ");
  while(ptr != NULL){
    printf("(%d, %s) ", ptr->socket, ptr->username);
    ptr = ptr->next;
  }
  printf("\n");
}

/////////////////// DM CONNECTIONS //////////////////////////

//add dm connection
struct dm_connection* addDMConnection(struct dm_connection *head, int socket1, int socket2){
  //check if connection exists previously
  if (!areDMConnected(head, socket1, socket2)){
    struct dm_connection *link = (struct dm_connection*) malloc(sizeof(struct dm_connection));
    link->socket1 = socket1;
    link->socket2 = socket2;
    link->next = head;
    head = link;
    printf("DM connection added: %d <-> %d\n", socket1, socket2);
  }
  else{
    printf("DM connection already exists: %d <-> %d\n", socket1, socket2);
  }
  return head;
}

//remove dm connection
struct dm_connection* removeDMConnection(struct dm_connection *head, int socket1, int socket2){
  struct dm_connection *current = head;
  struct dm_connection *previous = NULL;

  while(current != NULL){
    if((current->socket1 == socket1 && current->socket2 == socket2) || (current->socket1 == socket2 && current->socket2 == socket1)){
      if(current == head){
        head = head->next;
      } else{
        previous->next = current->next;
      }
      printf("DM connection removed: %d <-> %d\n", socket1, socket2);
      free(current);
      return head;
    }
    previous = current;
    current = current->next;
  }
  printf("DM connection not found: %d <-> %d\n", socket1, socket2);
      return head;
}

//check if two users are connected by dm
bool areDMConnected(struct dm_connection *head, int socket1, int socket2){
  struct dm_connection *current = head;

  while(current != NULL){
    if((current->socket1 == socket1 && current->socket2 == socket2) || 
    (current->socket1 == socket2 && current->socket2 == socket1)){
      return true;
    }
    current = current->next;
    }
    return false;
}

//get all dm connections for socket
void getDMConnections(struct dm_connection *head, int socket, int *connections, int *count){
  struct dm_connection *current = head;
  *count = 0;

  while(current != NULL){
    if(current->socket1 == socket){
      connections[(*count)++] = current->socket2;
    } else if(current->socket2 == socket){
      connections[(*count)++] = current->socket1;
    }
    current = current->next;
  }
}


/////////////////// ROOMLIST //////////////////////////

//insert room at the first location
struct room* insertFirstR(struct room *head, char *roomname){
  if(findR(head, roomname) == NULL){
    
    //create new room
    struct room *link = (struct room*) malloc(sizeof(struct room));
    strcpy(link->roomname, roomname);
    link->users = NULL;
    link->next = head;
    head = link;
    printf("Room created: %s\n", roomname);
  }
  else{
    printf("Room already exists: %s\n", roomname);
  }
  return head;
}

//find a room with given roomname
struct room* findR(struct room *head, char *roomname){
  struct room* current = head;

  while(current != NULL){
    if(strcmp(current->roomname, roomname) == 0){
      return current;
    }
    current = current->next;
  }
  return NULL;
}

//delete room
struct room* deleteRoom(struct room *head, char *roomname){
  struct room *current = head;
  struct room *previous = NULL;

  if(head == NULL){
    return NULL;
  }
  while(current != NULL && strcmp(current->roomname, roomname) != 0){
    previous = current;
    current = current->next;
  }
  if(current==NULL){
    return head;
  }
  if(current==head){
    head = head->next;
  }else{
    previous->next = current->next;
  }

  //free all users
  freeUserList(current->users);
  free(current);
  return head;
}

//add user to a room
int addUserToRoom(struct room *room, int socket, char* username){
  if(room == NULL){
    return -1;
  }

  //check if user is in room
  if(findU(room->users, username)!=NULL){
    printf("User %s not in room %s\n", username, room->roomname);
    return 0;
  }

  //add user from rooms List
  room->users = insertFirstU(room->users,socket, username);
  printf("User %s left room %s\n", username, room->roomname);
  return 1;
}

//remove user by room
int removeUserFromRoom(struct room *room, char *username){
  if(room == NULL){
    return -1;
  }

  //check if user is in room
  if(findU(room->users, username)==NULL){
    printf("User %s not in room %s\n", username, room->roomname);
    return 0;
  }

  //remove user from rooms List
  room->users = deleteUser(room->users, username);
  printf("User %s left room %s\n", username, room->roomname);
  return 1;

}

//check if user us in room
bool isUserInRoom(struct room *room, char *username){
  if(room == NULL){
    return false;
  }
  return findU(room->users,username) != NULL;

}

//print all rooms
void printRooms(struct room *head){
  struct room *ptr = head;
   printf("\n[Rooms]: ");
  while(ptr != NULL){
    printf("%s ", ptr->roomname);
    ptr = ptr->next;
  }
  printf("\n");

}


/////////////////// LIST CLEANUP //////////////////////////

//free all users in a list
void freeUserList(struct node *head){
  struct node *temp;
  while(head != NULL){
    temp = head;
    head = head->next;
    free(temp);
  }
}

//free all rooms
void freeRoomList(struct room *head){
  struct room *temp;
  while(head != NULL){
    temp = head;
    head = head->next;
    freeUserList(temp->users);
    free(temp);
  }
}

//free all dm connections
void freeDMList(struct dm_connection *head){
  struct dm_connection *temp;
  while(head != NULL){
    temp = head;
    head = head->next;
    free(temp);
  }
}