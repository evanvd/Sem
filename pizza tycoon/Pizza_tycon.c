#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>
#include <stdbool.h>

#define W 3
#define P 4
#define S 4
#define TotalPizza 100

typedef struct {
    char plates[W][128];
    bool isFree[W];
    int free_workspaces_count;
    pthread_mutex_t mutex;
    pthread_cond_t IsFree;
} KitchenMonitor;

KitchenMonitor kitchen;

void kitchen_init()
{
    kitchen.free_workspaces_count = W;
    pthread_mutex_init(&kitchen.mutex, NULL);
    pthread_cond_init(&kitchen.IsFree, NULL);
    for (int i = 0; i < W; i++) {
        kitchen.isFree[i] = true;
        kitchen.plates[i][0] = '\0';
    }
}

int kitchen_acquire()
{
    pthread_mutex_lock(&kitchen.mutex);
    while (kitchen.free_workspaces_count == 0) {
        pthread_cond_wait(&kitchen.IsFree, &kitchen.mutex);
    }
    int plate_idx = -1;
    for (int i = 0; i < W; i++) {
        if (kitchen.isFree[i]) {
            plate_idx = i;
            kitchen.isFree[i] = false;
            break;
        }
    }
    kitchen.free_workspaces_count--;
    pthread_mutex_unlock(&kitchen.mutex);
    return plate_idx;
}

void kitchen_release(int plate_idx)
{
    pthread_mutex_lock(&kitchen.mutex);
    kitchen.isFree[plate_idx] = true;
    kitchen.plates[plate_idx][0] = '\0';
    kitchen.free_workspaces_count++;
    pthread_cond_signal(&kitchen.IsFree);
    pthread_mutex_unlock(&kitchen.mutex);
}

typedef struct {
    int plate_id;
    char pizza_info[128];
    bool has_pizza;
    pthread_mutex_t mutex;
    pthread_cond_t controlman;
    pthread_cond_t cook;
} ControlMonitor;

ControlMonitor control;

void control_init()
{
    control.has_pizza = false;
    control.plate_id = -1;
    control.pizza_info[0] = '\0';
    pthread_mutex_init(&control.mutex, NULL);
    pthread_cond_init(&control.controlman, NULL);
    pthread_cond_init(&control.cook, NULL);
}

void control_put(int plate_id, const char *pizza_info)
{
    pthread_mutex_lock(&control.mutex);
    while (control.has_pizza) {
        pthread_cond_wait(&control.cook, &control.mutex);
    }
    control.plate_id = plate_id;
    strcpy(control.pizza_info, pizza_info);
    control.has_pizza = true;
    pthread_cond_signal(&control.controlman);
    pthread_mutex_unlock(&control.mutex);
}

void control_get(int *plate_id, char *dest)
{
    pthread_mutex_lock(&control.mutex);
    while (!control.has_pizza) {
        pthread_cond_wait(&control.controlman, &control.mutex);
    }
    *plate_id = control.plate_id;
    strcpy(dest, control.pizza_info);
    control.has_pizza = false;
    pthread_cond_signal(&control.cook);
    pthread_mutex_unlock(&control.mutex);
}

typedef struct {
    char boxes[S][128];
    int count;
    int in;
    int out;
    pthread_mutex_t mutex;
    pthread_cond_t not_full;
    pthread_cond_t not_empty;
} WarehouseMonitor;

WarehouseMonitor warehouse;

void warehouse_init()
{
    warehouse.count = 0;
    warehouse.in = 0;
    warehouse.out = 0;
    pthread_mutex_init(&warehouse.mutex, NULL);
    pthread_cond_init(&warehouse.not_full, NULL);
    pthread_cond_init(&warehouse.not_empty, NULL);
}

void warehouse_put(const char *pizza_info)
{
    pthread_mutex_lock(&warehouse.mutex);
    while (warehouse.count == S) {
        pthread_cond_wait(&warehouse.not_full, &warehouse.mutex);
    }
    strcpy(warehouse.boxes[warehouse.in], pizza_info);
    warehouse.in = (warehouse.in + 1) % S;
    warehouse.count++;
    pthread_cond_signal(&warehouse.not_empty);
    pthread_mutex_unlock(&warehouse.mutex);
}

void warehouse_get(char *dest)
{
    pthread_mutex_lock(&warehouse.mutex);
    while (warehouse.count == 0) {
        pthread_cond_wait(&warehouse.not_empty, &warehouse.mutex);
    }
    strcpy(dest, warehouse.boxes[warehouse.out]);
    warehouse.out = (warehouse.out + 1) % S;
    warehouse.count--;
    pthread_cond_signal(&warehouse.not_full);
    pthread_mutex_unlock(&warehouse.mutex);
}

int current_order = 0;
pthread_mutex_t order_mutex = PTHREAD_MUTEX_INITIALIZER;
const char *ETALON = "osnova+nachinka+sous+zharka";

void *cook_thread(void *arg)
{
    long id = (long)arg;
    while (1) {
        pthread_mutex_lock(&order_mutex);
        if (current_order >= TotalPizza) {
            pthread_mutex_unlock(&order_mutex);
            break;
        }
        int order_num = ++current_order;
        pthread_mutex_unlock(&order_mutex);

        int pl = kitchen_acquire();

        strcpy(kitchen.plates[pl], "osnova");
        usleep(2000);
        strcat(kitchen.plates[pl], "+nachinka");
        usleep(2000);
        strcat(kitchen.plates[pl], "+sous");
        usleep(2000);
        strcat(kitchen.plates[pl], "+zharka");
        usleep(5000);

        printf("Cook %ld prepared order %d on plate %d: %s\n", id, order_num, pl, kitchen.plates[pl]);
        control_put(pl, kitchen.plates[pl]);
    }
    return NULL;
}

void *control_thread(void *arg)
{
    (void)arg;
    for (int i = 0; i < TotalPizza; i++) {
        int plate_id = -1;
        char pizza[128];
        control_get(&plate_id, pizza);
        kitchen_release(plate_id);

        if (strcmp(pizza, ETALON) == 0) {
            printf("Control approved: %s\n", pizza);
            warehouse_put(pizza);
        } else {
            printf("Control rejected: %s\n", pizza);
        }
    }
    return NULL;
}

void *courier_thread(void *arg)
{
    (void)arg;
    for (int i = 0; i < TotalPizza; i++) {
        char pizza[128];
        warehouse_get(pizza);
        printf("Courier delivered: %s\n", pizza);
        usleep(3000);
    }
    return NULL;
}

int main()
{
    kitchen_init();
    control_init();
    warehouse_init();

    pthread_t cooks[P];
    pthread_t controlman;
    pthread_t courier;

    pthread_create(&controlman, NULL, control_thread, NULL);
    pthread_create(&courier, NULL, courier_thread, NULL);

    for (long i = 0; i < P; i++) {
        pthread_create(&cooks[i], NULL, cook_thread, (void *)(i + 1));
    }

    for (int i = 0; i < P; i++) {
        pthread_join(cooks[i], NULL);
    }
    pthread_join(controlman, NULL);
    pthread_join(courier, NULL);

    printf("All pizzas completed and delivered.\n");
    return 0;
}
