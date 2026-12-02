-include config.mk

BUILD_DIR ?= build
# Compiler settings
CC ?= gcc
CFLAGS ?= -O2 -Wall -Iinclude
LDLIBS += -pthread -lm

# Target application
TARGET_NAME := motion_logger
TARGET := $(BUILD_DIR)/$(TARGET_NAME)
SRCS := main.c src/init_buffer.c src/sensor_config.c \
        src/acquisition_main.c src/acquisition_gps.c src/gps.c src/iio_parser.c \
        src/logger.c src/queue.c src/filter.c src/app.c src/supervisor.c
OBJS := $(addprefix $(BUILD_DIR)/,$(SRCS:.c=.o))

.PHONY: all clean deploy
all: $(TARGET)

$(TARGET): $(OBJS) 
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(BUILD_DIR)/%.o: %.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o  $@ $<

clean:
	rm -rf $(BUILD_DIR) $(TARGET)

deploy: $(TARGET)
	cat $(TARGET) | ssh $(DEPLOY_USER)@$(DEPLOY_HOST) "cat > $(DEPLOY_PATH)"
