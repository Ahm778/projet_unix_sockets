#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>
#include "config_systeme.h"

void gestionnaire_sigchld(int sig) {
    (void)sig;
    while (waitpid(-1, NULL, WNOHANG) > 0);
}

void gerer_requete(int socket_client) {
    char tampon[TAILLE_TAMPON];
    char temps_str[TAILLE_TAMPON];
    
    // Recevoir la requête
    memset(tampon, 0, TAILLE_TAMPON);
    int octets = recv(socket_client, tampon, TAILLE_TAMPON - 1, 0);
    if (octets <= 0) {
        close(socket_client);
        return;
    }
    tampon[octets] = '\0';
    
    // Extraire le temps
    // Format attendu: "TIME 123" ou juste "123"
    if (strncmp(tampon, "TIME ", 5) == 0) {
        strcpy(temps_str, tampon + 5);
    } else {
        strcpy(temps_str, tampon);
    }
    
    double temps = atof(temps_str);
    int heures = (int)temps / 3600;
    int minutes = ((int)temps % 3600) / 60;
    int secondes = (int)temps % 60;
    
    snprintf(tampon, TAILLE_TAMPON,
             "=== DURÉE DE CONNEXION ===\n"
             "Temps écoulé: %02d:%02d:%02d\n"
             "( %.0f secondes)\n",
             heures, minutes, secondes, temps);
    
    send(socket_client, tampon, strlen(tampon), 0);
    close(socket_client);
}

int main() {
    int socket_serveur, socket_client;
    struct sockaddr_in adresse_serveur, adresse_client;
    socklen_t longueur_client;
    
    printf("[SERVICE STATS] Démarrage sur port %d\n", PORT_STATS);
    
    signal(SIGCHLD, gestionnaire_sigchld);
    signal(SIGINT, gestionnaire_signal);
    signal(SIGTERM, gestionnaire_signal);
    enregistrer_mon_pid();
    socket_serveur = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_serveur < 0) {
        perror("[SERVICE STATS] Erreur socket");
        exit(1);
    }
    
    int opt = 1;
    setsockopt(socket_serveur, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    memset(&adresse_serveur, 0, sizeof(adresse_serveur));
    adresse_serveur.sin_family = AF_INET;
    adresse_serveur.sin_port = htons(PORT_STATS);
    adresse_serveur.sin_addr.s_addr = INADDR_ANY;
    
    if (bind(socket_serveur, (struct sockaddr*)&adresse_serveur, sizeof(adresse_serveur)) < 0) {
        perror("[SERVICE STATS] Erreur bind");
        close(socket_serveur);
        exit(1);
    }
    
    if (listen(socket_serveur, 5) < 0) {
        perror("[SERVICE STATS] Erreur listen");
        close(socket_serveur);
        exit(1);
    }
    
    printf("[SERVICE STATS] Prêt\n");
    
    while (1) {
        longueur_client = sizeof(adresse_client);
        socket_client = accept(socket_serveur, (struct sockaddr*)&adresse_client, &longueur_client);
        
        if (socket_client < 0) continue;
        
        if (fork() == 0) {
            close(socket_serveur);
            gerer_requete(socket_client);
            exit(0);
        }
        close(socket_client);
    }
    desenregistrer_mon_pid();
    return 0;
}