# Projet Unix Sockets - Multi-Protocol Communication

Un projet complet démontrant les communications réseau multi-protocoles (UDP, TCP) avec une interface web interactive.

## 📋 Architecture du Projet

### Partie 1: UDP (Partie1_UDP/)
- **serveurUDP.c**: Serveur UDP basique
- **clientUDP.c**: Client UDP pour tester les communications
- Communication sans connexion, optimisée pour les faibles latences

### Partie 2: TCP (Partie2_TCP/)

#### Étape 1 - Moniteur (Etape1_Moniteur/)
- **serveur_tcp.c**: Serveur TCP single-threaded
- **client_tcp.c**: Client TCP pour le service de date
- Service basique d'envoi de date/heure

#### Étape 2 - Multi-client (Etape2_Multiclient/)
- **serveur_principal.c**: Serveur multi-client avec gestion des threads
- **client_principal.c**: Client avec requêtes multiples
- **utilitaires.c**: Fonctions utilitaires partagées
- Gestion simultanée de plusieurs clients

#### Étape 3 - Multi-service (Etape3_Multiservice/)
- **serveur_principal.c**: Proxy/routeur principal
- **service_date.c**: Service de date/heure
- **service_fichiers.c**: Service de gestion des fichiers
- **service_contenu.c**: Service d'analyse de contenu
- **service_stats.c**: Service de statistiques
- **gestion_pids.c**: Gestion des processus enfants
- Architecture modulaire avec plusieurs services

### Web_Complete/
Interface web moderne pour interagir avec tous les serveurs:
- **app.py**: Serveur Flask avec WebSocket
- **index.html**: Dashboard principal
- **script.js**: Logique client
- **style.css**: Styles responsive
- **clients/**: Clients spécifiques pour chaque protocole

## 🚀 Configuration Requise

### Compilation (Partie C)
- Compilateur GCC/Clang
- Make
- Linux/Unix ou Windows (avec WSL)

### Serveur Web
- Python 3.7+
- Dépendances:
  ```bash
  pip install flask flask-socketio python-socketio python-engineio
  ```

## 📝 Instructions de Compilation

### UDP
```bash
cd Partie1_UDP
make
./monServeurUDP
```

### TCP - Étape 1
```bash
cd Partie2_TCP/Etape1_Moniteur
make
./monServeurTCP
```

### TCP - Étape 2
```bash
cd Partie2_TCP/Etape2_Multiclient
make
./serveur_principal
```

### TCP - Étape 3
```bash
cd Partie2_TCP/Etape3_Multiservice
make
./serveur_principal
# Dans d'autres terminaux:
./service_date
./service_fichiers
./service_contenu
./service_stats
```

## 🌐 Interface Web

Démarrer le serveur web:
```bash
cd Web_Complete
python app.py
```

Accès via navigateur:
- **Dashboard**: http://localhost:5000
- **Client UDP**: http://localhost:5000/clients/udp_client.html
- **Client TCP**: http://localhost:5000/clients/tcp_client.html
- **Client Multi-service**: http://localhost:5000/clients/multiservice_client.html

## 📊 Fonctionnalités

### UDP
- Envoi/réception de données sans connexion
- Générateur de nombres aléatoires

### TCP - Moniteur
- Service simple de date/heure
- Connexion persistante

### TCP - Multi-client
- Gestion simultanée de plusieurs clients
- Synchronisation avec threads
- Support des requêtes concurrentes

### TCP - Multi-service
- Architecture microservices
- Plusieurs services spécialisés
- Authentification d'utilisateurs
- Gestion des fichiers
- Statistiques système

## 🎯 Utilisation Typique

1. **Compiler tous les serveurs C**:
   ```bash
   # Dans chaque dossier Makefile
   make clean
   make
   ```

2. **Démarrer les serveurs** (dans différents terminaux):
   ```bash
   # Terminal 1: Serveur principal
   ./Partie2_TCP/Etape3_Multiservice/serveur_principal
   
   # Terminal 2-5: Services
   ./Partie2_TCP/Etape3_Multiservice/service_date
   ./Partie2_TCP/Etape3_Multiservice/service_fichiers
   ./Partie2_TCP/Etape3_Multiservice/service_contenu
   ./Partie2_TCP/Etape3_Multiservice/service_stats
   ```

3. **Démarrer l'interface web**:
   ```bash
   cd Web_Complete
   python app.py
   ```

4. **Accéder à l'interface**: http://localhost:5000

## 📚 Structure des Fichiers

```
projet_unix_sockets/
├── Partie1_UDP/
│   ├── clientUDP.c
│   ├── serveurUDP.c
│   ├── config.h
│   └── Makefile
├── Partie2_TCP/
│   ├── Etape1_Moniteur/
│   ├── Etape2_Multiclient/
│   └── Etape3_Multiservice/
├── Web_Complete/
│   ├── app.py
│   ├── index.html
│   ├── script.js
│   ├── style.css
│   └── clients/
├── README.md
└── .gitignore
```

## 🔍 Détails Techniques

### Protocoles
- **UDP**: Non fiable, sans connexion, rapide
- **TCP**: Fiable, avec connexion, garanti

### Approches Utilisées
- **Single-threaded**: Étape 1
- **Multi-threaded**: Étape 2 et 3
- **Architecture Client-Server**: Toutes les étapes
- **WebSocket**: Pour l'interface web

## 📄 Fichiers de Configuration

- `config.h`: Configuration UDP (ports, adresses)
- `config_tcp.h`: Configuration TCP
- `config_systeme.h`: Configuration système générale

## 🤝 Contributions

Ce projet est fourni à des fins éducatives pour comprendre:
- Les sockets réseau
- La programmation multi-thread
- Les protocoles UDP et TCP
- L'architecture microservices

## ⚖️ Licence

Projet éducatif - Libre d'utilisation

## 📞 Support

Pour toute question sur la compilation ou l'exécution, vérifiez:
1. Les dépendances système sont installées
2. Les ports sont disponibles
3. Les Makefiles correspondent à votre environnement
