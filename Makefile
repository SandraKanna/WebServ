# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    Makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: pdeson <pdeson@student.42mulhouse.fr>      +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2024/12/03 10:09:31 by pdeson            #+#    #+#              #
#    Updated: 2025/01/24 09:24:36 by pdeson           ###   ########.fr        #
#                                                                              #
# **************************************************************************** #

# Definition des variables

NAME		= webserv
PRINT_PREFIX    =	\033[1m\033[38;5;240m[\033[0m\033[38;5;250m\
                   		 $(NAME)\033[1m\033[38;5;240m] \033[38;5;105m~\033[0m
CC 				= @c++
CFLAGS 			= -Werror -Wall -Wextra -std=c++98
SRC_DIR			= srces/
OBJ_DIR			= .objs/

# Recherche de tous les fichiers .c dans les sous-répertoires de srces/
SRCES			= $(shell find $(SRC_DIR) -name "*.cpp")
# Remplacement des extensions .c par .o et déplacement dans le répertoire OBJ_DIR
OBJS			= $(patsubst $(SRC_DIR)%.cpp, $(OBJ_DIR)%.o, $(SRCES))

NUM_FILES		=	$(words $(SRCES))
BAR_LENGTH		=	$(shell echo "$$(($(NUM_FILES)*1))")


all: $(NAME)

# Création des sous-répertoires nécessaires dans OBJ_DIR
$(OBJ_DIR)%.o: $(SRC_DIR)%.cpp
	@mkdir -p $(dir $@)
	$(CC) -c $< -o $@ $(CFLAGS)

$(NAME): $(OBJS)
	@printf "$(PRINT_PREFIX)\033[0;38;5;226m Compiling \033[0m["
	@for i in $(shell seq 1 $(BAR_LENGTH)); do \
		sleep 0.01; \
		printf "\033[38;5;40m▲▼"; \
	done
	@printf "\033[38;5;40m] \033[0m\n"
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME)
	@echo "$(PRINT_PREFIX)\033[0;32m Done \033[0;37m\n"

debug: CFLAGS += -g3 -fsanitize=address
debug: re

clean:
	@echo "$(PRINT_PREFIX)\033[0;38;5;226m Cleaning \033[0m\n"
	@rm -rf $(OBJS) $(OBJ_DIR)
	@echo "$(PRINT_PREFIX)\033[0;32m Done \033[0;37m\n"

fclean: clean
	@rm -rf $(NAME) $(OBJ_DIR)	

re: fclean all

run: all clean
	@./$(NAME)

#
# Phony
.PHONY: all debug run clean fclean re