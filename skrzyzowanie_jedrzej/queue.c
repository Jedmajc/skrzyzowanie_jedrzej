#include "queue.h"
#include <stdlib.h>

void queue_init(VehicleQueue* q) {
	/* TODO: Wyzeruj head, tail i count */
	q->count = 0;
	q->head = NULL;
	q->tail = NULL;
}

bool queue_is_empty(const VehicleQueue* q) {
	/* TODO: Zwroc true, jesli count == 0 lub head == NULL */
	if (q->count == 0 || q->head == NULL) {
		return true;
	}
	return false;
}

bool queue_enqueue(VehicleQueue* q, Vehicle v) {

	QueueNode* new_node = (QueueNode*)malloc(sizeof(QueueNode));
	if (new_node == NULL) {
		return false;
	}

	new_node->vehicle = v;
	new_node->next = NULL;

	if (q->tail == NULL) {
		q->tail = new_node;
		q->head = new_node;
	}
	else {
		q->tail->next = new_node;
		q->tail = new_node;
	}

	q->count++;

	return true;
}

bool queue_dequeue(VehicleQueue* q, Vehicle* out_vehicle) {
	if (queue_is_empty(q)) {
		return false;
	}
	QueueNode* temp = q->head;

	if (out_vehicle != NULL) {
		*out_vehicle = temp->vehicle;
	}

	q->head = temp->next;
	if (q->head == NULL) {
		q->tail = NULL;
	}

	free(temp);

	q->count--;

	return true;
}

void queue_clear(VehicleQueue* q) {
	while (!queue_is_empty(q)) {
		queue_dequeue(q, NULL);
	}
}