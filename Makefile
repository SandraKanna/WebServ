# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    Makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: pdeson <pdeson@student.42mulhouse.fr>      +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2024/12/03 10:09:31 by pdeson            #+#    #+#              #
#    Updated: 2025/02/17 09:20:17 by pdeson           ###   ########.fr        #
#                                                                              #
# **************************************************************************** #

# Styles
BOLD        = \033[1m
RESET       = \033[0m
UNDER		= \033[4m

# Couleurs principales
GREY_DARK   = \033[38;5;240m
GREY_LIGHT  = \033[38;5;250m
PURPLE      = \033[38;5;105m
YELLOW      = \033[38;5;226m
GREEN       = \033[0;32m
RED         = \033[0;31m
WHITE       = \033[0;37m
BLUE		= \033[0;36m

# Couleurs de progression
PROG_BAR    = \033[38;5;40m

# Definition des variables principales
NAME			= webserv
PRINT_PREFIX = $(BOLD)$(GREY_DARK)[ $(RESET)$(GREY_LIGHT)$(NAME)\
	$(BOLD)$(GREY_DARK)] $(PURPLE)~$(RESET)

CC 				= @c++
CFLAGS 			= -Werror -Wall -Wextra -std=c++98 -Iheaders
LDFLAGS			= -lz -lssl -lcrypto
SRC_DIR			= srces/
OBJ_DIR			= .objs/
SRCES			= $(shell find $(SRC_DIR) -name "*.cpp")
OBJS			= $(patsubst $(SRC_DIR)%.cpp, $(OBJ_DIR)%.o, $(SRCES))
CONF_FILE		= ./conf/server.conf
SSL_CERTIFICATE	= ./conf/server.crt
SSL_KEY			= ./conf/server.key

# Variables pour Docker
NGINX_IMAGE = nginx_testsite
NGINX_CONTAINER = nginx_site
FILES_PATH = ./siteWeb
NGINX_PATH = ./tests
NGINX_PORT = 1313

# Variables pour la barre de progression
NUM_FILES		=	$(words $(SRCES))
BAR_LENGTH		=	$(shell echo "$$(($(NUM_FILES)*1))")

# Cibles principales
all: create_ssl $(NAME)

# Règle pour créer les fichiers SSL s'ils n'existent pas déjà
create_ssl:
	@if [ -f $(SSL_CERTIFICATE) ] && [ -f $(SSL_KEY) ]; then \
		echo "$(PRINT_PREFIX)$(YELLOW) SSL certificate already exists.$(WHITE)"; \
	else \
		openssl req -x509 -nodes -keyout $(SSL_KEY) -out $(SSL_CERTIFICATE) -subj "/C=FR/ST=France/L=Mulhouse/O=42/OU=Mulhouse/CN=DreamTeam" > /dev/null 2>&1; \
		echo "$(PRINT_PREFIX)$(GREEN) SSL certificate created successfully!$(WHITE)"; \
	fi

# Improved: moved out of 'all' — modifying /etc/hosts must be opt-in, not a silent side-effect of make
hosts:
	@echo "$(PRINT_PREFIX)$(YELLOW) Warning: this will modify /etc/hosts and requires sudo privileges.$(WHITE)"
	@if [ -f /etc/hosts ] && grep -q "dreamteam.42.fr"  /etc/hosts; then \
		echo "$(PRINT_PREFIX)$(YELLOW) Hostname already exists.$(WHITE)"; \
	else \
		echo "127.0.0.1 dreamteam.42.fr" | tee -a /etc/hosts > /dev/null; \
		echo "$(PRINT_PREFIX)$(GREEN) Hostname created successfully!$(WHITE)"; \
	fi

$(OBJ_DIR)%.o: $(SRC_DIR)%.cpp
	@mkdir -p $(dir $@)
	$(CC) -c $< -o $@ $(CFLAGS)

$(NAME): $(OBJS)
	@printf "$(PRINT_PREFIX)$(YELLOW) Compiling [$(RESET)"
	@for i in $(shell seq 1 $(BAR_LENGTH)); do \
		sleep 0.01; \
		printf "$(PROG_BAR)▲▼"; \
	done
	@printf "$(YELLOW)]$(RESET)\n"
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME) $(LDFLAGS)
	@echo "$(PRINT_PREFIX)$(GREEN) Done.$(WHITE)\n"

debug: CFLAGS += -g3 -fsanitize=address
debug: re


# Gestion du serveur Http en C++
run_http: all
	@echo "$(PRINT_PREFIX)$(YELLOW) Starting HTTP server...$(RESET)\n"
	@./$(NAME) $(CONF_FILE)

clean_http:
	@echo "$(PRINT_PREFIX)$(YELLOW) Stopping HTTP server...$(RESET)\n"
	@if pgrep $(NAME) > /dev/null 2>&1; then \
		echo "$(PRINT_PREFIX)$(YELLOW) Found running process $(NAME). Stopping it...$(RESET)"; \
		pkill $(NAME); \
	else \
		echo "$(PRINT_PREFIX)$(RED) No running process $(NAME) found. Skipping stop step...$(WHITE)"; \
	fi
	@rm -rf $(OBJ_DIR) $(NAME)
	@echo "$(PRINT_PREFIX)$(GREEN) Done$(WHITE)\n"

# Gestion des conteneur Nginx pour debug/test
build_nginx:
	@echo "$(PRINT_PREFIX)$(YELLOW) Creating archive siteWeb.tar.gz...$(RESET)"
	@tar -czf ./tests/siteWeb.tar.gz -C ./siteWebCss . && \
	echo "$(PRINT_PREFIX)$(GREEN) Archive created successfully!$(WHITE)" || \
	echo "$(PRINT_PREFIX)$(RED) Failed to create archive.$(WHITE)"
	@echo "$(PRINT_PREFIX)$(YELLOW) Building Nginx container...$(RESET)"
	@docker build -t $(NGINX_IMAGE) $(NGINX_PATH)

run_nginx:
	@if [ "$(shell docker ps -q -f name=$(NGINX_CONTAINER))" ]; then \
		echo "$(PRINT_PREFIX)$(YELLOW) Container already running$(RESET)\n"; \
		docker stop $(NGINX_CONTAINER); \
		docker rm $(NGINX_CONTAINER); \
	fi
	@docker run -d -p $(NGINX_PORT):$(NGINX_PORT) --name $(NGINX_CONTAINER) $(NGINX_IMAGE)

stop_nginx:
	@if [ "$(shell docker ps -q -f name=$(NGINX_CONTAINER))" ]; then \
		echo "$(PRINT_PREFIX)$(YELLOW) Stop the container $(NGINX_CONTAINER)...$(RESET)\n"; \
		docker stop $(NGINX_CONTAINER); \
	else \
		echo "$(PRINT_PREFIX)$(RED) No container running$(WHITE)\n"; \
	fi

clean_nginx: stop_nginx
	@echo "$(PRINT_PREFIX)$(YELLOW) Stopping and removing nginx container...$(RESET)"
	@if docker ps -a -q --filter "name=$(NGINX_CONTAINER)" | grep -q .; then \
		docker stop $(NGINX_CONTAINER) && docker rm $(NGINX_CONTAINER); \
	else \
		echo "$(PRINT_PREFIX)$(RED) No container named $(NGINX_CONTAINER) found.$(WHITE)"; \
	fi
	@echo "$(PRINT_PREFIX)$(YELLOW) Removing nginx image...$(RESET)"
	@if docker images -q $(NGINX_IMAGE) | grep -q .; then \
		docker rmi $(NGINX_IMAGE) --force; \
	else \
		echo "$(PRINT_PREFIX)$(RED) No image named $(NGINX_IMAGE) found.$(WHITE)"; \
	fi
	@echo "$(PRINT_PREFIX)$(GREEN) Nginx cleanup completed successfully!$(WHITE)"

# Nettoyage général
clean: clean_http
	@echo "$(PRINT_PREFIX)$(GREEN) Cleanup of the HTTP-server done.$(WHITE)\n"

fclean: clean_http clean_nginx
	@echo "$(PRINT_PREFIX)$(GREEN) Full cleanup (HTTP-server & Docker).$(WHITE)\n"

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
	@echo "$(BLUE)$(UNDER)Commandes disponibles :$(RESET)"
	@echo "  make all           : Compile le serveur HTTP en C++"
	@echo "  make debug         : Compile le serveur HHTP avec les flags fsanitize"
	@echo "  make run_http      : Lance le serveur HTTP C++"
	@echo "  make clean_http    : Nettoie les fichiers du serveur HTTP"
	@echo "  make build_nginx   : Construit le conteneur Nginx"
	@echo "  make run_nginx     : Lance le conteneur Nginx"
	@echo "  make stop_nginx    : Arrête le conteneur Nginx"
	@echo "  make clean_nginx   : Supprime le conteneur et l'image Nginx"
	@echo "  make clean         : Nettoie le server-HTTP"
	@echo "  make fclean        : Nettoie tout (HTTP et Nginx)"
	@echo "  make logs_nginx    : Affiche les logs du conteneur Nginx"
	@echo "  make attach_nginx  : Ouvre une session interactive dans le conteneur Nginx"
	@echo "  make validate_nginx: Teste si le conteneur Nginx répond sur le port $(UNDER)$(NGINX_PORT)$(RESET)"

# Phony
.PHONY: all debug run_http clean_http build_nginx run_nginx stop_nginx clean_nginx clean fclean re logs_nginx attach_nginx validate_nginx help
