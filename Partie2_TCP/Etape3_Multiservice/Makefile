# Makefile pour Système Multiservice
CC = gcc
CFLAGS = -Wall -Wextra -g
LDFLAGS = 

ADDR ?= 127.0.0.1
PORT ?= 8080

# Ports des serveurs spécialisés
PORT_DATE = 8081
PORT_FICHIERS = 8082
PORT_CONTENU = 8083
PORT_STATS = 8084

# Tous les exécutables
TOUT = serveur_principal service_date service_fichiers service_contenu service_stats client_principal

.PHONY: tout nettoyer arreter executer aide statut

tout: $(TOUT)

# serveur_principal (serveur principal) 
serveur_principal: serveur_principal.c utilitaires.c gestion_pids.c config_systeme.h
	$(CC) $(CFLAGS) serveur_principal.c utilitaires.c gestion_pids.c -o serveur_principal $(LDFLAGS)

# Serveur spécialisé: Date
service_date: service_date.c utilitaires.c gestion_pids.c config_systeme.h
	$(CC) $(CFLAGS) service_date.c utilitaires.c gestion_pids.c -o service_date $(LDFLAGS)

# Serveur spécialisé: Fichiers
service_fichiers: service_fichiers.c utilitaires.c gestion_pids.c config_systeme.h
	$(CC) $(CFLAGS) service_fichiers.c utilitaires.c gestion_pids.c -o service_fichiers $(LDFLAGS)

# Serveur spécialisé: Contenu
service_contenu: service_contenu.c utilitaires.c gestion_pids.c config_systeme.h
	$(CC) $(CFLAGS) service_contenu.c utilitaires.c gestion_pids.c -o service_contenu $(LDFLAGS)

# Serveur spécialisé: Stats
service_stats: service_stats.c utilitaires.c gestion_pids.c config_systeme.h
	$(CC) $(CFLAGS) service_stats.c utilitaires.c gestion_pids.c -o service_stats $(LDFLAGS)

# client_principal (pas besoin de gestion_pids)
client_principal: client_principal.c utilitaires.c config_systeme.h
	$(CC) $(CFLAGS) client_principal.c utilitaires.c -o client_principal $(LDFLAGS)

# Cible pour arrêter les serveurs via le fichier PIDs
arreter:
	@if [ -f "pids_serveurs" ]; then \
		echo "Arrêt de tous les serveurs enregistrés..."; \
		while read pid; do \
			if kill $$pid 2>/dev/null; then \
				echo "✓ Signal envoyé au PID $$pid"; \
			else \
				echo "✗ Impossible d'arrêter le PID $$pid"; \
			fi; \
		done < pids_serveurs; \
		rm -f pids_serveurs; \
		echo "Tous les serveurs ont reçu le signal d'arrêt"; \
	else \
		echo "Aucun serveur enregistré (fichier pids_serveurs introuvable)"; \
	fi

# Nettoyage complet
nettoyer: arreter
	@echo "Suppression des fichiers exécutables et temporaires..."
	rm -f $(TOUT) *.o utilisateurs.txt infos_serveur_systeme.txt pids_serveurs pids_temp
	@echo "Nettoyage complet effectué"

# Lancer tous les serveurs en arrière-plan
executer: tout 
	@echo "Démarrage de l'écosystème multiservice..."
	@echo "Configuration:"
	@echo "  - Proxy principal: $(ADDR):$(PORT)"
	@echo "  - Service Date: port $(PORT_DATE)"
	@echo "  - Service Fichiers: port $(PORT_FICHIERS)"
	@echo "  - Service Contenu: port $(PORT_CONTENU)"
	@echo "  - Service Stats: port $(PORT_STATS)"
	@echo ""
	
	# Nettoyer l'ancien fichier PIDs
	@rm -f pids_serveurs
	
	@echo "=== Démarrage des serveurs spécialisés ==="
	@echo "Lancement service Date sur port $(PORT_DATE)..."
	@./service_date &
	@sleep 1
	
	@echo "Lancement service Fichiers sur port $(PORT_FICHIERS)..."
	@./service_fichiers &
	@sleep 1
	
	@echo "Lancement service Contenu sur port $(PORT_CONTENU)..."
	@./service_contenu &
	@sleep 1
	
	@echo "Lancement service Stats sur port $(PORT_STATS)..."
	@./service_stats &
	@sleep 2
	
	@echo "Tous les serveurs spécialisés démarrés en arrière-plan"
	
	# Vérification des ports
	@echo ""
	@echo "Vérification des serveurs..."
	@for p in $(PORT_DATE) $(PORT_FICHIERS) $(PORT_CONTENU) $(PORT_STATS); do \
		if netstat -tuln 2>/dev/null | grep ":$$p " > /dev/null || \
		   (netstat -ano 2>/dev/null | grep ":$$p " > /dev/null); then \
			echo " Serveur sur port $$p: EN ÉCOUTE"; \
		else \
			echo " Serveur sur port $$p: NON DÉMARRÉ"; \
		fi; \
	done
	
	# Vérification du fichier PIDs
	@echo ""
	@if [ -f "pids_serveurs" ]; then \
		echo "PIDs enregistrés:"; \
		cat pids_serveurs; \
	else \
		echo "Aucun PID enregistré dans pids_serveurs"; \
	fi
	@echo ""
	
	@echo "=== Démarrage du serveur principal (Proxy) ==="
	@echo "Serveur principal sur $(ADDR):$(PORT)..."
	@echo "Utilisez 'make arreter' pour arrêter tous les serveurs"
	@echo "ou Ctrl+C sur le serveur principal"
	@echo ""
	./serveur_principal $(ADDR) $(PORT)

# Lancer seulement le client
client: client_principal
	@echo "Lancement du client..."
	./client_principal

# Aide
aide:
	@echo "Usage du Makefile - Système Multiservice:"
	@echo ""
	@echo "  make tout           - Compiler tous les programmes"
	@echo "  make executer       - Lancer tous les serveurs (défaut: 127.0.0.1:8080)"
	@echo "  make executer ADDR=<ip> PORT=<port> - Lancer avec IP/port personnalisés"
	@echo "  make client         - Lancer seulement le client"
	@echo "  make arreter        - Arrêter tous les serveurs (via fichier PIDs)"
	@echo "  make nettoyer       - Nettoyer COMPLET (arrête serveurs + supprime fichiers)"
	@echo ""
	@echo "Ports utilisés:"
	@echo "  - Proxy: $(PORT) (configurable)"
	@echo "  - Date: $(PORT_DATE)"
	@echo "  - Fichiers: $(PORT_FICHIERS)"
	@echo "  - Contenu: $(PORT_CONTENU)"
	@echo "  - Stats: $(PORT_STATS)"

# Indique que ces règles ne correspondent pas à des fichiers
.PHONY: tout nettoyer arreter client serveur executer aide