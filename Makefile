NAME = codexion
CC = cc
CFLAGS = -Wall -Wextra -Werror

SRCS = coders/main.c \
		coders/utils.c \
		coders/parse.c \
		coders/init.c \
		coders/clean.c \
		coders/coder.c \
		coders/coder_time.c \
		coders/coder_state.c \
		coders/coder_acquire.c \
		coders/scheduler.c \
		coders/scheduler_heap.c \
		coders/scheduler_request.c \
		coders/monitor.c \
		coders/monitor_check.c \
		coders/log.c

OBJS = $(SRCS:.c=.o)

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -pthread -o $@
# 	$(CC) $(CFLAGS) $(OBJS) -pthread -o $(NAME)

clean:
	rm -f $(OBJS) *.swp *.gch a.out

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re