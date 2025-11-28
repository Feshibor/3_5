#ifndef FUNCTIONS_H
#define FUNCTIONS_H

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>

typedef struct {
    int *data;
    size_t size;
    size_t capacity;
} Heap;

Heap create_heap(size_t initial_capacity);
void delete_heap(Heap *h);
int is_empty_heap(const Heap *h);
size_t size_heap(const Heap *h);
int peek_heap(const Heap *h);
void push_heap(Heap *h, int value);
int pop_heap(Heap *h);
Heap build_heap(const int *array, size_t n);
int is_equal_heap(const Heap *h1, const Heap *h2);

typedef enum { NORMAL, URGENT } LetterType;
typedef enum { IN_TRANSIT, DELIVERED, UNDELIVERED } LetterState;

typedef struct {
    int id;
    LetterType type;
    LetterState state;
    int priority;
    int sender_id;
    int receiver_id;
    int current_id;
    char tech_data[256];
} Letter;

typedef struct SkewNode {
    Letter *letter;
    struct SkewNode *left;
    struct SkewNode *right;
} SkewNode;

typedef struct {
    SkewNode *root;
    size_t size;
} SkewHeap;

SkewHeap create_skew_heap(void);
void skew_push(SkewHeap *heap, Letter *letter);
Letter* skew_pop(SkewHeap *heap);
Letter* skew_peek(SkewHeap *heap);
int skew_is_empty(SkewHeap *heap);
void skew_clear(SkewHeap *heap);

typedef struct {
    int id;
    size_t capacity;
    SkewHeap letters;
    int *connections;
    size_t conn_count;
} PostOffice;

typedef struct {
    PostOffice *offices;
    size_t office_count;
    Letter *all_letters;
    size_t letter_count;
    FILE *log_file;
    int running;
    pthread_mutex_t mutex;
} PostalSystem;

PostalSystem* create_system(const char *log_file);
void destroy_system(PostalSystem *sys);
int load_mappings(PostalSystem *sys, const char *filename);

int add_office(PostalSystem *sys, int id, size_t capacity, int *conns, size_t conn_count);
int remove_office(PostalSystem *sys, int id);
int add_letter(PostalSystem *sys, LetterType type, int priority, int sender, int receiver, const char *tech);
int mark_undelivered(PostalSystem *sys, int letter_id);
int pickup_letter(PostalSystem *sys, int letter_id);
void list_letters(PostalSystem *sys, const char *filename);
void transfer_step(PostalSystem *sys);

PostOffice* find_office(PostalSystem *sys, int id);
void log_msg(PostalSystem *sys, const char *msg);
void* transfer_thread(void *arg);
void stop_system(PostalSystem *sys);

#endif