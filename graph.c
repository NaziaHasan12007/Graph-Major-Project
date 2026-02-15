#include "dhaka_routing.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <float.h>
#include <ctype.h>

// ==================== GRAPH INITIALIZATION ====================

void init_graph(Graph* graph) {
    graph->num_nodes = 0;
    graph->num_edges = 0;
    for (int i = 0; i < MAX_NODES; i++) graph->adj_list[i] = NULL;
    for (int i = 0; i < HASH_SIZE; i++) graph->hash_table[i] = NULL;
}

void free_graph(Graph* graph) {
    for (int i = 0; i < graph->num_nodes; i++) {
        Edge* e = graph->adj_list[i];
        while (e) { Edge* tmp = e; e = e->next; free(tmp); }
        graph->adj_list[i] = NULL;
    }
    for (int i = 0; i < HASH_SIZE; i++) {
        HashNode* hn = graph->hash_table[i];
        while (hn) { HashNode* tmp = hn; hn = hn->next; free(tmp); }
        graph->hash_table[i] = NULL;
    }
    graph->num_nodes = 0;
    graph->num_edges = 0;
}

// ==================== HASH FUNCTIONS ====================

static unsigned int hash_latlon(double lat, double lon) {
    unsigned long a = (unsigned long)(lat * 1e6);
    unsigned long b = (unsigned long)(lon * 1e6);
    return (a * 73856093UL ^ b * 19349663UL) % HASH_SIZE;
}

// ==================== NODE MANAGEMENT ====================

int find_or_add_node(Graph* graph, const char* name, double lat, double lon) {
    unsigned int h = hash_latlon(lat, lon);
    HashNode* hn = graph->hash_table[h];
    while (hn) {
        if (strcmp(hn->name, name) == 0) return hn->node_id;
        hn = hn->next;
    }

    if (graph->num_nodes >= MAX_NODES) {
        fprintf(stderr, "Error: Max nodes exceeded\n");
        return -1;
    }

    int id = graph->num_nodes;
    strncpy(graph->nodes[id].name, name, MAX_NAME_LENGTH-1);
    graph->nodes[id].name[MAX_NAME_LENGTH-1] = '\0';
    graph->nodes[id].lat = lat;
    graph->nodes[id].lon = lon;

    HashNode* new_hn = malloc(sizeof(HashNode));
    if (!new_hn) fprintf(stderr, "Warning: malloc failed for hash node\n");
    else {
        strncpy(new_hn->name, name, MAX_NAME_LENGTH-1);
        new_hn->name[MAX_NAME_LENGTH-1] = '\0';
        new_hn->lat = lat;
        new_hn->lon = lon;
        new_hn->node_id = id;
        new_hn->next = graph->hash_table[h];
        graph->hash_table[h] = new_hn;
    }

    graph->num_nodes++;
    return id;
}

// Public function to find node by name
int find_node_by_name(Graph* graph, const char* name) {
    for (int i = 0; i < graph->num_nodes; i++)
        if (strcmp(graph->nodes[i].name, name) == 0) return i;
    return -1;
}

// ==================== EDGE MANAGEMENT ====================

void add_edge(Graph* graph, int from_id, int to_id, double distance, TransportType type, double cost, double speed) {
    if (from_id < 0 || to_id < 0) return;

    Edge* e1 = malloc(sizeof(Edge));
    Edge* e2 = malloc(sizeof(Edge));
    if (!e1 || !e2) { fprintf(stderr, "Error: malloc failed for edge\n"); return; }

    e1->from_id = from_id; e1->to_id = to_id;
    e1->distance = distance; e1->cost = cost;
    e1->speed = speed; e1->transport_type = type;
    e1->next = graph->adj_list[from_id]; graph->adj_list[from_id] = e1;

    e2->from_id = to_id; e2->to_id = from_id;
    e2->distance = distance; e2->cost = cost;
    e2->speed = speed; e2->transport_type = type;
    e2->next = graph->adj_list[to_id]; graph->adj_list[to_id] = e2;

    graph->num_edges += 2;
}

// Optional convenience: add edge by names
void add_edge_by_name(Graph* graph, const char* from_name, const char* to_name, double distance, TransportType type, double cost, double speed) {
    int from_id = find_node_by_name(graph, from_name);
    int to_id = find_node_by_name(graph, to_name);
    if (from_id == -1 || to_id == -1) { fprintf(stderr, "Error: Node not found\n"); return; }
    add_edge(graph, from_id, to_id, distance, type, cost, speed);
}

// ==================== UPDATE EDGE SPEEDS ====================

void update_edge_speeds(Graph* graph, TransportType type, double new_speed) {
    for (int i = 0; i < graph->num_nodes; i++) {
        Edge* e = graph->adj_list[i];
        while (e) { if (e->transport_type == type) e->speed = new_speed; e = e->next; }
    }
}

// ==================== DISTANCE HELPERS ====================

double haversine_distance(Location* a, Location* b) {
    double lat1 = a->lat * PI/180.0, lon1 = a->lon*PI/180.0;
    double lat2 = b->lat * PI/180.0, lon2 = b->lon*PI/180.0;
    double dlat = lat2 - lat1, dlon = lon2 - lon1;
    double tmp = sin(dlat/2)*sin(dlat/2) + cos(lat1)*cos(lat2)*sin(dlon/2)*sin(dlon/2);
    return 2*EARTH_RADIUS*atan2(sqrt(tmp), sqrt(1-tmp));
}

int find_nearest_node(Graph* graph, Location* target, double* min_dist) {
    if (graph->num_nodes==0) { *min_dist=DBL_MAX; return -1; }
    int nearest=0; *min_dist = haversine_distance(target, &graph->nodes[0]);
    for (int i=1;i<graph->num_nodes;i++){
        double d = haversine_distance(target, &graph->nodes[i]);
        if (d < *min_dist) { *min_dist = d; nearest = i; }
    }
    return nearest;
}