NAME = codexion

CC = cc
CFLAGS = -Wall -Wextra -Werror -pthread -g3 -I includes

OBJ_DIR = obj

SRCS = 	src/main.c src/parser.c src/utils.c src/hub.c \
		src/coder.c src/monitor.c src/queue.c
OBJS = $(SRCS:src/%.c=$(OBJ_DIR)/%.o)

all: $(NAME)

$(OBJ_DIR)/%.o: src/%.c
	mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -rf $(OBJ_DIR)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re
