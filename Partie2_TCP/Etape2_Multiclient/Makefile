# Makefile pour Système Multiclient
CC = gcc
CFLAGS = -Wall -g

# Exécutables
CLIENT = monClientMulticlient
SERVEUR = monServeurMulticlient

all: $(CLIENT) $(SERVEUR)
	@echo "Compilation système multiclient terminée!"
	@echo ""
	@echo "Utilisation:"
	@echo "  Serveur: ./$(SERVEUR) <adresse> <port>"
	@echo "  Client:  ./$(CLIENT)"

# Compilation
$(CLIENT): client_principal.c utilitaires.c config_systeme.h
	$(CC) $(CFLAGS) -o $(CLIENT) client_principal.c utilitaires.c

$(SERVEUR): serveur_principal.c utilitaires.c config_systeme.h
	$(CC) $(CFLAGS) -o $(SERVEUR) serveur_principal.c utilitaires.c

client: $(CLIENT)
serveur: $(SERVEUR)

# Lancement
lancer-serveur: $(SERVEUR)
	@if [ -z "$(ADDR)" ] || [ -z "$(PORT)" ]; then \
		echo "Usage: make lancer-serveur ADDR=127.0.0.1 PORT=8080"; \
		exit 1; \
	fi
	@echo "Lancement serveur sur $(ADDR):$(PORT)..."
	./$(SERVEUR) $(ADDR) $(PORT)

lancer-client: $(CLIENT)
	@echo "Lancement client..."
	./$(CLIENT)

# Nettoyage
nettoyer:
	rm -f $(CLIENT) $(SERVEUR) infos_serveur_systeme.txt utilisateurs.txt
	@echo "Fichiers nettoyés"

.PHONY: all nettoyer client serveur lancer-serveur lancer-client