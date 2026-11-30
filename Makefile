NAME   = codexion
SRC    = src/init.c src/parser.c src/run.c src/monitor_routine.c src/utils.c main.c \
		 src/coder_routine.c src/actions.c src/manager_routine.c src/time.c \
		 src/wait_dongles.c src/priority_queue.c src/priority_queue_utils.c \
		 src/wait_dongles_utils.c
OBJ    = $(SRC:.c=.o)
CFLAGS = -Wall -Wextra -Werror -pthread -g -I include
CC     = cc
DEFAULT_VALUE_FOR_TEST = 5 3000 200 200 200 10 800 "fifo"
VALGRIND = valgrind --tool=helgrind

all: $(NAME)

$(NAME): $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -pthread -o $(NAME)

$(OBJ): include/codexion.h

run:
	./$(NAME) $(DEFAULT_VALUE_FOR_TEST)

run_val:
	$(VALGRIND) ./$(NAME) $(DEFAULT_VALUE_FOR_TEST)

clean:
	rm -f $(OBJ)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re