# Makefile pour TCP Moniteur
CC = gcc
CFLAGS = -Wall -Wextra -g

CLIENT_TCP = monClientTCP
SERVEUR_TCP = monServeurTCP

all: $(CLIENT_TCP) $(SERVEUR_TCP)
	@echo "Compilation TCP terminée!"
	@echo ""
	@echo "Utilisation:"
	@echo "  Serveur: ./$(SERVEUR_TCP) <adresse> <port>"
	@echo "  Client:  ./$(CLIENT_TCP)"

$(CLIENT_TCP): client_tcp.c config_tcp.h
	$(CC) $(CFLAGS) -o $(CLIENT_TCP) client_tcp.c

$(SERVEUR_TCP): serveur_tcp.c config_tcp.h
	$(CC) $(CFLAGS) -o $(SERVEUR_TCP) serveur_tcp.c

client: $(CLIENT_TCP)
serveur: $(SERVEUR_TCP)

# Lancer serveur
lancer-serveur: $(SERVEUR_TCP)
	@if [ -z "$(ADDR)" ] || [ -z "$(PORT)" ]; then \
		echo "Usage: make lancer-serveur ADDR=127.0.0.1 PORT=8080"; \
		exit 1; \
	fi
	@echo "Lancement serveur sur $(ADDR):$(PORT)..."
	./$(SERVEUR_TCP) $(ADDR) $(PORT)

# Lancer client
lancer-client: $(CLIENT_TCP)
	@echo "Lancement client..."
	./$(CLIENT_TCP)

# Nettoyage
nettoyer:
	rm -f $(CLIENT_TCP) $(SERVEUR_TCP) infos_serveur_tcp.txt
	@echo "Fichiers nettoyés"

.PHONY: all nettoyer client serveur lancer-serveur lancer-client