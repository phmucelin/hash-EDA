hashmap_users.c

#include "../models/hashmap_users.h"
#include "../models/user_model.h"


unsigned int hash(const char* key)
{
    unsigned int hashV = 23052005;
    int c;
    while ((c = *key++))
    {
        hashV = ((hashV << 5) + hashV) + c; 
    }
    return hashV % SIZE;
}

HashTable* createHashTable()
{
    HashTable* table = (HashTable*)malloc(sizeof(HashTable));
    for (int i = 0; i < SIZE; i++)
    {
        table->table[i] = NULL;
    }
    return table;
}

void insertUser(HashTable* table, Users user)
{
    unsigned int index = hash(user.username);
    Hash* newNode = (Hash*)malloc(sizeof(Hash));
    newNode->data = user;
    newNode->next = NULL;

    if(table->buckets[index] == NULL)
    {
        table->buckets[index] = newNode;
    }
    else
    {
        newNode->next = table->buckets[index];
        table->buckets[index] = newNode;
    }
}

User* searchUser(HashTable* table, const char* username)
{
    unsigned int index = hash(username);
    Hash* current = table->buckets[index];
    while(current != NULL)
    {
        if(strcmp(current->data.username, username) == 0)
        {
            return &current->data;
        }
        current = current->next;
    }
    return NULL; // User not found
}


hashmap_users.h --> Model 

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "user_model.h"

#ifndef HASHMAP_USERS_H
#define HASHMAP_USERS_H

#define SIZE 101
typedef struct Users Users;

typedef struct HashMapUsers
{
    struct User data;
    struct HashMapUsers* next;
}Hash;

typedef struct 
{
    struct Hash* table[SIZE];
}HashTable;

#endif