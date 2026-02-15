
#include "dhaka_routing.h"

// Problem solver functions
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
    // Same as problem 2 - graph already has all modes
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
    
    // Parse arguments
    int problem_num = atoi(argv[1]);
    
    // Parse source location
    Location source, dest;
    if (sscanf(argv[2], "%lf,%lf", &source.lat, &source.lon) != 2) {
        fprintf(stderr, "Error: Invalid source format. Use lat,lon\n");
        return 1;
    }
    strcpy(source.name, "Source");
    source.id = -1;
    
    // Parse destination location
    if (sscanf(argv[3], "%lf,%lf", &dest.lat, &dest.lon) != 2) {
        fprintf(stderr, "Error: Invalid destination format. Use lat,lon\n");
        return 1;
    }
    strcpy(dest.name, "Destination");
    dest.id = -1;
    
    printf("\nSource:      (%.6f, %.6f)\n", source.lon, source.lat);
    printf("Destination: (%.6f, %.6f)\n", dest.lon, dest.lat);
    
    // Initialize graph
   Graph* graph = malloc(sizeof(Graph));

    if (!graph) {
        printf("Memory allocation failed\n");
        exit(1);
    }
    init_graph(graph);
    // Load roadmap (always needed)
    printf("\nLoading data files...\n");
    if (parse_roadmap_csv("Roadmap-Dhaka.csv", graph) == 0) {
        fprintf(stderr, "Error: Failed to load Roadmap-Dhaka.csv\n");
        fprintf(stderr, "Make sure the CSV file is in the current directory.\n");
        return 1;
    }
    
    // Load additional data based on problem number
    if (problem_num >= 2) {
        parse_route_csv("Routemap-DhakaMetroRail.csv", graph, TRANSPORT_METRO, METRO_COST_PER_KM);
    }
    
    if (problem_num >= 3) {
        parse_route_csv("Routemap-BikolpoBus.csv", graph, TRANSPORT_BIKOLPO_BUS, BIKOLPO_BUS_COST_PER_KM);
    }
    
    if (problem_num >= 6) {
        parse_route_csv("Routemap-UttaraBus.csv", graph, TRANSPORT_UTTARA_BUS, UTTARA_BUS_COST_PER_KM);
    }
    
    print_graph_stats(graph);
    
    // Solve the problem
    Solution solution;
    char kml_filename[100];
    
    switch (problem_num) {
        case 1:
            printf("\n\nSOLVING PROBLEM 1: Shortest Car Route\n");
            printf("----------------------------------------------------------------------\n");
            solution = solve_problem_1(graph, &source, &dest);
            print_solution(&solution, 1, &source, &dest);
            
            sprintf(kml_filename, "problem1_route.kml");
            generate_kml(&solution, graph, kml_filename);
            break;
            
        case 2:
            printf("\n\nSOLVING PROBLEM 2: Cheapest Route (Car + Metro)\n");
            printf("----------------------------------------------------------------------\n");
            solution = solve_problem_2(graph, &source, &dest);
            print_solution(&solution, 2, &source, &dest);
            
            sprintf(kml_filename, "problem2_route.kml");
            generate_kml(&solution, graph, kml_filename);
            break;
            
        case 3:
            printf("\n\nSOLVING PROBLEM 3: Cheapest Route (All Modes)\n");
            printf("----------------------------------------------------------------------\n");
            solution = solve_problem_3(graph, &source, &dest);
            print_solution(&solution, 3, &source, &dest);
            
            sprintf(kml_filename, "problem3_route.kml");
            generate_kml(&solution, graph, kml_filename);
            break;
            
        case 4: {
            printf("\n\nSOLVING PROBLEM 4: Cheapest Route with Start Time\n");
            printf("----------------------------------------------------------------------\n");
            
            if (argc < 5) {
                fprintf(stderr, "Error: Problem 4 requires start time\n");
                fprintf(stderr, "Usage: %s 4 <source> <dest> \"<start_time>\"\n", argv[0]);
                fprintf(stderr, "Example: %s 4 23.8341,90.3638 23.5341,90.4638 \"5:43 PM\"\n", argv[0]);
                free_graph(graph);
                return 1;
            }
            
            const char* start_time_str = argv[4];
            
            // Setup schedules for Problem 4
            Schedule schedules[10];
            int num_sched = 0;
            
            // Metro: every 15 min, 6 AM - 11 PM, 30 km/h
            schedules[num_sched].transport = TRANSPORT_METRO;
            schedules[num_sched].interval_minutes = 15;
            schedules[num_sched].start_hour = 6.0;
            schedules[num_sched].end_hour = 23.0;
            schedules[num_sched].speed = 30.0;
            num_sched++;
            
            // Bikolpo Bus: every 15 min, 6 AM - 11 PM, 30 km/h
            schedules[num_sched].transport = TRANSPORT_BIKOLPO_BUS;
            schedules[num_sched].interval_minutes = 15;
            schedules[num_sched].start_hour = 6.0;
            schedules[num_sched].end_hour = 23.0;
            schedules[num_sched].speed = 30.0;
            num_sched++;
            
            // Car: always available, 30 km/h
            schedules[num_sched].transport = TRANSPORT_CAR;
            schedules[num_sched].interval_minutes = 0;
            schedules[num_sched].start_hour = 0.0;
            schedules[num_sched].end_hour = 24.0;
            schedules[num_sched].speed = 30.0;
            num_sched++;
            
            solution = solve_problem_4(graph, &source, &dest, start_time_str, schedules, num_sched);
            print_time_solution(&solution, 4, &source, &dest, start_time_str, NULL);
            
            sprintf(kml_filename, "problem4_route.kml");
            generate_kml(&solution, graph, kml_filename);
            break;
        }
            
        case 5: {
            printf("\n\nSOLVING PROBLEM 5: Fastest Route\n");
            printf("----------------------------------------------------------------------\n");
            
            if (argc < 5) {
                fprintf(stderr, "Error: Problem 5 requires start time\n");
                fprintf(stderr, "Usage: %s 5 <source> <dest> \"<start_time>\"\n", argv[0]);
                fprintf(stderr, "Example: %s 5 23.8341,90.3638 23.5341,90.4638 \"5:43 PM\"\n", argv[0]);
                free_graph(graph);
                return 1;
            }
            
            const char* start_time_str = argv[4];
            
            // Setup schedules for Problem 5 (all 10 km/h)
            Schedule schedules[10];
            int num_sched = 0;
            
            schedules[num_sched].transport = TRANSPORT_METRO;
            schedules[num_sched].interval_minutes = 15;
            schedules[num_sched].start_hour = 6.0;
            schedules[num_sched].end_hour = 23.0;
            schedules[num_sched].speed = 10.0;
            num_sched++;
            
            schedules[num_sched].transport = TRANSPORT_BIKOLPO_BUS;
            schedules[num_sched].interval_minutes = 15;
            schedules[num_sched].start_hour = 6.0;
            schedules[num_sched].end_hour = 23.0;
            schedules[num_sched].speed = 10.0;
            num_sched++;
            
            schedules[num_sched].transport = TRANSPORT_CAR;
            schedules[num_sched].interval_minutes = 0;
            schedules[num_sched].start_hour = 0.0;
            schedules[num_sched].end_hour = 24.0;
            schedules[num_sched].speed = 10.0;
            num_sched++;
            
            solution = solve_problem_5(graph, &source, &dest, start_time_str, schedules, num_sched);
            print_time_solution(&solution, 5, &source, &dest, start_time_str, NULL);
            
            sprintf(kml_filename, "problem5_route.kml");
            generate_kml(&solution, graph, kml_filename);
            break;
        }
            
        case 6: {
            printf("\n\nSOLVING PROBLEM 6: Cheapest Route with Deadline\n");
            printf("----------------------------------------------------------------------\n");
            
            if (argc < 6) {
                fprintf(stderr, "Error: Problem 6 requires start time and deadline\n");
                fprintf(stderr, "Usage: %s 6 <source> <dest> \"<start_time>\" \"<deadline>\"\n", argv[0]);
                fprintf(stderr, "Example: %s 6 23.8341,90.3638 23.5341,90.4638 \"6:45 PM\" \"8:40 PM\"\n", argv[0]);
                free_graph(graph);
                return 1;
            }
            
            const char* start_time_str = argv[4];
            const char* deadline_str = argv[5];
            
            // Setup schedules for Problem 6
            Schedule schedules[10];
            int num_sched = 0;
            
            // Metro: every 5 min, 1 AM - 11 PM, 15 km/h
            schedules[num_sched].transport = TRANSPORT_METRO;
            schedules[num_sched].interval_minutes = 5;
            schedules[num_sched].start_hour = 1.0;
            schedules[num_sched].end_hour = 23.0;
            schedules[num_sched].speed = 15.0;
            num_sched++;
            
            // Bikolpo Bus: every 20 min, 7 AM - 10 PM, 10 km/h
            schedules[num_sched].transport = TRANSPORT_BIKOLPO_BUS;
            schedules[num_sched].interval_minutes = 20;
            schedules[num_sched].start_hour = 7.0;
            schedules[num_sched].end_hour = 22.0;
            schedules[num_sched].speed = 10.0;
            num_sched++;
            
            // Uttara Bus: every 10 min, 6 AM - 11 PM, 12 km/h
            schedules[num_sched].transport = TRANSPORT_UTTARA_BUS;
            schedules[num_sched].interval_minutes = 10;
            schedules[num_sched].start_hour = 6.0;
            schedules[num_sched].end_hour = 23.0;
            schedules[num_sched].speed = 12.0;
            num_sched++;
            
            // Car: always available, 20 km/h
            schedules[num_sched].transport = TRANSPORT_CAR;
            schedules[num_sched].interval_minutes = 0;
            schedules[num_sched].start_hour = 0.0;
            schedules[num_sched].end_hour = 24.0;
            schedules[num_sched].speed = 20.0;
            num_sched++;
            
            solution = solve_problem_6(graph, &source, &dest, start_time_str, deadline_str, schedules, num_sched);
            print_time_solution(&solution, 6, &source, &dest, start_time_str, deadline_str);
            
            if (solution.feasible) {
                sprintf(kml_filename, "problem6_route.kml");
                generate_kml(&solution, graph, kml_filename);
            }
            break;
        }
            
        default:
            fprintf(stderr, "Error: Invalid problem number. Use 1-6.\n");
            print_usage(argv[0]);
            free_graph(graph);
            return 1;
    }
    
    // Cleanup
    free_graph(graph);
    
    printf("\n");
    printf("======================================================================\n");
    printf("Execution completed successfully!\n");
    printf("======================================================================\n\n");
    
    return 0;
}
