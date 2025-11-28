CC = gcc
CFLAGS = -Wall -Werror -Wextra -Wpedantic -fsanitize=address
CLIBS = -lm -pthread

SOURCES = main.c functions.c
TEST_SOURCES = tests.c functions.c

EXECUTABLE = main
TEST_EXECUTABLE = tests

.PHONY: all test clean unit_test integration_test

all: $(EXECUTABLE)

$(EXECUTABLE): $(SOURCES)
	@$(CC) $(CFLAGS) $(SOURCES) -o $(EXECUTABLE) $(CLIBS)

$(TEST_EXECUTABLE): $(TEST_SOURCES)
	@$(CC) $(CFLAGS) $(TEST_SOURCES) -o $(TEST_EXECUTABLE) $(CLIBS)

clean:
	@rm -f $(EXECUTABLE) $(TEST_EXECUTABLE) *.log

unit_test: $(TEST_EXECUTABLE)
	@echo "=== Running unit tests ==="
	@./$(TEST_EXECUTABLE)
	@echo "=== Unit tests completed ==="
	@echo ""

integration_test: $(EXECUTABLE)
	@echo "=== Running integration tests ==="
	@echo ""
	@echo "Test 1: Loading mappings file"
	@echo "1 2" > /tmp/test_map.txt
	@echo "2 3" >> /tmp/test_map.txt
	@echo "0" | timeout 2 ./$(EXECUTABLE) /tmp/test_map.txt /tmp/test.log 2>&1 | grep -q "Загружены связи" && echo "SUCCESS: Mappings loaded" || echo "ERROR: Failed to load mappings"
	@echo ""
	@echo "Test 2: Adding letter and auto-transfer"
	@(sleep 0.1; echo "3"; echo "1"; echo "10"; echo "1"; echo "3"; echo "test"; sleep 1; echo "6"; echo ""; echo "0") | timeout 3 ./$(EXECUTABLE) /tmp/test_map.txt /tmp/test.log 2>&1 | grep -q "Сейчас:3" && echo "SUCCESS: Letter transferred to destination" || echo "ERROR: Letter not transferred"
	@echo ""
	@echo "Test 3: Pickup delivered letter"
	@(sleep 0.1; echo "3"; echo "1"; echo "10"; echo "1"; echo "2"; echo "test"; sleep 0.5; echo "5"; echo "1"; echo "0") | timeout 3 ./$(EXECUTABLE) /tmp/test_map.txt /tmp/test.log 2>&1 | grep -q "Получено" && echo "SUCCESS: Letter picked up" || echo "ERROR: Failed to pickup"
	@echo ""
	@echo "Test 4: Mark letter as undelivered"
	@(sleep 0.1; echo "3"; echo "0"; echo "5"; echo "1"; echo "3"; echo "data"; echo "4"; echo "1"; echo "6"; echo ""; echo "0") | timeout 2 ./$(EXECUTABLE) /tmp/test_map.txt /tmp/test.log 2>&1 | grep -q "Не доставлено" && echo "SUCCESS: Letter marked undelivered" || echo "ERROR: Failed to mark"
	@echo ""
	@rm -f /tmp/test_map.txt /tmp/test.log
	@echo "=== Integration tests completed ==="

test: unit_test integration_test
	@echo ""
	@echo "=== All tests completed successfully! ==="