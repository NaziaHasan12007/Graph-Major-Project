#include "dhaka_routing.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static void trim(char *str) {
    if (!str) return;
    char *end;
    while(*str && isspace((unsigned char)*str)) str++;
    end = str + strlen(str) - 1;
    while(end > str && isspace((unsigned char)*end)) { *end='\0'; end--; }
}

// ==================== ROADMAP PARSER ====================
int parse_roadmap_csv(const char *filename, Graph *graph) {
    FILE *file = fopen(filename,"r");
    if(!file){ fprintf(stderr,"Cannot open file %s\n",filename); return 0; }
    char line[LINE_BUFFER_SIZE]; int roads_added=0;

    if(fgets(line,sizeof(line),file)==NULL){ fclose(file); return 0; }

    while(fgets(line,sizeof(line),file)){
        trim(line); if(strlen(line)==0) continue;

        char *tokens[LINE_BUFFER_SIZE]; int num_tokens=0;
        char *token = strtok(line,",");
        while(token){ tokens[num_tokens++] = token; token = strtok(NULL,","); }

        if(num_tokens<3) continue;
        int coord_count = num_tokens-1;
        if(coord_count%2!=0) continue;

        for(int i=0;i<coord_count/2-1;i++){
            double lon1 = atof(tokens[1+2*i]); double lat1 = atof(tokens[1+2*i+1]);
            double lon2 = atof(tokens[1+2*(i+1)]); double lat2 = atof(tokens[1+2*(i+1)+1]);

            char from_name[MAX_NAME_LENGTH]; char to_name[MAX_NAME_LENGTH];
            snprintf(from_name,MAX_NAME_LENGTH,"Node_%.6f_%.6f",lat1,lon1);
            snprintf(to_name,MAX_NAME_LENGTH,"Node_%.6f_%.6f",lat2,lon2);

            int from_id = find_node_by_name(graph,from_name);
            if(from_id==-1) from_id = find_or_add_node(graph,from_name,lat1,lon1);

            int to_id = find_node_by_name(graph,to_name);
            if(to_id==-1) to_id = find_or_add_node(graph,to_name,lat2,lon2);

            if(from_id>=0 && to_id>=0){
                Location from = graph->nodes[from_id];
                Location to = graph->nodes[to_id];
                double dist = haversine_distance(&from,&to);
                add_edge(graph,from_id,to_id,dist,TRANSPORT_CAR,0.0,30.0);
                roads_added++;
            }
        }
    }

    fclose(file);
    printf("Parsed %s: %d road segments added\n",filename,roads_added);
    return roads_added;
}

// ==================== ROUTE PARSER ====================
int parse_route_csv(const char *filename, Graph *graph, TransportType type, double cost_per_km){
    FILE *file = fopen(filename,"r"); if(!file){ fprintf(stderr,"Cannot open file %s\n",filename); return 0; }
    char line[LINE_BUFFER_SIZE]; int segments_added=0;

    if(fgets(line,sizeof(line),file)==NULL){ fclose(file); return 0; }

    while(fgets(line,sizeof(line),file)){
        trim(line); if(strlen(line)==0) continue;
        char *tokens[LINE_BUFFER_SIZE]; int num_tokens=0;
        char *token = strtok(line,",");
        while(token){ tokens[num_tokens++]=token; token=strtok(NULL,","); }
        if(num_tokens<6) continue;

        char start_name[MAX_NAME_LENGTH]; char end_name[MAX_NAME_LENGTH];
        strncpy(start_name,tokens[num_tokens-2],MAX_NAME_LENGTH-1);
        strncpy(end_name,tokens[num_tokens-1],MAX_NAME_LENGTH-1);
        trim(start_name); trim(end_name);

        int coord_count = num_tokens-3; if(coord_count%2!=0) continue;

        for(int i=0;i<coord_count/2-1;i++){
            double lon1=atof(tokens[1+2*i]); double lat1=atof(tokens[1+2*i+1]);
            double lon2=atof(tokens[1+2*(i+1)]); double lat2=atof(tokens[1+2*(i+1)+1]);

            char from_name[MAX_NAME_LENGTH]; char to_name[MAX_NAME_LENGTH];
            if(i==0) strncpy(from_name,start_name,MAX_NAME_LENGTH);
            else snprintf(from_name,MAX_NAME_LENGTH,"Node_%.6f_%.6f",lat1,lon1);
            if(i==coord_count/2-2) strncpy(to_name,end_name,MAX_NAME_LENGTH);
            else snprintf(to_name,MAX_NAME_LENGTH,"Node_%.6f_%.6f",lat2,lon2);

            int from_id = find_node_by_name(graph,from_name);
            if(from_id==-1) from_id = find_or_add_node(graph,from_name,lat1,lon1);

            int to_id = find_node_by_name(graph,to_name);
            if(to_id==-1) to_id = find_or_add_node(graph,to_name,lat2,lon2);

            if(from_id>=0 && to_id>=0){
                Location from = graph->nodes[from_id]; Location to = graph->nodes[to_id];
                double dist = haversine_distance(&from,&to);
                double cost = dist*cost_per_km;
                add_edge(graph,from_id,to_id,dist,type,cost,30.0);
                segments_added++;
            }
        }
    }

    fclose(file);
    printf("Parsed %s: %d route segments added\n",filename,segments_added);
    return segments_added;
}