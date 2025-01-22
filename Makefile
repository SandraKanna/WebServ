# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    Makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: pdeson <pdeson@student.42mulhouse.fr>      +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2024/12/03 10:09:31 by pdeson            #+#    #+#              #
#    Updated: 2025/01/21 08:29:38 by pdeson           ###   ########.fr        #
#                                                                              #
# **************************************************************************** #

# Definition des variables

NAME		= webserv
SRCS		= .
COMPOSE		= $(SRCS)/docker-compose.yml
# HOST_URL	= pdeson.42.fr


all: $(NAME)

$(NAME): up

up:
	# @sudo hostsed add 127.0.0.1 $(HOST_URL) > $(HIDE) && echo " $(HOST_ADD)"
	@docker compose -p $(NAME) -f $(COMPOSE) up --build || (echo " $(FAIL)" && exit 1)
	@echo " $(UP)"

down:
	@docker compose -p $(NAME) down
	@echo " $(DOWN)"

clean:
	@docker compose -f $(COMPOSE) down -v
	@docker rm -f webserv > $(HIDE) && echo " $(WS_CLN)"

fclean:
	@docker image rm -f $(NAME)-server > $(HIDE) && echo " $(WS_FLN)"
	# @sudo hostsed rm 127.0.0.1 $(HOST_URL) > $(HIDE) && echo " $(HOST_RM)"

prepare:
	@echo "\nPrepare to start with a clean environment..."
	@echo "\nStop containers"
	@docker stop $$(docker ps -qa)

	@echo "\nRemove containers"
	@docker rm $$(docker ps -qa)

	@echo "\nRemove images"
	@docker rmi -f $$(docker images -qa)
	echo ""

re: fclean all

# Custom Values

HIDE		= /dev/null 2>&1

RED			= \033[0;31m
GREEN		= \033[0;32m
RESET		= \033[0m

MARK		= $(GREEN)✔$(RESET)
ADDED		= $(GREEN)Added$(RESET)
REMOVED		= $(GREEN)Removed$(RESET)
STARTED		= $(GREEN)Started$(RESET)
STOPPED		= $(GREEN)Stopped$(RESET)
CREATED		= $(GREEN)Created$(RESET)
EXECUTED	= $(GREEN)Executed$(RESET)

# Messages

UP			= $(MARK) $(NAME) $(EXECUTED)
DOWN		= $(MARK) $(NAME) $(STOPPED)
FAIL		= $(RED)✔$(RESET) $(NAME) $(RED)Failed$(RESET)

HOST_ADD	= $(MARK) Host $(HOST_URL) $(ADDED)
HOST_RM		= $(MARK) Host $(HOST_URL) $(REMOVED)

WS_CLN		= $(MARK) Container webserv $(REMOVED)

WS_FLN		= $(MARK) Image $(NAME)-server $(REMOVED)

# Phony
.PHONY: all up down clean fclean prepare re