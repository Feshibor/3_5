#include "functions.h"
#include <limits.h>
#include <time.h>

static int letter_id_counter = 0;

static void swap(int *a, int *b) {
    int t = *a; *a = *b; *b = t;
}

static void sift_up(Heap *h, size_t i) {
    while (i > 0 && h->data[(i-1)/2] > h->data[i]) {
        swap(&h->data[(i-1)/2], &h->data[i]);
        i = (i-1)/2;
    }
}

static void sift_down(Heap *h, size_t i) {
    while (2*i+1 < h->size) {
        size_t min = i;
        size_t l = 2*i+1, r = 2*i+2;
        if (h->data[l] < h->data[min]) min = l;
        if (r < h->size && h->data[r] < h->data[min]) min = r;
        if (min == i) break;
        swap(&h->data[i], &h->data[min]);
        i = min;
    }
}

Heap create_heap(size_t initial_capacity) {
    Heap h;
    h.capacity = initial_capacity > 0 ? initial_capacity : 16;
    h.size = 0;
    h.data = malloc(h.capacity * sizeof(int));
    return h;
}

void delete_heap(Heap *h) {
    if (h && h->data) {
        free(h->data);
        h->data = NULL;
        h->size = h->capacity = 0;
    }
}

int is_empty_heap(const Heap *h) {
    return !h || h->size == 0;
}

size_t size_heap(const Heap *h) {
    return h ? h->size : 0;
}

int peek_heap(const Heap *h) {
    if (is_empty_heap(h)) return INT_MIN;
    return h->data[0];
}

void push_heap(Heap *h, int value) {
    if (!h) return;
    if (h->size >= h->capacity) {
        h->capacity *= 2;
        h->data = realloc(h->data, h->capacity * sizeof(int));
    }
    h->data[h->size] = value;
    sift_up(h, h->size);
    h->size++;
}

int pop_heap(Heap *h) {
    if (is_empty_heap(h)) return INT_MIN;
    int result = h->data[0];
    h->data[0] = h->data[--h->size];
    if (h->size > 0) sift_down(h, 0);
    return result;
}

Heap build_heap(const int *array, size_t n) {
    Heap h = create_heap(n);
    memcpy(h.data, array, n * sizeof(int));
    h.size = n;
    for (size_t i = n/2; i > 0; i--) sift_down(&h, i-1);
    return h;
}

int is_equal_heap(const Heap *h1, const Heap *h2) {
    if (!h1 || !h2) return h1 == h2;
    if (h1->size != h2->size) return 0;
    for (size_t i = 0; i < h1->size; i++)
        if (h1->data[i] != h2->data[i]) return 0;
    return 1;
}

SkewHeap create_skew_heap(void) {
    SkewHeap h = {NULL, 0};
    return h;
}

static SkewNode* skew_merge(SkewNode *a, SkewNode *b) {
    if (!a) return b;
    if (!b) return a;
    if (a->letter->priority < b->letter->priority) {
        SkewNode *t = a; a = b; b = t;
    }
    a->right = skew_merge(a->right, b);
    SkewNode *t = a->left; a->left = a->right; a->right = t;
    return a;
}

void skew_push(SkewHeap *heap, Letter *letter) {
    SkewNode *node = malloc(sizeof(SkewNode));
    node->letter = letter;
    node->left = node->right = NULL;
    heap->root = skew_merge(heap->root, node);
    heap->size++;
}

Letter* skew_pop(SkewHeap *heap) {
    if (!heap || !heap->root) return NULL;
    Letter *letter = heap->root->letter;
    SkewNode *old = heap->root;
    heap->root = skew_merge(heap->root->left, heap->root->right);
    free(old);
    heap->size--;
    return letter;
}

Letter* skew_peek(SkewHeap *heap) {
    return (heap && heap->root) ? heap->root->letter : NULL;
}

int skew_is_empty(SkewHeap *heap) {
    return !heap || !heap->root;
}

static void free_nodes(SkewNode *n) {
    if (!n) return;
    free_nodes(n->left);
    free_nodes(n->right);
    free(n);
}

void skew_clear(SkewHeap *heap) {
    if (heap) {
        free_nodes(heap->root);
        heap->root = NULL;
        heap->size = 0;
    }
}

void log_msg(PostalSystem *sys, const char *msg) {
    if (sys && sys->log_file) {
        time_t now = time(NULL);
        char buf[20];
        strftime(buf, 20, "%H:%M:%S", localtime(&now));
        fprintf(sys->log_file, "[%s] %s\n", buf, msg);
        fflush(sys->log_file);
    }
}

PostalSystem* create_system(const char *log_file) {
    PostalSystem *sys = calloc(1, sizeof(PostalSystem));
    sys->running = 1;
    pthread_mutex_init(&sys->mutex, NULL);
    if (log_file) {
        sys->log_file = fopen(log_file, "w");
    }
    log_msg(sys, "System started");
    return sys;
}

void stop_system(PostalSystem *sys) {
    if (sys) sys->running = 0;
}

void destroy_system(PostalSystem *sys) {
    if (!sys) return;
    sys->running = 0;
    usleep(300000);
    pthread_mutex_lock(&sys->mutex);
    for (size_t i = 0; i < sys->office_count; i++) {
        skew_clear(&sys->offices[i].letters);
        free(sys->offices[i].connections);
    }
    free(sys->offices);
    free(sys->all_letters);
    if (sys->log_file) fclose(sys->log_file);
    pthread_mutex_unlock(&sys->mutex);
    pthread_mutex_destroy(&sys->mutex);
    free(sys);
}

PostOffice* find_office(PostalSystem *sys, int id) {
    for (size_t i = 0; i < sys->office_count; i++)
        if (sys->offices[i].id == id) return &sys->offices[i];
    return NULL;
}

int add_office(PostalSystem *sys, int id, size_t capacity, int *conns, size_t conn_count) {
    pthread_mutex_lock(&sys->mutex);
    if (find_office(sys, id)) {
        pthread_mutex_unlock(&sys->mutex);
        return -1;
    }
    
    sys->offices = realloc(sys->offices, (sys->office_count + 1) * sizeof(PostOffice));
    PostOffice *o = &sys->offices[sys->office_count++];
    o->id = id;
    o->capacity = capacity;
    o->letters = create_skew_heap();
    o->conn_count = conn_count;
    o->connections = NULL;
    if (conn_count > 0) {
        o->connections = malloc(conn_count * sizeof(int));
        memcpy(o->connections, conns, conn_count * sizeof(int));
    }
    
    char buf[100];
    sprintf(buf, "Office %d added", id);
    log_msg(sys, buf);
    pthread_mutex_unlock(&sys->mutex);
    return 0;
}

int load_mappings(PostalSystem *sys, const char *filename) {
    FILE *f = fopen(filename, "r");
    if (!f) return -1;
    
    int id1, id2;
    while (fscanf(f, "%d %d", &id1, &id2) == 2) {
        if (!find_office(sys, id1)) add_office(sys, id1, 100, NULL, 0);
        if (!find_office(sys, id2)) add_office(sys, id2, 100, NULL, 0);
        
        PostOffice *o1 = find_office(sys, id1);
        PostOffice *o2 = find_office(sys, id2);
        
        o1->connections = realloc(o1->connections, (o1->conn_count + 1) * sizeof(int));
        o1->connections[o1->conn_count++] = id2;
        
        o2->connections = realloc(o2->connections, (o2->conn_count + 1) * sizeof(int));
        o2->connections[o2->conn_count++] = id1;
    }
    fclose(f);
    return 0;
}

int remove_office(PostalSystem *sys, int id) {
    pthread_mutex_lock(&sys->mutex);
    PostOffice *o = find_office(sys, id);
    if (!o) {
        pthread_mutex_unlock(&sys->mutex);
        return -1;
    }
    
    for (size_t i = 0; i < sys->letter_count; i++) {
        Letter *l = &sys->all_letters[i];
        if (l->state == IN_TRANSIT && (l->sender_id == id || l->receiver_id == id)) {
            l->state = UNDELIVERED;
        }
    }
    
    skew_clear(&o->letters);
    free(o->connections);
    
    size_t idx = o - sys->offices;
    memmove(&sys->offices[idx], &sys->offices[idx+1], 
            (sys->office_count - idx - 1) * sizeof(PostOffice));
    sys->office_count--;
    
    char buf[100];
    sprintf(buf, "Office %d removed", id);
    log_msg(sys, buf);
    pthread_mutex_unlock(&sys->mutex);
    return 0;
}

int add_letter(PostalSystem *sys, LetterType type, int priority, 
               int sender, int receiver, const char *tech) {
    pthread_mutex_lock(&sys->mutex);
    PostOffice *o = find_office(sys, sender);
    if (!o || o->letters.size >= o->capacity) {
        pthread_mutex_unlock(&sys->mutex);
        return -1;
    }
    if (!find_office(sys, receiver)) {
        pthread_mutex_unlock(&sys->mutex);
        return -1;
    }
    
    sys->all_letters = realloc(sys->all_letters, (sys->letter_count + 1) * sizeof(Letter));
    Letter *l = &sys->all_letters[sys->letter_count++];
    
    l->id = ++letter_id_counter;
    l->type = type;
    l->state = IN_TRANSIT;
    l->priority = priority;
    l->sender_id = sender;
    l->receiver_id = receiver;
    l->current_id = sender;
    strncpy(l->tech_data, tech ? tech : "", 255);
    
    skew_push(&o->letters, l);
    
    char buf[100];
    sprintf(buf, "Letter %d: %d -> %d, priority %d", l->id, sender, receiver, priority);
    log_msg(sys, buf);
    int id = l->id;
    pthread_mutex_unlock(&sys->mutex);
    return id;
}

int mark_undelivered(PostalSystem *sys, int letter_id) {
    pthread_mutex_lock(&sys->mutex);
    for (size_t i = 0; i < sys->letter_count; i++) {
        if (sys->all_letters[i].id == letter_id) {
            sys->all_letters[i].state = UNDELIVERED;
            char buf[100];
            sprintf(buf, "Letter %d marked undelivered", letter_id);
            log_msg(sys, buf);
            pthread_mutex_unlock(&sys->mutex);
            return 0;
        }
    }
    pthread_mutex_unlock(&sys->mutex);
    return -1;
}

int pickup_letter(PostalSystem *sys, int letter_id) {
    pthread_mutex_lock(&sys->mutex);
    for (size_t i = 0; i < sys->letter_count; i++) {
        Letter *l = &sys->all_letters[i];
        if (l->id == letter_id) {
            if (l->state != IN_TRANSIT) {
                pthread_mutex_unlock(&sys->mutex);
                return -1;
            }
            if (l->current_id != l->receiver_id) {
                pthread_mutex_unlock(&sys->mutex);
                return -2;
            }
            l->state = DELIVERED;
            char buf[100];
            sprintf(buf, "Letter %d delivered", letter_id);
            log_msg(sys, buf);
            pthread_mutex_unlock(&sys->mutex);
            return 0;
        }
    }
    pthread_mutex_unlock(&sys->mutex);
    return -1;
}

void list_letters(PostalSystem *sys, const char *filename) {
    pthread_mutex_lock(&sys->mutex);
    FILE *f = filename ? fopen(filename, "w") : stdout;
    if (!f) f = stdout;
    
    const char *types[] = {"Normal", "Urgent"};
    const char *states[] = {"In transit", "Delivered", "Undelivered"};
    
    fprintf(f, "\n=== ALL LETTERS ===\n");
    for (size_t i = 0; i < sys->letter_count; i++) {
        Letter *l = &sys->all_letters[i];
        fprintf(f, "ID:%d Type:%s State:%s Priority:%d Route:%d->%d Current:%d\n",
                l->id, types[l->type], states[l->state], l->priority,
                l->sender_id, l->receiver_id, l->current_id);
    }
    fprintf(f, "Total: %zu\n", sys->letter_count);
    
    if (f != stdout) {
        fclose(f);
        printf("Saved to %s\n", filename);
    }
    pthread_mutex_unlock(&sys->mutex);
}

static int next_hop(PostalSystem *sys, int from, int to) {
    if (from == to) return to;
    
    int visited[1000] = {0};
    int parent[1000];
    int queue[1000];
    int front = 0, rear = 0;
    
    for (int i = 0; i < 1000; i++) parent[i] = -1;
    queue[rear++] = from;
    visited[from] = 1;
    parent[from] = from;
    
    while (front < rear) {
        int cur = queue[front++];
        PostOffice *o = find_office(sys, cur);
        if (!o) continue;
        
        for (size_t i = 0; i < o->conn_count; i++) {
            int next = o->connections[i];
            if (!visited[next]) {
                visited[next] = 1;
                parent[next] = cur;
                queue[rear++] = next;
                
                if (next == to) {
                    int path = to;
                    while (parent[path] != from) path = parent[path];
                    return path;
                }
            }
        }
    }
    return -1;
}

void transfer_step(PostalSystem *sys) {
    pthread_mutex_lock(&sys->mutex);
    
    Letter *to_move[100];
    int from_offices[100];
    int move_count = 0;
    
    for (size_t i = 0; i < sys->office_count && move_count < 100; i++) {
        PostOffice *o = &sys->offices[i];
        Letter *l = skew_peek(&o->letters);
        
        if (l && l->state == IN_TRANSIT && l->current_id == o->id && 
            l->current_id != l->receiver_id) {
            to_move[move_count] = l;
            from_offices[move_count] = o->id;
            move_count++;
        }
    }
    
    for (int i = 0; i < move_count; i++) {
        Letter *l = to_move[i];
        PostOffice *o = find_office(sys, from_offices[i]);
        if (!o) continue;
        
        int hop = next_hop(sys, o->id, l->receiver_id);
        PostOffice *target = find_office(sys, hop);
        
        if (target && target->letters.size < target->capacity) {
            skew_pop(&o->letters);
            l->current_id = hop;
            skew_push(&target->letters, l);
            
            char buf[100];
            sprintf(buf, "Letter %d: %d -> %d", l->id, o->id, hop);
            log_msg(sys, buf);
        }
    }
    
    pthread_mutex_unlock(&sys->mutex);
}

void* transfer_thread(void *arg) {
    PostalSystem *sys = (PostalSystem*)arg;
    while (sys->running) {
        transfer_step(sys);
        usleep(200000);
    }
    return NULL;
}