/*
 * priority_queue.c
 * Min-heap based priority queue for Dijkstra's algorithm
 */

#include "dhaka_routing.h"

// Create priority queue
PriorityQueue* create_priority_queue(int capacity) {
    PriorityQueue* pq = (PriorityQueue*)malloc(sizeof(PriorityQueue));
    if (pq == NULL) {
        fprintf(stderr, "Error: Memory allocation failed for priority queue\n");
        return NULL;
    }
    
    pq->nodes = (PQNode*)malloc(capacity * sizeof(PQNode));
    if (pq->nodes == NULL) {
        fprintf(stderr, "Error: Memory allocation failed for PQ nodes\n");
        free(pq);
        return NULL;
    }
    
    pq->size = 0;
    pq->capacity = capacity;
    
    return pq;
}

// Free priority queue
void free_priority_queue(PriorityQueue* pq) {
    if (pq != NULL) {
        if (pq->nodes != NULL) {
            free(pq->nodes);
        }
        free(pq);
    }
}

// Swap two nodes
static void swap_nodes(PQNode* a, PQNode* b) {
    PQNode temp = *a;
    *a = *b;
    *b = temp;
}

// Heapify up
static void heapify_up(PriorityQueue* pq, int idx) {
    while (idx > 0) {
        int parent = (idx - 1) / 2;
        
        if (pq->nodes[idx].priority < pq->nodes[parent].priority) {
            swap_nodes(&pq->nodes[idx], &pq->nodes[parent]);
            idx = parent;
        } else {
            break;
        }
    }
}

// Heapify down
static void heapify_down(PriorityQueue* pq, int idx) {
    while (true) {
        int smallest = idx;
        int left = 2 * idx + 1;
        int right = 2 * idx + 2;
        
        if (left < pq->size && pq->nodes[left].priority < pq->nodes[smallest].priority) {
            smallest = left;
        }
        
        if (right < pq->size && pq->nodes[right].priority < pq->nodes[smallest].priority) {
            smallest = right;
        }
        
        if (smallest != idx) {
            swap_nodes(&pq->nodes[idx], &pq->nodes[smallest]);
            idx = smallest;
        } else {
            break;
        }
    }
}

// Insert into priority queue
void pq_insert(PriorityQueue* pq, int node_id, double priority, double time) {
    if (pq->size >= pq->capacity) {
        // Safe realloc
        int new_capacity = pq->capacity * 2;
        PQNode* temp = (PQNode*)realloc(pq->nodes, new_capacity * sizeof(PQNode));
        if (temp == NULL) {
            fprintf(stderr, "Error: Memory reallocation failed for PQ nodes\n");
            return;
        }
        pq->nodes = temp;
        pq->capacity = new_capacity;
    }
    
    pq->nodes[pq->size].node_id = node_id;
    pq->nodes[pq->size].priority = priority;
    pq->nodes[pq->size].time = time;
    
    heapify_up(pq, pq->size);
    pq->size++;
}

// Extract minimum
PQNode pq_extract_min(PriorityQueue* pq) {
    if (pq->size == 0) {
        PQNode empty = {-1, DBL_MAX, 0.0};
        return empty;
    }
    
    PQNode min = pq->nodes[0];
    
    pq->nodes[0] = pq->nodes[pq->size - 1];
    pq->size--;
    
    if (pq->size > 0) {
        heapify_down(pq, 0);
    }
    
    return min;
}

// Check if empty
bool pq_is_empty(PriorityQueue* pq) {
    return pq->size == 0;
}

// Decrease key (for updating priorities)
void pq_decrease_key(PriorityQueue* pq, int node_id, double new_priority) {
    // Find node
    for (int i = 0; i < pq->size; i++) {
        if (pq->nodes[i].node_id == node_id) {
            if (new_priority < pq->nodes[i].priority) {
                pq->nodes[i].priority = new_priority;
                heapify_up(pq, i);
            }
            return;
        }
    }
}