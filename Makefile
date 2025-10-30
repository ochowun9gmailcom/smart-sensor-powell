CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -pedantic -g
LDFLAGS =

SRC_DIR = src
OBJ_DIR = obj
BIN_DIR = bin

TARGET = $(BIN_DIR)/sensor_node

SOURCES = main.c $(SRC_DIR)/TCPConnection.c $(SRC_DIR)/SensorData.c
OBJECTS = $(OBJ_DIR)/main.o $(OBJ_DIR)/TCPConnection.o $(OBJ_DIR)/SensorData.o
HEADERS = $(SRC_DIR)/SensorData.h $(SRC_DIR)/TCPConnection.h

all: directories $(TARGET)

directories:
	@mkdir -p $(OBJ_DIR) $(BIN_DIR)

$(TARGET): $(OBJECTS)
	@echo "Linking..."
	$(CC) $(OBJECTS) -o $(TARGET) $(LDFLAGS)
	@echo "Build complete"

$(OBJ_DIR)/main.o: main.c $(HEADERS)
	$(CC) $(CFLAGS) -c main.c -o $(OBJ_DIR)/main.o -I$(SRC_DIR)

$(OBJ_DIR)/TCPConnection.o: $(SRC_DIR)/TCPConnection.c $(SRC_DIR)/TCPConnection.h $(SRC_DIR)/SensorData.h
	$(CC) $(CFLAGS) -c $(SRC_DIR)/TCPConnection.c -o $(OBJ_DIR)/TCPConnection.o -I$(SRC_DIR)

$(OBJ_DIR)/SensorData.o: $(SRC_DIR)/SensorData.c $(SRC_DIR)/SensorData.h
	$(CC) $(CFLAGS) -c $(SRC_DIR)/SensorData.c -o $(OBJ_DIR)/SensorData.o -I$(SRC_DIR)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(OBJ_DIR) $(BIN_DIR) *.log

.PHONY: all directories run clean
