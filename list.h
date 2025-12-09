#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

//user node structure
struct node {
   char username[30];
   int socket;
   struct node *next;
};

//room structure
struct room {
   char roomname[30];
   struct node *users;
   struct room *next;
};

//dm connection structure
struct dm_connection {
   int socket1; //first user sicket descriptor
   int socket2; //second user sicket descriptor
   struct dm_connection *next;
};


/////////////////// USERLIST //////////////////////////

//insert node at the first location
struct node* insertFirstU(struct node *head, int socket, char *username);

//find a node with given username
struct node* findU(struct node *head, char* username);

//find user by socket
struct node* findBySocket(struct node *head, int socket);

//delete user from list
struct node* deleteUser(struct node *head, char* username);

//delete user by socket
struct node* deleteUserBySocket(struct node *head, int socket);

//print all users
void printUsers(struct node *head);

/////////////////// DM CONNECTIONS //////////////////////////

//add dm connection
struct dm_connection* addDMConnection(struct dm_connection *head, int socket1, int socket2);

//remove dm connection
struct dm_connection* removeDMConnection(struct dm_connection *head, int socket1, int socket2);

//check if two users are connected by dm
bool areDMConnected(struct dm_connection *head, int socket1, int socket2);

//get all dm connections for socket
void getDMConnections(struct dm_connection *head, int socket, int *connections, int *count);


/////////////////// ROOMLIST //////////////////////////

//insert room at the first location
struct room* insertFirstR(struct room *head, char *roomname);

//find a room with given roomname
struct room* findR(struct room *head, char *roomname);

//delete room
struct room* deleteRoom(struct room *head, char *roomname);

//add user to a room
int addUserToRoom(struct room *room, int socket, char* username);

//remove user by room
int removeUserFromRoom(struct room *room, char *username);

//check if user us in room
bool isUserInRoom(struct room *room, char *username);

//print all rooms
void printRooms(struct room *head);


/////////////////// LIST CLEANUP //////////////////////////

//free all users in a list
void freeUserList(struct node *head);

//free all rooms
void freeRoomList(struct room *head);

//free all dm connections
void freeDMList(struct dm_connection *head);