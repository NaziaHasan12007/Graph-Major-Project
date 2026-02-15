/*
 * dhaka_routing.h
 * Header file for Dhaka Routing Optimization System
 * Data structures, constants, and function declarations
 */

#ifndef DHAKA_ROUTING_H
#define DHAKA_ROUTING_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdbool.h>
#include <time.h>
#include <limits.h>
#include <float.h>

// Constants
#define MAX_NODES 50000
#define MAX_EDGES 250000
#define MAX_PATH_LENGTH 1000
#define MAX_LINE_LENGTH 4096
#define MAX_NAME_LENGTH 100
#define MAX_SEGMENTS 100

#define EARTH_RADIUS 6371.0  // km
#define WALK_SPEED 2.0       // km/h
#define PI 3.14159265358979323846

// Cost per kilometer
#define CAR_COST_PER_KM 20.0
#define METRO_COST_PER_KM 5.0
#define BIKOLPO_BUS_COST_PER_KM 7.0
#define UTTARA_BUS_COST_PER_KM 10.0

// Transport types
typedef enum {
    TRANSPORT_CAR,
    TRANSPORT_METRO,
    TRANSPORT_BIKOLPO_BUS,
    TRANSPORT_UTTARA_BUS,
    TRANSPORT_WALK
} TransportType;

// Location structure
typedef struct {
    double lat;
    double lon;
    char name[MAX_NAME_LENGTH];
    int id;  // Unique identifier
} Location;

// Edge structure
typedef struct Edge {
    int from_id;
    int to_id;
    double distance;  // km
    double cost;      // BDT
    double speed;     // km/h
    TransportType transport_type;
    struct Edge* next;  // For adjacency list
} Edge;

// Graph structure
typedef struct {
    Location nodes[MAX_NODES];
    Edge* adj_list[MAX_NODES];
    int num_nodes;
    int num_edges;
} Graph;

// Priority queue node for Dijkstra
typedef struct PQNode {
    int node_id;
    double priority;  // distance, cost, or time
    double time;      // For time-based problems
} PQNode;

// Priority queue (min-heap)
typedef struct {
    PQNode* nodes;
    int size;
    int capacity;
} PriorityQueue;

// Path segment for output
typedef struct {
    Location from;
    Location to;
    TransportType transport;
    double distance;
    double cost;
    double departure_time;  // Hours since midnight
    double arrival_time;
    char from_name[MAX_NAME_LENGTH];
    char to_name[MAX_NAME_LENGTH];
} PathSegment;

// Solution structure
typedef struct {
    PathSegment segments[MAX_SEGMENTS];
    int num_segments;
    double total_distance;
    double total_cost;
    double total_time;
    bool feasible;
} Solution;

// Schedule information
typedef struct {
    TransportType transport;
    int interval_minutes;
    double start_hour;  // Hours since midnight (e.g., 6.0 for 6 AM)
    double end_hour;
    double speed;
} Schedule;

// Function declarations

// Utility functions
double deg_to_rad(double deg);
double haversine_distance(Location* loc1, Location* loc2);
int location_equal(Location* loc1, Location* loc2);
void copy_location(Location* dest, Location* src);
void init_solution(Solution* sol);
double time_str_to_hours(const char* time_str);
void hours_to_time_str(double hours, char* buffer);
double get_cost_per_km(TransportType type);
const char* get_transport_name(TransportType type);
// Graph functions
void init_graph(Graph* graph);
void add_edge(Graph* graph, int from_id, int to_id, double distance, TransportType type, double cost, double speed);
int find_or_add_node(Graph* graph, double lat, double lon, const char* name);
int find_nearest_node(Graph* graph, Location* target, double* min_dist);
void update_edge_speeds(Graph* graph, TransportType type, double new_speed);

// CSV parsing functions
int parse_roadmap_csv(const char* filename, Graph* graph);
int parse_route_csv(const char* filename, Graph* graph, TransportType type, double cost_per_km);

// Priority queue functions
PriorityQueue* create_priority_queue(int capacity);
void free_priority_queue(PriorityQueue* pq);
void pq_insert(PriorityQueue* pq, int node_id, double priority, double time);
PQNode pq_extract_min(PriorityQueue* pq);
bool pq_is_empty(PriorityQueue* pq);
void pq_decrease_key(PriorityQueue* pq, int node_id, double new_priority);

// Dijkstra variants
Solution dijkstra_shortest_distance(Graph* graph, int start_id, int end_id);
Solution dijkstra_cheapest_cost(Graph* graph, int start_id, int end_id);
Solution dijkstra_time_aware_cheapest(Graph* graph, int start_id, int end_id,  double start_time, Schedule* schedules, int num_schedules);
Solution dijkstra_fastest(Graph* graph, int start_id, int end_id, double start_time, Schedule* schedules, int num_schedules);
Solution dijkstra_deadline_constrained(Graph* graph, int start_id, int end_id, double start_time, double deadline, Schedule* schedules, int num_schedules);

// Schedule functions
double get_next_departure(Schedule* schedule, double current_time);
double get_wait_time(Schedule* schedule, double arrival_time);
Schedule* find_schedule(Schedule* schedules, int num_schedules, TransportType type);

// Output functions
void generate_kml(Solution* solution, Graph* graph, const char* filename);
void print_solution(Solution* solution, int problem_num, Location* source, Location* dest);
void print_time_solution(Solution* solution, int problem_num, Location* source, Location* dest, const char* start_time, const char* deadline);

// Time conversion functions
double time_str_to_hours(const char* time_str);
void hours_to_time_str(double hours, char* buffer);

// Problem solvers
Solution solve_problem_1(Graph* graph, Location* source, Location* dest);
Solution solve_problem_2(Graph* graph, Location* source, Location* dest);
Solution solve_problem_3(Graph* graph, Location* source, Location* dest);
Solution solve_problem_4(Graph* graph, Location* source, Location* dest, const char* start_time, Schedule* schedules, int num_schedules);
Solution solve_problem_5(Graph* graph, Location* source, Location* dest, const char* start_time, Schedule* schedules, int num_schedules);
Solution solve_problem_6(Graph* graph, Location* source, Location* dest, const char* start_time, const char* deadline, Schedule* schedules, int num_schedules);

// Output / utility functions
void print_header(void);
void print_usage(const char* program_name);
void print_graph_stats(Graph* graph);
void free_graph(Graph* graph);

#endif // DHAKA_ROUTING_H
