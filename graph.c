/*
 * graph.c
 * Graph data structure implementation
 */

#include "dhaka_routing.h"

// Initialize graph
void init_graph(Graph* graph) {
    graph->num_nodes = 0;
    graph->num_edges = 0;

    for (int i = 0; i < MAX_NODES; i++) {
        graph->adj_list[i] = NULL;
    }
}
// Find or add node to graph
#define NODE_EPSILON 0.00001

int find_or_add_node(Graph* graph, double lat, double lon, const char* name)
{
    // Check existing nodes
    for (int i = 0; i < graph->num_nodes; i++)
    {
        if (fabs(graph->nodes[i].lat - lat) < NODE_EPSILON &&
            fabs(graph->nodes[i].lon - lon) < NODE_EPSILON)
        {
            return i;
        }
    }

    // Check capacity
    if (graph->num_nodes >= MAX_NODES)
    {
        fprintf(stderr,
        "Error: Maximum number of nodes exceeded (%d)\n",
        MAX_NODES);
        return -1;
    }

    // Add new node
    int id = graph->num_nodes;

    graph->nodes[id].lat = lat;
    graph->nodes[id].lon = lon;
    graph->nodes[id].id  = id;

    if (name && name[0] != '\0')
    {
        strncpy(graph->nodes[id].name, name, MAX_NAME_LENGTH - 1);
        graph->nodes[id].name[MAX_NAME_LENGTH - 1] = '\0';
    }
    else
    {
        snprintf(graph->nodes[id].name,
                 MAX_NAME_LENGTH,
                 "Node_%d", id);
    }

    graph->num_nodes++;

    return id;
}

// Add edge to graph (bidirectional)
void add_edge(Graph* graph, int from_id, int to_id, double distance,
              TransportType type, double cost, double speed) {
    
    if (from_id < 0 || from_id >= graph->num_nodes ||
        to_id < 0 || to_id >= graph->num_nodes) {
        fprintf(stderr, "Error: Invalid node IDs in add_edge\n");
        return;
    }

    // determine cost per km and speed based on transport type
    double cost_per_km;

    switch(type)
    {
        case TRANSPORT_CAR:
            cost_per_km = 20;
            speed = 30;
            break;

        case TRANSPORT_METRO:
            cost_per_km = 5;
            speed = 30;
            break;

        case TRANSPORT_BIKOLPO_BUS:
            cost_per_km = 7;
            speed = 30;
            break;

        case TRANSPORT_UTTARA_BUS:
            cost_per_km = 10;
            speed = 30;
            break;

        default:
            fprintf(stderr, "Warning: Unknown transport type\n");
            cost_per_km = 0;
            speed = 1;
            break;
    }

    // compute cost from distance
    cost = distance * cost_per_km;

    // Add forward edge
    Edge* edge = (Edge*)malloc(sizeof(Edge));
    if (edge == NULL) {
        fprintf(stderr, "Error: Memory allocation failed for edge\n");
        return;
    }
    
    edge->from_id = from_id;
    edge->to_id = to_id;
    edge->distance = distance;
    edge->cost = cost;
    edge->speed = speed;
    edge->transport_type = type;
    edge->next = graph->adj_list[from_id];
    graph->adj_list[from_id] = edge;
    
    // Add reverse edge
    Edge* reverse = (Edge*)malloc(sizeof(Edge));
    if (reverse == NULL) {
        fprintf(stderr, "Error: Memory allocation failed for reverse edge\n");
        return;
    }
    
    reverse->from_id = to_id;
    reverse->to_id = from_id;
    reverse->distance = distance;
    reverse->cost = cost;
    reverse->speed = speed;
    reverse->transport_type = type;
    reverse->next = graph->adj_list[to_id];
    graph->adj_list[to_id] = reverse;
    
    graph->num_edges += 2;
}

// Update edge speeds for a specific transport type
void update_edge_speeds(Graph* graph, TransportType type, double new_speed) {
    for (int i = 0; i < graph->num_nodes; i++) {
        Edge* edge = graph->adj_list[i];
        while (edge != NULL) {
            if (edge->transport_type == type) {
                edge->speed = new_speed;
            }
            edge = edge->next;
        }
    }
}

// Find nearest node to a location
int find_nearest_node(Graph* graph, Location* target, double* min_dist) {
    if (graph->num_nodes == 0) {
        *min_dist = DBL_MAX;
        return -1;
    }
    
    int nearest_id = 0;
    *min_dist = haversine_distance(target, &graph->nodes[0]);
    
    for (int i = 1; i < graph->num_nodes; i++) {
        double dist = haversine_distance(target, &graph->nodes[i]);
        if (dist < *min_dist) {
            *min_dist = dist;
            nearest_id = i;
        }
    }
    
    return nearest_id;
}

// Free graph memory
void free_graph(Graph* graph) {
    for (int i = 0; i < graph->num_nodes; i++) {
        Edge* edge = graph->adj_list[i];
        while (edge != NULL) {
            Edge* next = edge->next;
            free(edge);
            edge = next;
        }
        graph->adj_list[i] = NULL;
    }
    graph->num_nodes = 0;
    graph->num_edges = 0;
}

// Print graph statistics
void print_graph_stats(Graph* graph) {
    printf("\nGraph Statistics:\n");
    printf("  Nodes: %d\n", graph->num_nodes);
    printf("  Edges: %d\n", graph->num_edges);
    
    // Count edges by type
    int car_edges = 0, metro_edges = 0, bus_edges = 0;
    for (int i = 0; i < graph->num_nodes; i++) {
        Edge* edge = graph->adj_list[i];
        while (edge != NULL) {
            if (edge->transport_type == TRANSPORT_CAR) car_edges++;
            else if (edge->transport_type == TRANSPORT_METRO) metro_edges++;
            else if (edge->transport_type == TRANSPORT_BIKOLPO_BUS || 
                     edge->transport_type == TRANSPORT_UTTARA_BUS) bus_edges++;
            edge = edge->next;
        }
    }
    
    printf("  Car roads: %d\n", car_edges);
    printf("  Metro links: %d\n", metro_edges);
    printf("  Bus routes: %d\n", bus_edges);
}
