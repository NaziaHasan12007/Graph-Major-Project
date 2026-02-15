/*
 * output.c
 * Output functions: KML generation and solution printing
 */

#include "dhaka_routing.h"

// Generate KML file from solution
void generate_kml(Solution* solution, Graph* graph, const char* filename) {
    FILE* file = fopen(filename, "w");
    if (file == NULL) {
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
    
    // Write coordinates
    for (int i = 0; i < solution->num_segments; i++) {
        PathSegment* seg = &solution->segments[i];
        
        if (i == 0) {
            // Write starting point
            fprintf(file, "          %.6f,%.6f,0\n", seg->from.lon, seg->from.lat);
        }
        
        // Write ending point
        fprintf(file, "          %.6f,%.6f,0\n", seg->to.lon, seg->to.lat);
    }
    
    fprintf(file, "        </coordinates>\n");
    fprintf(file, "      </LineString>\n");
    fprintf(file, "    </Placemark>\n");
    fprintf(file, "  </Document>\n");
    fprintf(file, "</kml>\n");
    
    fclose(file);
    printf("\n✅ KML file generated: %s\n", filename);
}

// Print solution for problems 1-3
void print_solution(Solution* solution, int problem_num, Location* source, Location* dest) {
    printf("\n");
    printf("======================================================================\n");
    printf("Problem No: %d\n", problem_num);
    printf("Source: (%.6f, %.6f)\n", source->lon, source->lat);
    printf("Destination: (%.6f, %.6f)\n", dest->lon, dest->lat);
    printf("======================================================================\n\n");
    
    if (!solution->feasible) {
        printf("❌ No feasible route found!\n");
        printf("======================================================================\n");
        return;
    }
    
    printf("Route Segments:\n");
    printf("----------------------------------------------------------------------\n");
    
    for (int i = 0; i < solution->num_segments; i++) {
        PathSegment* seg = &solution->segments[i];
        const char* transport = get_transport_name(seg->transport);
        
        printf("%2d. %s: ", i+1, transport);
        
        if (strlen(seg->from_name) > 0 && strcmp(seg->from_name, "Node_") != 0) {
            printf("%s ", seg->from_name);
        }
        printf("(%.6f, %.6f) → ", seg->from.lon, seg->from.lat);
        
        if (strlen(seg->to_name) > 0 && strcmp(seg->to_name, "Node_") != 0) {
            printf("%s ", seg->to_name);
        }
        printf("(%.6f, %.6f)\n", seg->to.lon, seg->to.lat);
        
        printf("    Distance: %.2f km, Cost: ৳%.2f\n", seg->distance, seg->cost);
    }
    
    printf("\n======================================================================\n");
    printf("Total Distance: %.2f km\n", solution->total_distance);
    printf("Total Cost: ৳%.2f\n", solution->total_cost);
    printf("======================================================================\n");
}

// Print time-based solution for problems 4-6
void print_time_solution(Solution* solution, int problem_num, Location* source,
                        Location* dest, const char* start_time, const char* deadline) {
    printf("\n");
    printf("======================================================================\n");
    printf("Problem No: %d\n", problem_num);
    printf("Source: (%.6f, %.6f)\n", source->lon, source->lat);
    printf("Destination: (%.6f, %.6f)\n", dest->lon, dest->lat);
    
    if (start_time != NULL) {
        printf("Starting time at source: %s\n", start_time);
    }
    
    if (deadline != NULL) {
        printf("Destination reaching time: %s\n", deadline);
    }
    
    printf("======================================================================\n\n");
    
    if (!solution->feasible) {
        printf("❌ No feasible route found that meets the deadline!\n");
        printf("======================================================================\n");
        return;
    }
    
    // Print timeline
    for (int i = 0; i < solution->num_segments; i++) {
        PathSegment* seg = &solution->segments[i];
        const char* transport = get_transport_name(seg->transport);
        
        char dep_time[20], arr_time[20];
        hours_to_time_str(seg->departure_time, dep_time);
        hours_to_time_str(seg->arrival_time, arr_time);
        
        printf("%s - %s, Cost: ৳%.2f: ", dep_time, arr_time, seg->cost);
        
        if (seg->transport == TRANSPORT_WALK) {
            printf("Walk from ");
        } else {
            printf("Ride %s from ", transport);
        }
        
        if (strlen(seg->from_name) > 0 && strncmp(seg->from_name, "Node_", 5) != 0) {
            printf("%s ", seg->from_name);
        }
        printf("(%.6f, %.6f) to ", seg->from.lon, seg->from.lat);
        
        if (strlen(seg->to_name) > 0 && strncmp(seg->to_name, "Node_", 5) != 0) {
            printf("%s ", seg->to_name);
        }
        printf("(%.6f, %.6f).\n", seg->to.lon, seg->to.lat);
    }
    
    printf("\n======================================================================\n");
    printf("Total Cost: ৳%.2f\n", solution->total_cost);
    printf("Total Time: %.2f hours\n", solution->total_time);
    
    if (solution->num_segments > 0) {
        char final_time[20];
        hours_to_time_str(solution->segments[solution->num_segments - 1].arrival_time, final_time);
        printf("Final Arrival: %s\n", final_time);
    }
    
    printf("======================================================================\n");
}

// Print graph info
void print_header(void) {
    printf("\n");
    printf("======================================================================\n");
    printf("         DHAKA ROUTING OPTIMIZATION SYSTEM (C Implementation)\n");
    printf("         Dhaka University - Software Engineering\n");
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

