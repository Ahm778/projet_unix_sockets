# Makefile pour UDP
CC = gcc
CFLAGS = -Wall -Wextra -g

# Noms des exécutables
CLIENT_UDP = monClientUDP
SERVEUR_UDP = monServeurUDP

# Port par défaut
PORT_DEFAUT = 9090

all: $(CLIENT_UDP) $(SERVEUR_UDP)
	@echo "Compilation UDP terminée!"
	@echo ""
	@echo "Utilisation:"
	@echo "  Serveur: ./$(SERVEUR_UDP) <adresse> <port>"
	@echo "  Client:  ./$(CLIENT_UDP)"
	@echo ""
	@echo "Commandes rapides:"
	@echo "  make lancer-serveur ADDR=127.0.0.1 PORT=9090"
	@echo "  make lancer-client"

$(CLIENT_UDP): clientUDP.c config.h
	$(CC) $(CFLAGS) -o $(CLIENT_UDP) clientUDP.c

$(SERVEUR_UDP): serveurUDP.c config.h
	$(CC) $(CFLAGS) -o $(SERVEUR_UDP) serveurUDP.c

client-udp: $(CLIENT_UDP)

serveur-udp: $(SERVEUR_UDP)

# Arrêter le serveur
arreter-serveur:
	@echo "Arrêt du serveur UDP..."
	@pkill -f "$(SERVEUR_UDP)" 2>/dev/null || true
	@rm -f infos_serveur.txt
	@echo "Serveur arrêté."

lancer-serveur: $(SERVEUR_UDP) arreter-serveur
	@if [ -z "$(ADDR)" ] || [ -z "$(PORT)" ]; then \
		echo "Usage: make lancer-serveur ADDR=127.0.0.1 PORT=9090"; \
		echo "  Exemple: make lancer-serveur ADDR=127.0.0.1 PORT=5000"; \
		exit 1; \
	fi
	@echo "Lancement serveur sur $(ADDR):$(PORT)..."
	./$(SERVEUR_UDP) $(ADDR) $(PORT)

lancer-client: $(CLIENT_UDP)
	@echo "Lancement client..."
	./$(CLIENT_UDP)

nettoyer: arreter-serveur
	@echo "Nettoyage..."
	rm -f $(CLIENT_UDP) $(SERVEUR_UDP) infos_serveur.txt
	@echo "Fichiers nettoyés"

aide:
	@echo "Commandes disponibles:"
	@echo "  make all             - Compile client et serveur"
	@echo "  make client-udp      - Compile seulement le client"
	@echo "  make serveur-udp     - Compile seulement le serveur"
	@echo "  make lancer-serveur  - Lance le serveur"
	@echo "  make lancer-client   - Lance le client"
	@echo "  make arreter-serveur - Arrête le serveur"
	@echo "  make nettoyer        - Nettoie tout"
	@echo ""
	@echo "Exemples:"
	@echo "  make lancer-serveur ADDR=127.0.0.1 PORT=9090"
	@echo "  make nettoyer"

.PHONY: all nettoyer client-udp serveur-udp lancer-serveur lancer-client arreter-serveur aide