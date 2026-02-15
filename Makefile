# Makefile for Dhaka Routing Optimization System
# C Implementation

CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=c99
LDFLAGS = -lm
TARGET = dhaka_routing
OBJS = main.o graph.o csv_parser.o priority_queue.o dijkstra.o utils.o output.o

# Default target
all: $(TARGET)

# Link object files
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS) $(LDFLAGS)
	@echo "Build complete! Executable: $(TARGET)"

# Compile source files
main.o: main.c dhaka_routing.h
	$(CC) $(CFLAGS) -c main.c

graph.o: graph.c dhaka_routing.h
	$(CC) $(CFLAGS) -c graph.c

csv_parser.o: csv_parser.c dhaka_routing.h
	$(CC) $(CFLAGS) -c csv_parser.c

priority_queue.o: priority_queue.c dhaka_routing.h
	$(CC) $(CFLAGS) -c priority_queue.c

dijkstra.o: dijkstra.c dhaka_routing.h
	$(CC) $(CFLAGS) -c dijkstra.c

utils.o: utils.c dhaka_routing.h
	$(CC) $(CFLAGS) -c utils.c

output.o: output.c dhaka_routing.h
	$(CC) $(CFLAGS) -c output.c

# Clean build files
clean:
	rm -f $(OBJS) $(TARGET) *.kml
	@echo "Clean complete!"

# Run tests
test: $(TARGET)
	@echo "Running Problem 1..."
	./$(TARGET) 1 23.8341,90.3638 23.5341,90.4638
	@echo ""
	@echo "Running Problem 2..."
	./$(TARGET) 2 23.8341,90.3638 23.5341,90.4638

# Help
help:
	@echo "Dhaka Routing Optimization System - Makefile"
	@echo ""
	@echo "Available targets:"
	@echo "  make          - Build the project"
	@echo "  make clean    - Remove build files"
	@echo "  make test     - Run test cases"
	@echo "  make help     - Show this help message"
	@echo ""
	@echo "Usage:"
	@echo "  ./dhaka_routing <problem> <source_lat,lon> <dest_lat,lon>"
	@echo ""
	@echo "Example:"
	@echo "  ./dhaka_routing 1 23.8341,90.3638 23.5341,90.4638"

.PHONY: all clean test help
