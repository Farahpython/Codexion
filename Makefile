
NAME = codexion

CC = cc
CFLAGS = -Wall -Wextra -Werror -pthread
INCLUDES = -I.

SRC = main.c \
	src/arguments_validator_and_parser.c \
	src/central_controller.c \
	src/coder_thread_operations.c \
	src/dongle_release.c \
	src/free.c \
	src/init.c \
	src/int_validation_helpers.c \
	src/operations.c \
	src/performance_cycle.c \
	src/policies.c \
	src/request_selection.c \
	src/scheduler_operations.c \
	src/simulation_monitoring.c \
	src/simulation_start.c \
	src/time_calculations.c

OBJ = $(SRC:.c=.o)

all: $(NAME)

$(NAME): $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $(NAME)

%.o: %.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -f $(OBJ)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re

