#include "functions.h"

void print_menu(void) {
    printf("\n=== POSTAL SERVICE ===\n");
    printf("1. Add office\n");
    printf("2. Remove office\n");
    printf("3. Send letter\n");
    printf("4. Mark undelivered\n");
    printf("5. Pickup letter\n");
    printf("6. List letters\n");
    printf("7. List offices\n");
    printf("0. Exit\n");
    printf("Choice: ");
}

void print_offices(PostalSystem *sys) {
    pthread_mutex_lock(&sys->mutex);
    printf("\n=== OFFICES ===\n");
    for (size_t i = 0; i < sys->office_count; i++) {
        PostOffice *o = &sys->offices[i];
        printf("ID:%d Capacity:%zu Letters:%zu Connections:", 
               o->id, o->capacity, o->letters.size);
        for (size_t j = 0; j < o->conn_count; j++)
            printf(" %d", o->connections[j]);
        printf("\n");
    }
    pthread_mutex_unlock(&sys->mutex);
}

int main(int argc, char *argv[]) {
    const char *map_file = argc > 1 ? argv[1] : NULL;
    const char *log_file = argc > 2 ? argv[2] : "postal.log";
    
    PostalSystem *sys = create_system(log_file);
    
    if (map_file) {
        if (load_mappings(sys, map_file) == 0)
            printf("Mappings loaded from %s\n", map_file);
        else
            printf("Error loading %s\n", map_file);
    }
    
    pthread_t tid;
    pthread_create(&tid, NULL, transfer_thread, sys);
    printf("Auto transfer started (every 0.2 sec)\n");
    
    int choice;
    while (1) {
        print_menu();
        if (scanf("%d", &choice) != 1) {
            while (getchar() != '\n');
            continue;
        }
        
        if (choice == 0) break;
        
        int id, id2, n, priority, type;
        char tech[256];
        
        switch (choice) {
            case 1:
                printf("Office ID: "); scanf("%d", &id);
                printf("Capacity: "); scanf("%d", &n);
                printf("Connection count: "); scanf("%d", &id2);
                int conns[100];
                for (int i = 0; i < id2; i++) {
                    printf("Connection %d: ", i+1);
                    scanf("%d", &conns[i]);
                }
                if (add_office(sys, id, n, conns, id2) == 0)
                    printf("Office %d added\n", id);
                else
                    printf("Error\n");
                break;
                
            case 2:
                printf("Office ID: "); scanf("%d", &id);
                if (remove_office(sys, id) == 0)
                    printf("Removed\n");
                else
                    printf("Not found\n");
                break;
                
            case 3:
                printf("Type (0-normal, 1-urgent): "); scanf("%d", &type);
                printf("Priority: "); scanf("%d", &priority);
                printf("From: "); scanf("%d", &id);
                printf("To: "); scanf("%d", &id2);
                while (getchar() != '\n');
                printf("Tech data: "); fgets(tech, 256, stdin);
                tech[strcspn(tech, "\n")] = 0;
                n = add_letter(sys, type, priority, id, id2, tech);
                if (n > 0)
                    printf("Letter %d created\n", n);
                else
                    printf("Error\n");
                break;
                
            case 4:
                printf("Letter ID: "); scanf("%d", &id);
                if (mark_undelivered(sys, id) == 0)
                    printf("Marked\n");
                else
                    printf("Not found\n");
                break;
                
            case 5:
                printf("Letter ID: "); scanf("%d", &id);
                n = pickup_letter(sys, id);
                if (n == 0) printf("Picked up!\n");
                else if (n == -2) printf("Letter not yet delivered\n");
                else printf("Error\n");
                break;
                
            case 6:
                printf("File (Enter for screen): ");
                while (getchar() != '\n');
                fgets(tech, 256, stdin);
                tech[strcspn(tech, "\n")] = 0;
                list_letters(sys, strlen(tech) ? tech : NULL);
                break;
                
            case 7:
                print_offices(sys);
                break;
        }
    }
    
    stop_system(sys);
    pthread_join(tid, NULL);
    destroy_system(sys);
    return 0;
}