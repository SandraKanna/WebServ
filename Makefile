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

# Definition des variables principales

NAME			= webserv
PRINT_PREFIX    = \033[1m\033[38;5;240m[\033[0m\033[38;5;250m\
                   	$(NAME)\033[1m\033[38;5;240m] \033[38;5;105m~\033[0m
CC 				= @c++
CFLAGS 			= -Werror -Wall -Wextra -std=c++98
SRC_DIR			= srces/
OBJ_DIR			= .objs/
SRCES			= $(shell find $(SRC_DIR) -name "*.cpp")
OBJS			= $(patsubst $(SRC_DIR)%.cpp, $(OBJ_DIR)%.o, $(SRCES))
CONF_FILE		= ./conf/server.conf

# Variables pour Docker
NGINX_IMAGE = nginx_testsite
NGINX_CONTAINER = nginx_site
FILES_PATH = ./siteWeb
NGINX_PATH = ./tests
NGINX_PORT = 4242

# Variables pour la barre de progression
NUM_FILES		=	$(words $(SRCES))
BAR_LENGTH		=	$(shell echo "$$(($(NUM_FILES)*1))")

# Cibles principales
all: $(NAME)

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

# Gestion du serveur Http en C++
run_http: all
	@echo "$(PRINT_PREFIX)\033[0;38;5;226m Starting HTTP server...\033[0m\n"
	@./$(NAME) $(CONF_FILE)

clean_http:
	@echo "$(PRINT_PREFIX)\033[0;38;5;226m Stopping HTTP server...\033[0m\n"
	@if pgrep $(NAME) > /dev/null 2>&1; then \
		echo "$(PRINT_PREFIX)\033[0;32m Found running process $(NAME). Stopping it... \033[0;37m"; \
		pkill $(NAME); \
	else \
		echo "$(PRINT_PREFIX)\033[0;38;5;226m No running process $(NAME) found. Skipping stop step...\033[0m"; \
	fi
	@rm -rf $(OBJ_DIR) $(NAME)
	@echo "$(PRINT_PREFIX)\033[0;32m Done \033[0;37m\n"

# Gestion des conteneur Nginx pour debug/test
build_nginx:
	@echo "$(PRINT_PREFIX)\033[0;38;5;226m Creating archive siteWeb.tar.gz...\033[0m"
	@tar -czf ./tests/siteWeb.tar.gz -C ./siteWeb . && \
	echo "$(PRINT_PREFIX)\033[0;32m Archive created successfully! \033[0;37m" || \
	echo "$(PRINT_PREFIX)\033[0;31m Failed to create archive. \033[0;37m"
	@echo "$(PRINT_PREFIX)\033[0;38;5;226m Building Nginx container...\033[0m"
	@docker build -t $(NGINX_IMAGE) $(NGINX_PATH)

run_nginx:
	@if [ "$(shell docker ps -q -f name=$(NGINX_CONTAINER))" ]; then \
		echo "$(PRINT_PREFIX)\033[0;32m Container already running\033[0m\n"; \
		docker stop $(NGINX_CONTAINER); \
		docker rm $(NGINX_CONTAINER); \
	fi
	@docker run -d -p $(NGINX_PORT):$(NGINX_PORT) --name $(NGINX_CONTAINER) $(NGINX_IMAGE)

stop_nginx:
	@if [ "$(shell docker ps -q -f name=$(NGINX_CONTAINER))" ]; then \
		echo "$(PRINT_PREFIX)\033[0;32m Stop the container $(NGINX_CONTAINER)...\033[0m\n"; \
		docker stop $(NGINX_CONTAINER); \
	else \
		echo "$(PRINT_PREFIX)\033[0;32m No container running\033[0m\n"; \
	fi

clean_nginx: stop_nginx
	@echo "$(PRINT_PREFIX)\033[0;38;5;226m Stopping and removing nginx container...\033[0m"
	@if docker ps -a -q --filter "name=$(NGINX_CONTAINER)" | grep -q .; then \
		docker stop $(NGINX_CONTAINER) && docker rm $(NGINX_CONTAINER); \
	else \
		echo "$(PRINT_PREFIX)\033[0;31m No container named $(NGINX_CONTAINER) found. \033[0;37m"; \
	fi
	@echo "$(PRINT_PREFIX)\033[0;38;5;226m Removing nginx image...\033[0m"
	@if docker images -q $(NGINX_IMAGE) | grep -q .; then \
		docker rmi $(NGINX_IMAGE) --force; \
	else \
		echo "$(PRINT_PREFIX)\033[0;31m No image named $(NGINX_IMAGE) found. \033[0;37m"; \
	fi
	@echo "$(PRINT_PREFIX)\033[0;32m Nginx cleanup completed successfully! \033[0;37m"

# Nettoyage général
clean: clean_http clean_nginx
	@echo "$(PRINT_PREFIX)\033[0;32m Global cleanup done. \033[0;37m\n"

fclean: clean
	@echo "$(PRINT_PREFIX)\033[0;38;5;226m Full cleanup (HTTP server & Docker).\033[0m\n"

re: fclean all

# Validation et Outils
logs_nginx:
	docker logs $(NGINX_CONTAINER)

attach_nginx:
	docker exec -it $(NGINX_CONTAINER) /bin/bash

validate_nginx:
	curl -I http://localhost:$(NGINX_PORT)

# Help message
help:
	@echo "Commandes disponibles :"
	@echo "  make all               - Compile le serveur HTTP en C++"
	@echo "  make debug             - Compile le serveur HHTP avec les flags fsanitize"
	@echo "  make run_http          - Lance le serveur HTTP C++"
	@echo "  make clean_http        - Nettoie les fichiers du serveur HTTP"
	@echo "  make build_nginx       - Construit le conteneur Nginx"
	@echo "  make run_nginx         - Lance le conteneur Nginx"
	@echo "  make stop_nginx        - Arrête le conteneur Nginx"
	@echo "  make clean_nginx       - Supprime le conteneur et l'image Nginx"
	@echo "  make clean             - Nettoie tout (HTTP et Nginx)"
	@echo "  make logs_nginx        - Affiche les logs du conteneur Nginx"
	@echo "  make attach_nginx      - Ouvre une session interactive dans le conteneur Nginx"
	@echo "  make validate_nginx    - Teste si le conteneur Nginx répond sur le port $(NGINX_PORT)"

# Phony
.PHONY: all debug run_http clean_http build_nginx run_nginx stop_nginx clean_nginx clean fclean re logs_nginx attach_nginx validate_nginx help
