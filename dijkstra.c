/*
 * dijkstra.c
 * Unified Dijkstra engine for Problems 1-6
 */

#include "dhaka_routing.h"
#include <float.h>
#include <stdlib.h>
#include <string.h>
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
        case OPTIMIZE_DISTANCE:  // Problem 1: car only
            return edge->transport_type == TRANSPORT_CAR;
        case OPTIMIZE_COST:      // Problem 2: car + metro, Problem 3: car + metro + buses
            return (edge->transport_type == TRANSPORT_CAR ||
                    edge->transport_type == TRANSPORT_METRO ||
                    edge->transport_type == TRANSPORT_BIKOLPO_BUS ||
                    edge->transport_type == TRANSPORT_UTTARA_BUS);
        default:
            return true;  // Problems 4-6: allow all transport, filtered in schedule handling
    }
}


/*
Core unified Dijkstra engine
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
        start_id >= graph->num_nodes || end_id >= graph->num_nodes)
    {
        solution.feasible = false;
        return solution;
    }

    int n = graph->num_nodes;

    double* best_cost  = malloc(n * sizeof(double));
    double* best_time  = malloc(n * sizeof(double));
    int* previous      = malloc(n * sizeof(int));
    Edge** prev_edge   = malloc(n * sizeof(Edge*));
    double* depart     = malloc(n * sizeof(double));
    bool* visited      = malloc(n * sizeof(bool));

    if (!best_cost || !best_time || !previous ||
        !prev_edge || !depart || !visited)
    {
        solution.feasible = false;
        return solution;
    }

    for (int i = 0; i < n; i++)
    {
        best_cost[i] = DBL_MAX;
        best_time[i] = DBL_MAX;
        previous[i] = -1;
        prev_edge[i] = NULL;
        depart[i] = 0;
        visited[i] = false;
    }

    best_cost[start_id] = 0;
    best_time[start_id] = start_time;

    PriorityQueue* pq = create_priority_queue(n * 10);

    double initial_priority =
        (mode == OPTIMIZE_TIME) ? start_time : 0;

    pq_insert(pq, start_id, initial_priority, start_time);

    while (!pq_is_empty(pq))
    {
        PQNode node = pq_extract_min(pq);
        int u = node.node_id;

        if (visited[u]) continue;
        visited[u] = true;

        if (u == end_id) break;

        Edge* edge = graph->adj_list[u];

        while (edge)
        {
            if (!edge_allowed(edge, mode)) {
                edge = edge->next;
                continue;
            }

            int v = edge->to_id;

            double current_time = best_time[u];
            double departure_time = current_time;

            /*
            Handle waiting for bus/metro
            */
            Schedule* sched =
                find_schedule(schedules, num_schedules, edge->transport_type);

            if (sched &&
                edge->transport_type != TRANSPORT_CAR &&
                edge->transport_type != TRANSPORT_WALK)
            {
                double next_dep =
                    get_next_departure(sched, current_time);

                if (next_dep < 0) {
                    edge = edge->next;
                    continue;
                }

                departure_time = next_dep;
            }

            double travel_time =
                edge->distance / edge->speed;

            double arrival_time =
                departure_time + travel_time;

            if (mode == OPTIMIZE_COST_WITH_DEADLINE &&
                arrival_time > deadline)
            {
                edge = edge->next;
                continue;
            }

            double new_metric;

            switch(mode) {
                case OPTIMIZE_DISTANCE:
                    new_metric = best_cost[u] + edge->distance;
                    break;
                case OPTIMIZE_COST:
                case OPTIMIZE_COST_WITH_DEADLINE:
                    new_metric = best_cost[u] + edge->cost;
                    break;
                case OPTIMIZE_TIME:
                    new_metric = arrival_time;
                    break;
                default:
                    new_metric = best_cost[u] + edge->cost;
                    break;
            }

            bool improve = false;

            if (mode == OPTIMIZE_TIME) {
                if (arrival_time < best_time[v]) improve = true;
            } else {
                if (new_metric < best_cost[v] ||
                    (new_metric == best_cost[v] && arrival_time < best_time[v])) {
                    improve = true;
                }
            }

            if (improve)
            {
                best_cost[v] = new_metric;
                best_time[v] = arrival_time;
                previous[v] = u;
                prev_edge[v] = edge;
                depart[v] = departure_time;

                double priority =
                    (mode == OPTIMIZE_TIME) ? arrival_time : new_metric;

                pq_insert(pq, v, priority, arrival_time);
            }

            edge = edge->next;
        }
    }

    /*
    No solution
    */
    if (best_cost[end_id] == DBL_MAX) {
        solution.feasible = false;
        goto cleanup;
    }

    solution.feasible = true;
    solution.total_cost = best_cost[end_id];
    solution.total_time = best_time[end_id] - start_time;

    /*
    Reconstruct path
    */
    int stack[MAX_PATH_LENGTH];
    Edge* edges[MAX_PATH_LENGTH];
    double deps[MAX_PATH_LENGTH];
    int len = 0;
    int cur = end_id;

    while (cur != start_id && len < MAX_PATH_LENGTH)
    {
        stack[len] = cur;
        edges[len] = prev_edge[cur];
        deps[len] = depart[cur];
        cur = previous[cur];
        len++;
    }

    stack[len++] = start_id;

    for (int i = len - 1; i > 0; i--)
    {
        Edge* e = edges[i-1];
        PathSegment* seg =
            &solution.segments[solution.num_segments];

        seg->from = graph->nodes[e->from_id];
        seg->to = graph->nodes[e->to_id];

        strcpy(seg->from_name, seg->from.name);
        strcpy(seg->to_name, seg->to.name);

        seg->transport = e->transport_type;
        seg->distance = e->distance;
        seg->cost = e->cost;

        seg->departure_time = deps[i-1];
        seg->arrival_time = deps[i-1] + e->distance / e->speed;

        solution.total_distance += e->distance;

        solution.num_segments++;
    }

cleanup:
    free(best_cost);
    free(best_time);
    free(previous);
    free(prev_edge);
    free(depart);
    free(visited);
    free_priority_queue(pq);

    return solution;
}


/*
Problem 1: Shortest distance (car only)
*/
Solution dijkstra_shortest_distance(Graph* graph, int start, int end) {
    return dijkstra_core(graph, start, end, 0.0, DBL_MAX, NULL, 0, OPTIMIZE_DISTANCE);
}

/*
Problem 2: Cheapest cost (car + metro)
*/
Solution dijkstra_cheapest_cost(Graph* graph, int start, int end) {
    return dijkstra_core(graph, start, end, 0.0, DBL_MAX, NULL, 0, OPTIMIZE_COST);
}

/*
Problem 3: Cheapest cost (car + metro + buses)
*/
Solution dijkstra_cheapest_cost_with_buses(Graph* graph, int start, int end) {
    return dijkstra_core(graph, start, end, 0.0, DBL_MAX, NULL, 0, OPTIMIZE_COST);
}

/*
Problem 4: Cheapest route with time
*/
Solution dijkstra_time_aware_cheapest(Graph* graph, int start, int end, double start_time, Schedule* schedules, int num_schedules){
    return dijkstra_core(graph, start, end, start_time, DBL_MAX, schedules, num_schedules, OPTIMIZE_COST);
}

/*
Problem 5: Fastest route
*/
Solution dijkstra_fastest(Graph* graph, int start, int end, double start_time, Schedule* schedules, int num_schedules){
    return dijkstra_core(graph, start, end, start_time, DBL_MAX, schedules, num_schedules, OPTIMIZE_TIME);
}

/*
Problem 6: Deadline constrained cheapest
*/
Solution dijkstra_deadline_constrained(Graph* graph, int start, int end, double start_time, double deadline, Schedule* schedules, int num_schedules){
    return dijkstra_core(graph, start, end, start_time, deadline, schedules, num_schedules, OPTIMIZE_COST_WITH_DEADLINE);
}