/*
 * csv_parser.c
 * Robust CSV parsing for Dhaka routing (Bus/Car)
 */

#include "dhaka_routing.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define LINE_BUFFER_SIZE 4096
#define INITIAL_CAPACITY 128

// =========================
// Helper: trim whitespace
// =========================
static void trim(char *str) {
    if (!str) return;
    char *end;
    while (*str && isspace((unsigned char)*str)) str++;
    end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end)) {
        *end = '\0';
        end--;
    }
}

// =========================
// Parse coordinates string "lon1,lat1,lon2,lat2,..."
// =========================
int parse_coordinates(const char *coords_str, double **lats, double **lons, int *count) {
    if (!coords_str || !lats || !lons || !count) return 0;

    int capacity = INITIAL_CAPACITY;
    *lats = (double*)malloc(capacity * sizeof(double));
    *lons = (double*)malloc(capacity * sizeof(double));
    if (!*lats || !*lons) return 0;

    int c = 0;
    const char *ptr = coords_str;

    while (*ptr) {
        char *endptr;

        double lon = strtod(ptr, &endptr);
        if (ptr == endptr) break;
        ptr = endptr;

        while (*ptr == ',') ptr++;
        double lat = strtod(ptr, &endptr);
        if (ptr == endptr) break;
        ptr = endptr;

        if (c >= capacity) {
            capacity *= 2;
            *lats = (double*)realloc(*lats, capacity * sizeof(double));
            *lons = (double*)realloc(*lons, capacity * sizeof(double));
            if (!*lats || !*lons) break;
        }

        (*lats)[c] = lat;
        (*lons)[c] = lon;
        c++;
    }

    *count = c;
    return c;
}

// =========================
// Parse Bus/Metro route CSV
// =========================
int parse_route_csv(const char *filename, Graph *graph, TransportType type, double cost_per_km) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        fprintf(stderr, "Error: Cannot open file %s\n", filename);
        return 0;
    }

    char line[LINE_BUFFER_SIZE];
    int segments_added = 0;

    // Skip header if exists
    fgets(line, sizeof(line), file);

    while (fgets(line, sizeof(line), file)) {
        trim(line);
        if (strlen(line) == 0) continue;

        char *tokens[LINE_BUFFER_SIZE];
        int num_tokens = 0;
        char *token = strtok(line, ",");
        while (token) {
            tokens[num_tokens++] = token;
            token = strtok(NULL, ",");
        }

        if (num_tokens < 6) continue;

        char start_name[MAX_NAME_LENGTH] = "";
        char end_name[MAX_NAME_LENGTH] = "";
        strncpy(start_name, tokens[num_tokens - 2], MAX_NAME_LENGTH - 1);
        strncpy(end_name, tokens[num_tokens - 1], MAX_NAME_LENGTH - 1);
        trim(start_name);
        trim(end_name);

        int coord_count = num_tokens - 3;
        if (coord_count % 2 != 0) continue;

        double *lons = (double*)malloc((coord_count / 2) * sizeof(double));
        double *lats = (double*)malloc((coord_count / 2) * sizeof(double));
        if (!lons || !lats) { free(lons); free(lats); continue; }

        for (int i = 0; i < coord_count / 2; i++) {
            lons[i] = atof(tokens[1 + 2*i]);
            lats[i] = atof(tokens[1 + 2*i + 1]);
        }

        for (int i = 0; i < coord_count/2 - 1; i++) {
            const char *node_name_from = (i == 0) ? start_name : "";
            const char *node_name_to   = (i == coord_count/2 - 2) ? end_name : "";

            int from_id = find_or_add_node(graph, lats[i], lons[i], node_name_from);
            int to_id   = find_or_add_node(graph, lats[i+1], lons[i+1], node_name_to);
            if (from_id >= 0 && to_id >= 0) {
                Location from = graph->nodes[from_id];
                Location to   = graph->nodes[to_id];
                double dist   = haversine_distance(&from, &to);
                double cost   = dist * cost_per_km;
                add_edge(graph, from_id, to_id, dist, type, cost, 30.0);
                segments_added++;
            }
        }

        free(lats); free(lons);
    }

    fclose(file);
    printf("Parsed %s: %d route segments added\n", filename, segments_added);
    return segments_added;
}

// =========================
// Parse Car roadmap CSV
// =========================
int parse_roadmap_csv(const char *filename, Graph *graph) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        fprintf(stderr, "Error: Cannot open file %s\n", filename);
        return 0;
    }

    char line[LINE_BUFFER_SIZE];
    int roads_added = 0;

    // Skip header if exists
    fgets(line, sizeof(line), file);

    while (fgets(line, sizeof(line), file)) {
        trim(line);
        if (strlen(line) == 0) continue;

        char *tokens[LINE_BUFFER_SIZE];
        int num_tokens = 0;
        char *token = strtok(line, ",");
        while (token) {
            tokens[num_tokens++] = token;
            token = strtok(NULL, ",");
        }

        if (num_tokens < 3) continue;

        int coord_count = num_tokens - 1;
        if (coord_count % 2 != 0) continue;

        double *lons = (double*)malloc((coord_count/2) * sizeof(double));
        double *lats = (double*)malloc((coord_count/2) * sizeof(double));
        if (!lons || !lats) { free(lons); free(lats); continue; }

        for (int i = 0; i < coord_count/2; i++) {
            lons[i] = atof(tokens[1 + 2*i]);
            lats[i] = atof(tokens[1 + 2*i + 1]);
        }

        for (int i = 0; i < coord_count/2 - 1; i++) {
            int from_id = find_or_add_node(graph, lats[i], lons[i], "");
            int to_id   = find_or_add_node(graph, lats[i+1], lons[i+1], "");
            if (from_id >= 0 && to_id >= 0) {
                Location from = graph->nodes[from_id];
                Location to   = graph->nodes[to_id];
                double dist   = haversine_distance(&from, &to);
                add_edge(graph, from_id, to_id, dist, TRANSPORT_CAR, 0.0, 30.0);
                roads_added++;
            }
        }

        free(lats); free(lons);
    }

    fclose(file);
    printf("Parsed %s: %d road segments added\n", filename, roads_added);
    return roads_added;
}