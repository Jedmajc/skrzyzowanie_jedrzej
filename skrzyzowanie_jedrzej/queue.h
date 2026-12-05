#ifndef QUEUE_H
#define QUEUE_H

#include <stdbool.h>
#include "types.h"

void queue_init(VehicleQueue* q);
bool queue_is_empty(const VehicleQueue* q);
bool queue_is_full(const VehicleQueue* q);
bool queue_enqueue(VehicleQueue* q, Vehicle v);
bool queue_dequeue(VehicleQueue* q, Vehicle* out_vehicle);
void queue_clear(VehicleQueue* q);

#endif /* QUEUE_H */