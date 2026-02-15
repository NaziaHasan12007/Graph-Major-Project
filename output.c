/*
 * output.c
 * Output functions: KML generation and solution printing
 */

#include "dhaka_routing.h"
#include <stdio.h>
#include <string.h>

// -------------------- KML GENERATION --------------------
void generate_kml(Graph* graph, Solution* solution, const char* filename) {
    FILE* file = fopen(filename, "w");
    if (!file) {
        fprintf(stderr, "Error: Cannot create KML file %s\n", filename);
        return;
    }

    fprintf(file, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
    fprintf(file, "<kml xmlns=\"http://earth.google.com/kml/2.1\">\n");
    fprintf(file, "  <Document>\n");
    fprintf(file, "    <Placemark>\n");
    fprintf(file, "      <name>%s</name>\n", filename);
    fprintf(file, "      <LineString>\n");
    fprintf(file, "        <tessellate>1</tessellate>\n");
    fprintf(file, "        <coordinates>\n");

    for (int i = 0; i < solution->num_segments; i++) {
        PathSegment* seg = &solution->segments[i];

        if (i == 0)
            fprintf(file, "          %.6f,%.6f,0\n",
                    graph->nodes[seg->from_id].lon,
                    graph->nodes[seg->from_id].lat);

        fprintf(file, "          %.6f,%.6f,0\n",
                graph->nodes[seg->to_id].lon,
                graph->nodes[seg->to_id].lat);
    }

    fprintf(file, "        </coordinates>\n");
    fprintf(file, "      </LineString>\n");
    fprintf(file, "    </Placemark>\n");
    fprintf(file, "  </Document>\n");
    fprintf(file, "</kml>\n");

    fclose(file);
    printf("\nKML file generated: %s\n", filename);
}

// -------------------- GENERAL HEADER --------------------
void print_header(void) {
    printf("\n======================================================================\n");
    printf("         DHAKA ROUTING OPTIMIZATION SYSTEM\n");
    printf("======================================================================\n");
}

void print_usage(const char* program_name) {
    printf("\nUsage: %s <problem_number> <source_lat,lon> <dest_lat,lon> [options]\n", program_name);
    printf("\nProblems:\n");
    printf("  1 - Shortest car route (distance)\n");
    printf("  2 - Cheapest route (car + metro)\n");
    printf("  3 - Cheapest route (car + metro + bus)\n");
    printf("  4 - Cheapest with start time\n");
    printf("  5 - Fastest route\n");
    printf("  6 - Cheapest with deadline\n");
    printf("\nExamples:\n");
    printf("  %s 1 23.8341,90.3638 23.5341,90.4638\n", program_name);
    printf("  %s 4 23.8341,90.3638 23.5341,90.4638 \"5:43 PM\"\n", program_name);
    printf("  %s 6 23.8341,90.3638 23.5341,90.4638 \"6:45 PM\" \"8:40 PM\"\n", program_name);
    printf("\n");
}

// -------------------- PROBLEMS 1-3 (DISTANCE/COST) --------------------
void print_solution(Graph* graph, Solution* solution, int problem_num, Location* source, Location* dest) {
    printf("\n======================================================================\n");
    printf("Problem No: %d\n", problem_num);
    printf("Source:      (%.6f, %.6f)\n", source->lon, source->lat);
    printf("Destination: (%.6f, %.6f)\n", dest->lon, dest->lat);
    printf("======================================================================\n\n");

    if (!solution->feasible) {
        printf(" No feasible route found!\n");
        printf("======================================================================\n");
        return;
    }

    printf("Route Segments:\n----------------------------------------------------------------------\n");

    for (int i = 0; i < solution->num_segments; i++) {
        PathSegment* seg = &solution->segments[i];
        const char* transport = get_transport_name(seg->transport);
        const char* from_name = graph->nodes[seg->from_id].name;
        const char* to_name   = graph->nodes[seg->to_id].name;

        printf("%2d. %s: %s (%.6f, %.6f) → %s (%.6f, %.6f)\n",
               i + 1, transport,
               from_name, seg->from.lon, seg->from.lat,
               to_name,   seg->to.lon,   seg->to.lat);

        printf("    Distance: %.2f km, Cost: ৳%.2f\n", seg->distance, seg->cost);
    }

    printf("\n======================================================================\n");
    printf("Total Distance: %.2f km\n", solution->total_distance);
    printf("Total Cost: ৳%.2f\n", solution->total_cost);
    printf("======================================================================\n");
}

// -------------------- PROBLEMS 4-6 (TIME-BASED) --------------------
void print_time_solution(Graph* graph, Solution* solution, int problem_num, Location* source,
                         Location* dest, const char* start_time, const char* deadline) {
    printf("\n======================================================================\n");
    printf("Problem No: %d\n", problem_num);
    printf("Source:      (%.6f, %.6f)\n", source->lon, source->lat);
    printf("Destination: (%.6f, %.6f)\n", dest->lon, dest->lat);

    if (start_time) printf("Starting time at source: %s\n", start_time);
    if (deadline)   printf("Destination reaching time: %s\n", deadline);

    printf("======================================================================\n\n");

    if (!solution->feasible) {
        printf(" No feasible route found that meets the deadline!\n");
        printf("======================================================================\n");
        return;
    }

    for (int i = 0; i < solution->num_segments; i++) {
        PathSegment* seg = &solution->segments[i];
        const char* transport = get_transport_name(seg->transport);
        const char* from_name = graph->nodes[seg->from_id].name;
        const char* to_name   = graph->nodes[seg->to_id].name;

        char dep_time[20], arr_time[20];
        hours_to_time_str(seg->departure_time, dep_time);
        hours_to_time_str(seg->arrival_time, arr_time);

        printf("%s - %s, Cost: ৳%.2f: ", dep_time, arr_time, seg->cost);

        if (seg->transport == TRANSPORT_WALK) {
            printf("Walk from ");
            if (i == 0) printf("Source ");
        } else {
            printf("Ride %s from ", transport);
        }

        printf("%s (%.6f, %.6f) to %s (%.6f, %.6f)\n",
               from_name, seg->from.lon, seg->from.lat,
               to_name,   seg->to.lon,   seg->to.lat);
    }

    printf("\n======================================================================\n");
    printf("Total Cost: ৳%.2f\n", solution->total_cost);

    int total_minutes = (int)(solution->total_time * 60 + 0.5);
    printf("Total Time: %d:%02d hours\n", total_minutes / 60, total_minutes % 60);

    char final_time[20];
    hours_to_time_str(solution->segments[solution->num_segments - 1].arrival_time, final_time);
    printf("Final Arrival: %s\n", final_time);

    printf("======================================================================\n");
}