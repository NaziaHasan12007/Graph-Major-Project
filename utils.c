/*
 * utils.c
 * Utility functions for Dhaka Routing System
 */

#include "dhaka_routing.h"

// Convert degrees to radians
double deg_to_rad(double deg) {
    return deg * PI / 180.0;
}

// Calculate haversine distance between two locations (in km)
double haversine_distance(Location* loc1, Location* loc2) {
    double lat1 = deg_to_rad(loc1->lat);
    double lon1 = deg_to_rad(loc1->lon);
    double lat2 = deg_to_rad(loc2->lat);
    double lon2 = deg_to_rad(loc2->lon);
    
    double dlat = lat2 - lat1;
    double dlon = lon2 - lon1;
    
    double a = sin(dlat/2) * sin(dlat/2) + 
               cos(lat1) * cos(lat2) * sin(dlon/2) * sin(dlon/2);
    double c = 2 * atan2(sqrt(a), sqrt(1-a));
    
    return EARTH_RADIUS * c;
}

// Check if two locations are equal (within small threshold)
int location_equal(Location* loc1, Location* loc2) {
    double lat_diff = fabs(loc1->lat - loc2->lat);
    double lon_diff = fabs(loc1->lon - loc2->lon);
    return (lat_diff < 0.000001 && lon_diff < 0.000001);
}

// Copy location
void copy_location(Location* dest, Location* src) {
    dest->lat = src->lat;
    dest->lon = src->lon;
    dest->id = src->id;
    strncpy(dest->name, src->name, MAX_NAME_LENGTH - 1);
    dest->name[MAX_NAME_LENGTH - 1] = '\0';
}

// Convert time string to hours since midnight
// Format: "6:45 PM" or "18:45"
double time_str_to_hours(const char* time_str) {
    int hour, minute;
    char period[3] = "";
    
    // Try 12-hour format first
    if (sscanf(time_str, "%d:%d %2s", &hour, &minute, period) == 3) {
        if (strcmp(period, "PM") == 0 && hour != 12) {
            hour += 12;
        } else if (strcmp(period, "AM") == 0 && hour == 12) {
            hour = 0;
        }
    } 
    // Try 24-hour format
    else if (sscanf(time_str, "%d:%d", &hour, &minute) == 2) {
        // Already in 24-hour format
    }
    else {
        fprintf(stderr, "Error: Invalid time format '%s'\n", time_str);
        return 0.0;
    }
    
    return hour + minute / 60.0;
}

// Convert hours since midnight to time string
void hours_to_time_str(double hours, char* buffer) {
    int total_minutes = (int)(hours * 60);
    int hour = total_minutes / 60;
    int minute = total_minutes % 60;
    
    // Convert to 12-hour format
    const char* period = (hour >= 12) ? "PM" : "AM";
    int hour_12 = hour % 12;
    if (hour_12 == 0) hour_12 = 12;
    
    sprintf(buffer, "%d:%02d %s", hour_12, minute, period);
}

// Get cost per km for transport type
double get_cost_per_km(TransportType type) {
    switch (type) {
        case TRANSPORT_CAR: return CAR_COST_PER_KM;
        case TRANSPORT_METRO: return METRO_COST_PER_KM;
        case TRANSPORT_BIKOLPO_BUS: return BIKOLPO_BUS_COST_PER_KM;
        case TRANSPORT_UTTARA_BUS: return UTTARA_BUS_COST_PER_KM;
        case TRANSPORT_WALK: return 0.0;
        default: return 0.0;
    }
}

// Get transport type name
const char* get_transport_name(TransportType type) {
    switch (type) {
        case TRANSPORT_CAR: return "Car";
        case TRANSPORT_METRO: return "Metro";
        case TRANSPORT_BIKOLPO_BUS: return "Bikolpo Bus";
        case TRANSPORT_UTTARA_BUS: return "Uttara Bus";
        case TRANSPORT_WALK: return "Walk";
        default: return "Unknown";
    }
}

// Schedule functions
double get_next_departure(Schedule* schedule, double current_time) {
    // Normalize to 0-24 range
    while (current_time >= 24.0) current_time -= 24.0;
    while (current_time < 0.0) current_time += 24.0;
    
    // If before service starts, return start time
    if (current_time < schedule->start_hour) {
        return schedule->start_hour;
    }
    
    // If after service ends, no more departures
    if (current_time > schedule->end_hour) {
        return -1.0;  // No service
    }
    
    // Car is always available
    if (schedule->transport == TRANSPORT_CAR) {
        return current_time;
    }
    
    // Find next departure
    double time_since_start = (current_time - schedule->start_hour) * 60;  // minutes
    int intervals_passed = (int)(time_since_start / schedule->interval_minutes);
    double next_departure = schedule->start_hour + 
                           (intervals_passed + 1) * schedule->interval_minutes / 60.0;
    
    if (next_departure > schedule->end_hour) {
        return -1.0;  // No more service
    }
    
    return next_departure;
}

double get_wait_time(Schedule* schedule, double arrival_time) {
    double next_dep = get_next_departure(schedule, arrival_time);
    if (next_dep < 0) {
        return DBL_MAX;  // No service available
    }
    
    double wait = next_dep - arrival_time;
    if (wait < 0) wait = 0;
    
    return wait;
}

Schedule* find_schedule(Schedule* schedules, int num_schedules, TransportType type) {
    for (int i = 0; i < num_schedules; i++) {
        if (schedules[i].transport == type) {
            return &schedules[i];
        }
    }
    return NULL;
}

// Initialize solution
void init_solution(Solution* sol) {
    sol->num_segments = 0;
    sol->total_distance = 0.0;
    sol->total_cost = 0.0;
    sol->total_time = 0.0;
    sol->feasible = true;
}
