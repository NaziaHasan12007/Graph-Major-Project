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
#include <ctype.h>

// -------------------- CONSTANTS --------------------
#define MAX_NODES 200000
#define MAX_EDGES 5000000
#define MAX_PATH_LENGTH 100
#define MAX_LINE_LENGTH 4096
#define MAX_NAME_LENGTH 128
#define MAX_SEGMENTS 100
#define LINE_BUFFER_SIZE 4096
#define INITIAL_CAPACITY 128
#define MAX_PATH_SEGMENTS 1000

#define EARTH_RADIUS 6371.0  // km
#define WALK_SPEED 2.0       // km/h
#define PI 3.14159265358979323846

#define HASH_SIZE 131071      // large prime for hash table
#define NODE_EPSILON 1e-6

// Cost per kilometer
#define CAR_COST_PER_KM 20.0
#define METRO_COST_PER_KM 5.0
#define BIKOLPO_BUS_COST_PER_KM 7.0
#define UTTARA_BUS_COST_PER_KM 10.0

// -------------------- ENUMS --------------------
typedef enum {
    TRANSPORT_CAR,
    TRANSPORT_METRO,
    TRANSPORT_BIKOLPO_BUS,
    TRANSPORT_UTTARA_BUS,
    TRANSPORT_WALK
} TransportType;

// -------------------- STRUCTURES --------------------
typedef struct {
    double lat;
    double lon;
    char name[MAX_NAME_LENGTH];
    int id;  // Unique identifier
} Location;

typedef struct Edge {
    int from_id;
    int to_id;
    double distance;  // km
    double cost;      // BDT
    double speed;     // km/h
    TransportType transport_type;
    struct Edge* next;  // adjacency list
} Edge;

typedef struct HashNode {
    double lat;
    double lon;
    int node_id;
    char name[MAX_NAME_LENGTH];
    struct HashNode* next;
} HashNode;

typedef struct Graph {
    Location nodes[MAX_NODES];
    Edge* adj_list[MAX_NODES];
    int num_nodes;
    int num_edges;

    HashNode* hash_table[HASH_SIZE]; // for optimized lookup
} Graph;

typedef struct PQNode {
    int node_id;
    double priority;  // distance, cost, or time
    double time;      // for time-based problems
} PQNode;

typedef struct {
    PQNode* nodes;
    int size;
    int capacity;
} PriorityQueue;

typedef struct {
    int from_id;
    int to_id;
    TransportType transport;
    double distance;
    double cost;
    double departure_time;  // Hours since midnight
    double arrival_time;
    Location from;          // optional copy of coordinates
    Location to;
} PathSegment;

typedef struct {
    PathSegment segments[MAX_SEGMENTS];
    int num_segments;
    double total_distance;
    double total_cost;
    double total_time;
    bool feasible;
} Solution;

typedef struct {
    TransportType transport;
    int interval_minutes;
    double start_hour;  // hours since midnight
    double end_hour;
    double speed;
} Schedule;

// -------------------- UTILITY FUNCTION DECLARATIONS --------------------
double deg_to_rad(double deg);
double haversine_distance(Location* loc1, Location* loc2);
int location_equal(Location* loc1, Location* loc2);
void copy_location(Location* dest, Location* src);
void init_solution(Solution* sol);
double time_str_to_hours(const char* time_str);
void hours_to_time_str(double hours, char* buffer);
double get_cost_per_km(TransportType type);
const char* get_transport_name(TransportType type);

// -------------------- GRAPH FUNCTIONS --------------------
void init_graph(Graph* graph);
void add_edge(Graph* graph, int from_id, int to_id, double distance, TransportType type, double cost, double speed);
int find_or_add_node(Graph* graph, const char* name, double lat, double lon);
int find_nearest_node(Graph* graph, Location* target, double* min_dist);
void update_edge_speeds(Graph* graph, TransportType type, double new_speed);
int find_node_by_name(Graph* graph, const char* name);

// -------------------- CSV PARSING --------------------
int parse_roadmap_csv(const char* filename, Graph* graph);
int parse_route_csv(const char* filename, Graph* graph, TransportType type, double cost_per_km);

// -------------------- PRIORITY QUEUE --------------------
PriorityQueue* create_priority_queue(int capacity);
void free_priority_queue(PriorityQueue* pq);
void pq_insert(PriorityQueue* pq, int node_id, double priority, double time);
PQNode pq_extract_min(PriorityQueue* pq);
bool pq_is_empty(PriorityQueue* pq);
void pq_decrease_key(PriorityQueue* pq, int node_id, double new_priority);

// -------------------- DIJKSTRA VARIANTS --------------------
Solution dijkstra_shortest_distance(Graph* graph, int start_id, int end_id);
Solution dijkstra_cheapest_cost(Graph* graph, int start_id, int end_id);
Solution dijkstra_time_aware_cheapest(Graph* graph, int start_id, int end_id,
                                      double start_time, Schedule* schedules, int num_schedules);
Solution dijkstra_fastest(Graph* graph, int start_id, int end_id,
                          double start_time, Schedule* schedules, int num_schedules);
Solution dijkstra_deadline_constrained(Graph* graph, int start_id, int end_id,
                                       double start_time, double deadline,
                                       Schedule* schedules, int num_schedules);

// -------------------- SCHEDULE FUNCTIONS --------------------
double get_next_departure(Schedule* schedule, double current_time);
double get_wait_time(Schedule* schedule, double arrival_time);
Schedule* find_schedule(Schedule* schedules, int num_schedules, TransportType type);

// -------------------- OUTPUT FUNCTIONS --------------------
void generate_kml(Graph* graph, Solution* solution, const char* filename);
void print_solution(Graph* graph, Solution* solution, int problem_num, Location* source, Location* dest);
void print_time_solution(Graph* graph, Solution* solution, int problem_num, Location* source,
                         Location* dest, const char* start_time, const char* deadline);

// -------------------- PROBLEM SOLVERS --------------------
Solution solve_problem_1(Graph* graph, Location* source, Location* dest);
Solution solve_problem_2(Graph* graph, Location* source, Location* dest);
Solution solve_problem_3(Graph* graph, Location* source, Location* dest);
Solution solve_problem_4(Graph* graph, Location* source, Location* dest,
                         const char* start_time, Schedule* schedules, int num_schedules);
Solution solve_problem_5(Graph* graph, Location* source, Location* dest,
                         const char* start_time, Schedule* schedules, int num_schedules);
Solution solve_problem_6(Graph* graph, Location* source, Location* dest,
                         const char* start_time, const char* deadline,
                         Schedule* schedules, int num_schedules);

// -------------------- GENERAL OUTPUT --------------------
void print_header(void);
void print_usage(const char* program_name);

// -------------------- CLEANUP --------------------
void free_graph(Graph* graph);

#endif // DHAKA_ROUTING_H