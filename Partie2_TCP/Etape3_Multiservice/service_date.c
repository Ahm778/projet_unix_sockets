#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>
#include <time.h>
#include "config_systeme.h"

void gestionnaire_sigchld(int sig) {
    (void)sig;
    while (waitpid(-1, NULL, WNOHANG) > 0);
}

void gerer_requete(int socket_client) {
    char tampon[TAILLE_TAMPON];
    
    // Recevoir la requête
    recv(socket_client, tampon, TAILLE_TAMPON - 1, 0);
    
    time_t maintenant = time(NULL);
    struct tm *t = localtime(&maintenant);
    
    snprintf(tampon, TAILLE_TAMPON,
             "=== DATE ET HEURE DU SERVEUR ===\n"
             "Date: %02d/%02d/%04d\n"
             "Heure: %02d:%02d:%02d\n",
             t->tm_mday, t->tm_mon + 1, t->tm_year + 1900,
             t->tm_hour, t->tm_min, t->tm_sec);
    
    send(socket_client, tampon, strlen(tampon), 0);
    close(socket_client);
}

int main() {
    int socket_serveur, socket_client;
    struct sockaddr_in adresse_serveur, adresse_client;
    socklen_t longueur_client;
    
    printf("[SERVICE DATE] Démarrage sur port %d\n", PORT_DATE);
    signal(SIGINT, gestionnaire_signal);
    signal(SIGTERM, gestionnaire_signal);
    enregistrer_mon_pid();
    signal(SIGCHLD, gestionnaire_sigchld);
    
    socket_serveur = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_serveur < 0) {
        perror("[SERVICE DATE] Erreur socket");
        exit(1);
    }
    
    int opt = 1;
    setsockopt(socket_serveur, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    memset(&adresse_serveur, 0, sizeof(adresse_serveur));
    adresse_serveur.sin_family = AF_INET;
    adresse_serveur.sin_port = htons(PORT_DATE);
    adresse_serveur.sin_addr.s_addr = INADDR_ANY;
    
    if (bind(socket_serveur, (struct sockaddr*)&adresse_serveur, sizeof(adresse_serveur)) < 0) {
        perror("[SERVICE DATE] Erreur bind");
        close(socket_serveur);
        exit(1);
    }
    
    if (listen(socket_serveur, 5) < 0) {
        perror("[SERVICE DATE] Erreur listen");
        close(socket_serveur);
        exit(1);
    }
    
    printf("[SERVICE DATE] Prêt\n");
    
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