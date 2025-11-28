#include "functions.h"
#include <assert.h>

static int tests_passed = 0;
static int tests_failed = 0;

#define TEST(name) printf("Test: %s... ", name)
#define PASS() do { printf("OK\n"); tests_passed++; } while(0)
#define FAIL(msg) do { printf("FAIL: %s\n", msg); tests_failed++; } while(0)
#define CHECK(cond, msg) do { if (cond) PASS(); else FAIL(msg); } while(0)

void test_heap_create(void) {
    TEST("create_heap");
    Heap h = create_heap(10);
    CHECK(h.data != NULL && h.capacity == 10 && h.size == 0, "heap not initialized");
    delete_heap(&h);
}

void test_heap_push_pop(void) {
    TEST("push_heap/pop_heap");
    Heap h = create_heap(4);
    push_heap(&h, 5);
    push_heap(&h, 3);
    push_heap(&h, 8);
    push_heap(&h, 1);
    
    int ok = (pop_heap(&h) == 1 && pop_heap(&h) == 3 && 
              pop_heap(&h) == 5 && pop_heap(&h) == 8);
    CHECK(ok, "wrong order");
    delete_heap(&h);
}

void test_heap_peek(void) {
    TEST("peek_heap");
    Heap h = create_heap(4);
    push_heap(&h, 5);
    push_heap(&h, 2);
    int ok = (peek_heap(&h) == 2 && size_heap(&h) == 2);
    CHECK(ok, "peek failed");
    delete_heap(&h);
}

void test_heap_empty(void) {
    TEST("is_empty_heap");
    Heap h = create_heap(4);
    int ok = is_empty_heap(&h);
    push_heap(&h, 1);
    ok = ok && !is_empty_heap(&h);
    pop_heap(&h);
    ok = ok && is_empty_heap(&h);
    CHECK(ok, "empty check failed");
    delete_heap(&h);
}

void test_heap_build(void) {
    TEST("build_heap");
    int arr[] = {7, 4, 6, 3, 9, 1};
    Heap h = build_heap(arr, 6);
    int ok = (pop_heap(&h) == 1 && pop_heap(&h) == 3);
    CHECK(ok, "build failed");
    delete_heap(&h);
}

void test_heap_equal(void) {
    TEST("is_equal_heap");
    int a1[] = {1, 2, 3};
    int a2[] = {1, 2, 3};
    int a3[] = {1, 2, 4};
    Heap h1 = build_heap(a1, 3);
    Heap h2 = build_heap(a2, 3);
    Heap h3 = build_heap(a3, 3);
    int ok = is_equal_heap(&h1, &h2) && !is_equal_heap(&h1, &h3);
    CHECK(ok, "equal check failed");
    delete_heap(&h1); delete_heap(&h2); delete_heap(&h3);
}

void test_skew_heap(void) {
    TEST("skew_heap basic");
    SkewHeap sh = create_skew_heap();
    
    Letter l1 = {.id = 1, .priority = 5};
    Letter l2 = {.id = 2, .priority = 10};
    Letter l3 = {.id = 3, .priority = 3};
    
    skew_push(&sh, &l1);
    skew_push(&sh, &l2);
    skew_push(&sh, &l3);
    
    Letter *top = skew_pop(&sh);
    int ok = (top->id == 2 && top->priority == 10);
    CHECK(ok, "wrong priority order");
    skew_clear(&sh);
}

void test_postal_create(void) {
    TEST("create_system");
    PostalSystem *sys = create_system(NULL);
    sys->running = 0;
    CHECK(sys != NULL, "system is NULL");
    destroy_system(sys);
}

void test_postal_office(void) {
    TEST("add/find office");
    PostalSystem *sys = create_system(NULL);
    sys->running = 0;
    add_office(sys, 1, 50, NULL, 0);
    add_office(sys, 2, 100, (int[]){1}, 1);
    
    PostOffice *o1 = find_office(sys, 1);
    PostOffice *o2 = find_office(sys, 2);
    PostOffice *o3 = find_office(sys, 999);
    
    int ok = (o1 && o1->capacity == 50 && o2 && o2->capacity == 100 && o3 == NULL);
    CHECK(ok, "office operations failed");
    destroy_system(sys);
}

void test_postal_letter(void) {
    TEST("add letter");
    PostalSystem *sys = create_system(NULL);
    sys->running = 0;
    add_office(sys, 1, 50, NULL, 0);
    add_office(sys, 2, 50, (int[]){1}, 1);
    
    int id = add_letter(sys, NORMAL, 5, 1, 2, "test");
    CHECK(id > 0 && sys->letter_count == 1, "letter not added");
    destroy_system(sys);
}

void test_postal_transfer(void) {
    TEST("transfer letter");
    PostalSystem *sys = create_system(NULL);
    sys->running = 0;
    add_office(sys, 1, 50, NULL, 0);
    add_office(sys, 2, 50, NULL, 0);
    PostOffice *o1 = find_office(sys, 1);
    PostOffice *o2 = find_office(sys, 2);
    o1->connections = malloc(sizeof(int)); o1->connections[0] = 2; o1->conn_count = 1;
    o2->connections = malloc(sizeof(int)); o2->connections[0] = 1; o2->conn_count = 1;
    
    add_letter(sys, NORMAL, 5, 1, 2, "test");
    transfer_step(sys);
    
    int ok = (sys->all_letters[0].current_id == 2);
    CHECK(ok, "letter not transferred");
    destroy_system(sys);
}

void test_postal_pickup(void) {
    TEST("pickup letter");
    PostalSystem *sys = create_system(NULL);
    sys->running = 0;
    add_office(sys, 1, 50, NULL, 0);
    add_office(sys, 2, 50, NULL, 0);
    PostOffice *o1 = find_office(sys, 1);
    PostOffice *o2 = find_office(sys, 2);
    o1->connections = malloc(sizeof(int)); o1->connections[0] = 2; o1->conn_count = 1;
    o2->connections = malloc(sizeof(int)); o2->connections[0] = 1; o2->conn_count = 1;
    
    int id = add_letter(sys, NORMAL, 5, 1, 2, "test");
    transfer_step(sys);
    int result = pickup_letter(sys, id);
    
    int ok = (result == 0 && sys->all_letters[0].state == DELIVERED);
    CHECK(ok, "pickup failed");
    destroy_system(sys);
}

int main(void) {
    printf("\n=== HEAP TESTS ===\n");
    test_heap_create();
    test_heap_push_pop();
    test_heap_peek();
    test_heap_empty();
    test_heap_build();
    test_heap_equal();
    
    printf("\n=== SKEW HEAP TESTS ===\n");
    test_skew_heap();
    
    printf("\n=== POSTAL SYSTEM TESTS ===\n");
    test_postal_create();
    test_postal_office();
    test_postal_letter();
    test_postal_transfer();
    test_postal_pickup();
    
    printf("\n=== RESULT ===\n");
    printf("Passed: %d\n", tests_passed);
    printf("Failed: %d\n", tests_failed);
    
    return tests_failed > 0 ? 1 : 0;
}