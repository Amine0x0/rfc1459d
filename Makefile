NAME = server

PROGRAM = c++
PROGRAMFLAGS = -Wall -Wextra -Werror -std=c++98 -g3

SRCS = src/main.cpp src/Server.cpp src/tooling.cpp src/Session.cpp
OBJS = $(SRCS:.cpp=.o)

all: $(NAME)

$(NAME): $(OBJS)
	$(PROGRAM) $(PROGRAMFLAGS) $(OBJS) -o $(NAME)

%.o: %.cpp ./includes/Server.hpp
	$(PROGRAM) $(PROGRAMFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re
