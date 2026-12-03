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
#define PLATE_BUF_SIZE 128

const char *ETALON = "osnova+nachinka+sous+zharka";

typedef struct {
    char plates[W][PLATE_BUF_SIZE];
    int order_ids[W];
    bool isFree[W];
    int started;
    int handed_to_control;
    pthread_mutex_t mutex;
    pthread_cond_t IsFree;
} KitchenMonitor;

KitchenMonitor kitchen;

void kitchen_init(void)
{
    kitchen.started = 0;
    kitchen.handed_to_control = 0;
    pthread_mutex_init(&kitchen.mutex, NULL);
    pthread_cond_init(&kitchen.IsFree, NULL);
    for (int i = 0; i < W; i++) {
        kitchen.isFree[i] = true;
        kitchen.order_ids[i] = 0;
        kitchen.plates[i][0] = '\0';
    }
}

void kitchen_destroy(void)
{
    pthread_cond_destroy(&kitchen.IsFree);
    pthread_mutex_destroy(&kitchen.mutex);
}

int kitchen_claim_plate(int *order_num)
{
    pthread_mutex_lock(&kitchen.mutex);
    while (1) {
        if (kitchen.handed_to_control >= TotalPizza) {
            pthread_mutex_unlock(&kitchen.mutex);
            return -1;
        }

        int plate_idx = -1;
        for (int i = 0; i < W; i++) {
            if (kitchen.isFree[i] && kitchen.plates[i][0] != '\0') {
                plate_idx = i;
                break;
            }
        }

        if (plate_idx == -1 && kitchen.started < TotalPizza) {
            for (int i = 0; i < W; i++) {
                if (kitchen.isFree[i] && kitchen.plates[i][0] == '\0') {
                    plate_idx = i;
                    kitchen.started++;
                    kitchen.order_ids[i] = kitchen.started;
                    break;
                }
            }
        }

        if (plate_idx != -1) {
            kitchen.isFree[plate_idx] = false;
            *order_num = kitchen.order_ids[plate_idx];
            pthread_mutex_unlock(&kitchen.mutex);
            return plate_idx;
        }

        pthread_cond_wait(&kitchen.IsFree, &kitchen.mutex);
    }
}

bool kitchen_advance_stage(int plate_idx, char *out_pizza, size_t out_size)
{
    pthread_mutex_lock(&kitchen.mutex);
    char *plate = kitchen.plates[plate_idx];
    bool is_ready = false;

    if (plate[0] == '\0') {
        snprintf(plate, PLATE_BUF_SIZE, "osnova");
    } else if (strcmp(plate, "osnova") == 0) {
        snprintf(plate, PLATE_BUF_SIZE, "osnova+nachinka");
    } else if (strcmp(plate, "osnova+nachinka") == 0) {
        snprintf(plate, PLATE_BUF_SIZE, "osnova+nachinka+sous");
    } else if (strcmp(plate, "osnova+nachinka+sous") == 0) {
        snprintf(plate, PLATE_BUF_SIZE, "osnova+nachinka+sous+zharka");
        kitchen.handed_to_control++;
        if (kitchen.handed_to_control >= TotalPizza) {
            pthread_cond_broadcast(&kitchen.IsFree);
        }
        is_ready = true;
    }

    snprintf(out_pizza, out_size, "%s", plate);
    pthread_mutex_unlock(&kitchen.mutex);
    return is_ready;
}

void kitchen_yield_plate(int plate_idx)
{
    pthread_mutex_lock(&kitchen.mutex);
    kitchen.isFree[plate_idx] = true;
    pthread_cond_broadcast(&kitchen.IsFree);
    pthread_mutex_unlock(&kitchen.mutex);
}

void kitchen_release(int plate_idx)
{
    pthread_mutex_lock(&kitchen.mutex);
    kitchen.isFree[plate_idx] = true;
    kitchen.order_ids[plate_idx] = 0;
    kitchen.plates[plate_idx][0] = '\0';
    pthread_cond_broadcast(&kitchen.IsFree);
    pthread_mutex_unlock(&kitchen.mutex);
}

typedef struct {
    int plate_id;
    char pizza_info[PLATE_BUF_SIZE];
    bool has_pizza;
    pthread_mutex_t mutex;
    pthread_cond_t controlman;
    pthread_cond_t cook;
} ControlMonitor;

ControlMonitor control;

void control_init(void)
{
    control.has_pizza = false;
    control.plate_id = -1;
    control.pizza_info[0] = '\0';
    pthread_mutex_init(&control.mutex, NULL);
    pthread_cond_init(&control.controlman, NULL);
    pthread_cond_init(&control.cook, NULL);
}

void control_destroy(void)
{
    pthread_cond_destroy(&control.cook);
    pthread_cond_destroy(&control.controlman);
    pthread_mutex_destroy(&control.mutex);
}

void control_put(int plate_id, const char *pizza_info)
{
    pthread_mutex_lock(&control.mutex);
    while (control.has_pizza) {
        pthread_cond_wait(&control.cook, &control.mutex);
    }
    control.plate_id = plate_id;
    snprintf(control.pizza_info, PLATE_BUF_SIZE, "%s", pizza_info);
    control.has_pizza = true;
    pthread_cond_signal(&control.controlman);
    pthread_mutex_unlock(&control.mutex);
}

void control_get(int *plate_id, char *dest, size_t dest_size)
{
    pthread_mutex_lock(&control.mutex);
    while (!control.has_pizza) {
        pthread_cond_wait(&control.controlman, &control.mutex);
    }
    *plate_id = control.plate_id;
    snprintf(dest, dest_size, "%s", control.pizza_info);
    control.has_pizza = false;
    pthread_cond_signal(&control.cook);
    pthread_mutex_unlock(&control.mutex);
}

typedef struct {
    char boxes[S][PLATE_BUF_SIZE];
    int count;
    int in;
    int out;
    bool closed;
    pthread_mutex_t mutex;
    pthread_cond_t not_full;
    pthread_cond_t not_empty;
} WarehouseMonitor;

WarehouseMonitor warehouse;

void warehouse_init(void)
{
    warehouse.count = 0;
    warehouse.in = 0;
    warehouse.out = 0;
    warehouse.closed = false;
    pthread_mutex_init(&warehouse.mutex, NULL);
    pthread_cond_init(&warehouse.not_full, NULL);
    pthread_cond_init(&warehouse.not_empty, NULL);
}

void warehouse_destroy(void)
{
    pthread_cond_destroy(&warehouse.not_empty);
    pthread_cond_destroy(&warehouse.not_full);
    pthread_mutex_destroy(&warehouse.mutex);
}

void warehouse_put(const char *pizza_info)
{
    pthread_mutex_lock(&warehouse.mutex);
    while (warehouse.count == S) {
        pthread_cond_wait(&warehouse.not_full, &warehouse.mutex);
    }
    snprintf(warehouse.boxes[warehouse.in], PLATE_BUF_SIZE, "%s", pizza_info);
    warehouse.in = (warehouse.in + 1) % S;
    warehouse.count++;
    pthread_cond_signal(&warehouse.not_empty);
    pthread_mutex_unlock(&warehouse.mutex);
}

bool warehouse_get(char *dest, size_t dest_size)
{
    pthread_mutex_lock(&warehouse.mutex);
    while (warehouse.count == 0) {
        if (warehouse.closed) {
            pthread_mutex_unlock(&warehouse.mutex);
            return false;
        }
        pthread_cond_wait(&warehouse.not_empty, &warehouse.mutex);
    }
    snprintf(dest, dest_size, "%s", warehouse.boxes[warehouse.out]);
    warehouse.out = (warehouse.out + 1) % S;
    warehouse.count--;
    pthread_cond_signal(&warehouse.not_full);
    pthread_mutex_unlock(&warehouse.mutex);
    return true;
}

void warehouse_close(void)
{
    pthread_mutex_lock(&warehouse.mutex);
    warehouse.closed = true;
    pthread_cond_broadcast(&warehouse.not_empty);
    pthread_mutex_unlock(&warehouse.mutex);
}

void *cook_thread(void *arg)
{
    long id = (long)arg;
    while (1) {
        int order_num = 0;
        int pl = kitchen_claim_plate(&order_num);
        if (pl == -1) {
            break;
        }

        char pizza[PLATE_BUF_SIZE];
        bool ready = kitchen_advance_stage(pl, pizza, sizeof(pizza));
        usleep(ready ? 5000 : 2000);

        if (ready) {
            printf("Cook %ld finished order %d on plate %d: %s\n", id, order_num, pl, pizza);
            control_put(pl, pizza);
        } else {
            printf("Cook %ld updated order %d on plate %d: %s\n", id, order_num, pl, pizza);
            kitchen_yield_plate(pl);
        }
    }
    return NULL;
}

void *control_thread(void *arg)
{
    (void)arg;
    for (int i = 0; i < TotalPizza; i++) {
        int plate_id = -1;
        char pizza[PLATE_BUF_SIZE];
        control_get(&plate_id, pizza, sizeof(pizza));
        kitchen_release(plate_id);

        if (strcmp(pizza, ETALON) == 0) {
            printf("Control approved: %s\n", pizza);
            warehouse_put(pizza);
        } else {
            printf("Control rejected: %s\n", pizza);
        }
    }
    warehouse_close();
    return NULL;
}

void *courier_thread(void *arg)
{
    (void)arg;
    char pizza[PLATE_BUF_SIZE];
    while (warehouse_get(pizza, sizeof(pizza))) {
        printf("Courier delivered: %s\n", pizza);
        usleep(3000);
    }
    return NULL;
}

int main(void)
{
    kitchen_init();
    control_init();
    warehouse_init();

    pthread_t cooks[P];
    pthread_t controlman;
    pthread_t courier;

    if (pthread_create(&controlman, NULL, control_thread, NULL) != 0 ||
        pthread_create(&courier, NULL, courier_thread, NULL) != 0) {
        fprintf(stderr, "Failed to create threads\n");
        return 1;
    }

    for (long i = 0; i < P; i++) {
        if (pthread_create(&cooks[i], NULL, cook_thread, (void *)(i + 1)) != 0) {
            fprintf(stderr, "Failed to create cook thread %ld\n", i + 1);
            return 1;
        }
    }

    for (int i = 0; i < P; i++) {
        pthread_join(cooks[i], NULL);
    }
    pthread_join(controlman, NULL);
    pthread_join(courier, NULL);

    warehouse_destroy();
    control_destroy();
    kitchen_destroy();

    printf("All pizzas completed and delivered.\n");
    return 0;
}
