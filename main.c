#include "dhaka_routing.h"

Solution solve_problem_1(Graph* graph, Location* source, Location* dest) {
    double walk_dist;
    int start_id = find_nearest_node(graph, source, &walk_dist);
    int end_id = find_nearest_node(graph, dest, &walk_dist);

    return dijkstra_shortest_distance(graph, start_id, end_id);
}

Solution solve_problem_2(Graph* graph, Location* source, Location* dest) {
    double walk_dist;
    int start_id = find_nearest_node(graph, source, &walk_dist);
    int end_id = find_nearest_node(graph, dest, &walk_dist);

    return dijkstra_cheapest_cost(graph, start_id, end_id);
}

Solution solve_problem_3(Graph* graph, Location* source, Location* dest) {
    return solve_problem_2(graph, source, dest);
}

Solution solve_problem_4(Graph* graph, Location* source, Location* dest, const char* start_time, Schedule* schedules, int num_schedules) {
    double walk_dist;
    int start_id = find_nearest_node(graph, source, &walk_dist);
    int end_id = find_nearest_node(graph, dest, &walk_dist);

    double start_hour = time_str_to_hours(start_time);

    return dijkstra_time_aware_cheapest(graph, start_id, end_id, start_hour, schedules, num_schedules);
}

Solution solve_problem_5(Graph* graph, Location* source, Location* dest, const char* start_time, Schedule* schedules, int num_schedules) {
    double walk_dist;
    int start_id = find_nearest_node(graph, source, &walk_dist);
    int end_id = find_nearest_node(graph, dest, &walk_dist);

    double start_hour = time_str_to_hours(start_time);

    return dijkstra_fastest(graph, start_id, end_id, start_hour, schedules, num_schedules);
}

Solution solve_problem_6(Graph* graph, Location* source, Location* dest, const char* start_time, const char* deadline, Schedule* schedules, int num_schedules) {
    double walk_dist;
    int start_id = find_nearest_node(graph, source, &walk_dist);
    int end_id = find_nearest_node(graph, dest, &walk_dist);

    double start_hour = time_str_to_hours(start_time);
    double deadline_hour = time_str_to_hours(deadline);

    return dijkstra_deadline_constrained(graph, start_id, end_id, start_hour, deadline_hour, schedules, num_schedules);
}

int main(int argc, char* argv[]) {
    print_header();

    if (argc < 4) {
        print_usage(argv[0]);
        return 1;
    }

    int problem_num = atoi(argv[1]);

    // Parse source location
    Location source, dest;
    if (sscanf(argv[2], "%lf,%lf", &source.lat, &source.lon) != 2) {
        fprintf(stderr, "Error: Invalid source format. Use lat,lon\n");
        return 1;
    }
    strcpy(source.name, "Source");
    source.id = -1;

    if (sscanf(argv[3], "%lf,%lf", &dest.lat, &dest.lon) != 2) {
        fprintf(stderr, "Error: Invalid destination format. Use lat,lon\n");
        return 1;
    }
    strcpy(dest.name, "Destination");
    dest.id = -1;

    printf("\nSource:      (%.6f, %.6f)\n", source.lon, source.lat);
    printf("Destination: (%.6f, %.6f)\n", dest.lon, dest.lat);

    Graph* graph = malloc(sizeof(Graph));
    if (!graph) {
        fprintf(stderr, "Memory allocation failed\n");
        return 1;
    }
    init_graph(graph);

    printf("\nLoading data files...\n");
    if (parse_roadmap_csv("Roadmap-Dhaka.csv", graph) == 0) {
        fprintf(stderr, "Error: Failed to load Roadmap-Dhaka.csv\n");
        return 1;
    }

    if (problem_num >= 2) {
        parse_route_csv("Routemap-DhakaMetroRail.csv", graph, TRANSPORT_METRO, METRO_COST_PER_KM);
    }
    if (problem_num >= 3) {
        parse_route_csv("Routemap-BikolpoBus.csv", graph, TRANSPORT_BIKOLPO_BUS, BIKOLPO_BUS_COST_PER_KM);
    }
    if (problem_num >= 6) {
        parse_route_csv("Routemap-UttaraBus.csv", graph, TRANSPORT_UTTARA_BUS, UTTARA_BUS_COST_PER_KM);
    }

    Solution solution;
    char kml_filename[100];

    switch (problem_num) {
        case 1:
            printf("\n\nSOLVING PROBLEM 1: Shortest Car Route\n");
            solution = solve_problem_1(graph, &source, &dest);
            print_solution(graph, &solution, 1, &source, &dest);
            sprintf(kml_filename, "problem1_route.kml");
            generate_kml(graph, &solution, kml_filename);
            break;

        case 2:
            printf("\n\nSOLVING PROBLEM 2: Cheapest Route (Car + Metro)\n");
            solution = solve_problem_2(graph, &source, &dest);
            print_solution(graph, &solution, 2, &source, &dest);
            sprintf(kml_filename, "problem2_route.kml");
            generate_kml(graph, &solution, kml_filename);
            break;

        case 3:
            printf("\n\nSOLVING PROBLEM 3: Cheapest Route (All Modes)\n");
            solution = solve_problem_3(graph, &source, &dest);
            print_solution(graph, &solution, 3, &source, &dest);
            sprintf(kml_filename, "problem3_route.kml");
            generate_kml(graph, &solution, kml_filename);
            break;

        case 4: {
            if (argc < 5) {
                fprintf(stderr, "Problem 4 requires start time\n");
                free_graph(graph);
                return 1;
            }
            const char* start_time_str = argv[4];
            Schedule schedules[10];
            int num_sched = 0;

            schedules[num_sched++] = (Schedule){TRANSPORT_METRO, 15, 6.0, 23.0, 30.0};
            schedules[num_sched++] = (Schedule){TRANSPORT_BIKOLPO_BUS, 15, 6.0, 23.0, 30.0};
            schedules[num_sched++] = (Schedule){TRANSPORT_CAR, 0, 0.0, 24.0, 30.0};

            solution = solve_problem_4(graph, &source, &dest, start_time_str, schedules, num_sched);
            print_time_solution(graph, &solution, 4, &source, &dest, start_time_str, NULL);
            sprintf(kml_filename, "problem4_route.kml");
            generate_kml(graph, &solution, kml_filename);
            break;
        }

        case 5: {
            if (argc < 5) {
                fprintf(stderr, "Problem 5 requires start time\n");
                free_graph(graph);
                return 1;
            }
            const char* start_time_str = argv[4];
            Schedule schedules[10];
            int num_sched = 0;

            schedules[num_sched++] = (Schedule){TRANSPORT_METRO, 15, 6.0, 23.0, 10.0};
            schedules[num_sched++] = (Schedule){TRANSPORT_BIKOLPO_BUS, 15, 6.0, 23.0, 10.0};
            schedules[num_sched++] = (Schedule){TRANSPORT_CAR, 0, 0.0, 24.0, 10.0};

            solution = solve_problem_5(graph, &source, &dest, start_time_str, schedules, num_sched);
            print_time_solution(graph, &solution, 5, &source, &dest, start_time_str, NULL);
            sprintf(kml_filename, "problem5_route.kml");
            generate_kml(graph, &solution, kml_filename);
            break;
        }

        case 6: {
            if (argc < 6) {
                fprintf(stderr, "Problem 6 requires start time and deadline\n");
                free_graph(graph);
                return 1;
            }
            const char* start_time_str = argv[4];
            const char* deadline_str = argv[5];
            Schedule schedules[10];
            int num_sched = 0;

            schedules[num_sched++] = (Schedule){TRANSPORT_METRO, 5, 1.0, 23.0, 15.0};
            schedules[num_sched++] = (Schedule){TRANSPORT_BIKOLPO_BUS, 20, 7.0, 22.0, 10.0};
            schedules[num_sched++] = (Schedule){TRANSPORT_UTTARA_BUS, 10, 6.0, 23.0, 12.0};
            schedules[num_sched++] = (Schedule){TRANSPORT_CAR, 0, 0.0, 24.0, 20.0};

            solution = solve_problem_6(graph, &source, &dest, start_time_str, deadline_str, schedules, num_sched);
            print_time_solution(graph, &solution, 6, &source, &dest, start_time_str, deadline_str);
            if (solution.feasible) {
                sprintf(kml_filename, "problem6_route.kml");
                generate_kml(graph, &solution, kml_filename);
            }
            break;
        }

        default:
            fprintf(stderr, "Invalid problem number. Use 1-6.\n");
            print_usage(argv[0]);
            free_graph(graph);
            return 1;
    }

    free_graph(graph);

    printf("\nExecution completed successfully!\n");
    return 0;
}