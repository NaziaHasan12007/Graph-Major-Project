/*
 * dijkstra.c
 * Unified Dijkstra engine for Problems 1-6
 */

#include "dhaka_routing.h"
#include <float.h>
#include <stdlib.h>
#include <stdbool.h>

/*
Optimization modes
*/
typedef enum {
    OPTIMIZE_DISTANCE,
    OPTIMIZE_COST,
    OPTIMIZE_TIME,
    OPTIMIZE_COST_WITH_DEADLINE
} OptimizationMode;

/*
Helper: check if edge is allowed for current problem
*/
static bool edge_allowed(Edge* edge, OptimizationMode mode) {
    switch (mode) {
        case OPTIMIZE_DISTANCE: // Problem 1: car only
            return edge->transport_type == TRANSPORT_CAR;
        case OPTIMIZE_COST:     // Problems 2-3: car + metro + buses
            return (edge->transport_type == TRANSPORT_CAR ||
                    edge->transport_type == TRANSPORT_METRO ||
                    edge->transport_type == TRANSPORT_BIKOLPO_BUS ||
                    edge->transport_type == TRANSPORT_UTTARA_BUS);
        default:                // Problems 4-6: all allowed (schedule filtered later)
            return true;
    }
}

/*
Core Dijkstra engine
*/
static Solution dijkstra_core(
    Graph* graph,
    int start_id,
    int end_id,
    double start_time,
    double deadline,
    Schedule* schedules,
    int num_schedules,
    OptimizationMode mode)
{
    Solution solution;
    init_solution(&solution);

    if (!graph || start_id < 0 || end_id < 0 || 
        start_id >= graph->num_nodes || end_id >= graph->num_nodes) {
        solution.feasible = false;
        return solution;
    }

    int n = graph->num_nodes;

    double* best_cost = malloc(n * sizeof(double));
    double* best_time = malloc(n * sizeof(double));
    int* previous = malloc(n * sizeof(int));
    Edge** prev_edge = malloc(n * sizeof(Edge*));
    double* depart = malloc(n * sizeof(double));
    bool* visited = malloc(n * sizeof(bool));

    if (!best_cost || !best_time || !previous || !prev_edge || !depart || !visited) {
        solution.feasible = false;
        goto cleanup;
    }

    for (int i = 0; i < n; i++) {
        best_cost[i] = DBL_MAX;
        best_time[i] = DBL_MAX;
        previous[i] = -1;
        prev_edge[i] = NULL;
        depart[i] = 0;
        visited[i] = false;
    }

    best_cost[start_id] = 0;
    best_time[start_id] = start_time;

    PriorityQueue* pq = NULL;
    pq=create_priority_queue(n * 10);;
    if (!pq) { solution.feasible = false; goto cleanup; }

    pq_insert(pq, start_id, (mode == OPTIMIZE_TIME) ? start_time : 0, start_time);

    while (!pq_is_empty(pq)) {
        PQNode node = pq_extract_min(pq);
        int u = node.node_id;
        if (visited[u]) continue;
        visited[u] = true;
        if (u == end_id) break;

        for (Edge* edge = graph->adj_list[u]; edge; edge = edge->next) {
            if (!edge_allowed(edge, mode)) continue;

            int v = edge->to_id;
            double departure_time = best_time[u];

            // Schedule handling
            if (schedules && edge->transport_type != TRANSPORT_CAR &&
                edge->transport_type != TRANSPORT_WALK) 
            {
                Schedule* sched = find_schedule(schedules, num_schedules, edge->transport_type);
                if (sched) {
                    double next_dep = get_next_departure(sched, best_time[u]);
                    if (next_dep < 0) continue;
                    departure_time = next_dep;
                }
            }

            double travel_time = edge->distance / edge->speed;
            double arrival_time = departure_time + travel_time;

            if (mode == OPTIMIZE_COST_WITH_DEADLINE && arrival_time > deadline) continue;

            double new_metric;
            switch(mode) {
                case OPTIMIZE_DISTANCE: new_metric = best_cost[u] + edge->distance; break;
                case OPTIMIZE_COST: case OPTIMIZE_COST_WITH_DEADLINE: new_metric = best_cost[u] + edge->cost; break;
                case OPTIMIZE_TIME: new_metric = arrival_time; break;
                default: new_metric = best_cost[u] + edge->cost; break;
            }

            bool improve = false;
            if (mode == OPTIMIZE_TIME) {
                if (arrival_time < best_time[v]) improve = true;
            } else {
                if (new_metric < best_cost[v] || 
                    (new_metric == best_cost[v] && arrival_time < best_time[v])) improve = true;
            }

            if (improve) {
                best_cost[v] = new_metric;
                best_time[v] = arrival_time;
                previous[v] = u;
                prev_edge[v] = edge;
                depart[v] = departure_time;
                pq_insert(pq, v, (mode == OPTIMIZE_TIME) ? arrival_time : new_metric, arrival_time);
            }
        }
    }

    // No path found
    if (best_cost[end_id] == DBL_MAX) {
        solution.feasible = false;
        goto cleanup;
    }

    solution.feasible = true;
    solution.total_cost = best_cost[end_id];
    solution.total_time = best_time[end_id] - start_time;

    // Reconstruct path
    int stack[MAX_PATH_LENGTH];
    Edge* edges[MAX_PATH_LENGTH];
    double deps[MAX_PATH_LENGTH];
    int len = 0;
    int cur = end_id;

    while (cur != start_id && len < MAX_PATH_LENGTH) {
        stack[len] = cur;
        edges[len] = prev_edge[cur];
        deps[len] = depart[cur];
        cur = previous[cur];
        len++;
    }
    stack[len++] = start_id;

    for (int i = len - 1; i > 0; i--) {
        Edge* e = edges[i-1];
        if (!e) continue;
        PathSegment* seg = &solution.segments[solution.num_segments];

        seg->from_id = e->from_id;
        seg->to_id = e->to_id;
        seg->from = graph->nodes[e->from_id];
        seg->to   = graph->nodes[e->to_id];
        seg->transport = e->transport_type;
        seg->distance  = e->distance;
        seg->cost      = e->cost;
        seg->departure_time = deps[i-1];
        seg->arrival_time   = deps[i-1] + e->distance / e->speed;

        solution.total_distance += e->distance;
        solution.num_segments++;
        if (solution.num_segments >= MAX_PATH_SEGMENTS) break;
    }

cleanup:
    free(best_cost);
    free(best_time);
    free(previous);
    free(prev_edge);
    free(depart);
    free(visited);
    if (pq) free_priority_queue(pq);

    return solution;
}

/*
Problem-specific wrappers
*/
Solution dijkstra_shortest_distance(Graph* g, int s, int e) {
    return dijkstra_core(g, s, e, 0.0, DBL_MAX, NULL, 0, OPTIMIZE_DISTANCE);
}
Solution dijkstra_cheapest_cost(Graph* g, int s, int e) {
    return dijkstra_core(g, s, e, 0.0, DBL_MAX, NULL, 0, OPTIMIZE_COST);
}
Solution dijkstra_cheapest_cost_with_buses(Graph* g, int s, int e) {
    return dijkstra_core(g, s, e, 0.0, DBL_MAX, NULL, 0, OPTIMIZE_COST);
}
Solution dijkstra_time_aware_cheapest(Graph* g, int s, int e, double t, Schedule* sch, int n) {
    return dijkstra_core(g, s, e, t, DBL_MAX, sch, n, OPTIMIZE_COST);
}
Solution dijkstra_fastest(Graph* g, int s, int e, double t, Schedule* sch, int n) {
    return dijkstra_core(g, s, e, t, DBL_MAX, sch, n, OPTIMIZE_TIME);
}
Solution dijkstra_deadline_constrained(Graph* g, int s, int e, double t, double d, Schedule* sch, int n) {
    return dijkstra_core(g, s, e, t, d, sch, n, OPTIMIZE_COST_WITH_DEADLINE);
}