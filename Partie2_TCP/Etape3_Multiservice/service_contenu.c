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
    char chemin_fichier[TAILLE_TAMPON];
    
    // Recevoir la requête
    memset(tampon, 0, TAILLE_TAMPON);
    int octets = recv(socket_client, tampon, TAILLE_TAMPON - 1, 0);
    if (octets <= 0) {
        close(socket_client);
        return;
    }
    tampon[octets] = '\0';
    
    // Nettoyer le chemin reçu
    strcpy(chemin_fichier, tampon);
    
    // Supprimer espaces, newlines, guillemets
    chemin_fichier[strcspn(chemin_fichier, "\r\n")] = 0;
    
    // Supprimer les guillemets simples si présents
    char *debut = chemin_fichier;
    if (*debut == '\'') debut++;
    char *fin = debut + strlen(debut) - 1;
    if (*fin == '\'') *fin = '\0';
    
    strcpy(chemin_fichier, debut);
    
    printf("[SERVICE CONTENU] Demande pour: '%s'\n", chemin_fichier);
    fflush(stdout);
    
    // Ouvrir le fichier
    FILE *fichier = fopen(chemin_fichier, "r");
    if (fichier == NULL) {
        snprintf(tampon, TAILLE_TAMPON, "Erreur: fichier non trouvé ou inaccessible\n");
        send(socket_client, tampon, strlen(tampon), 0);
        close(socket_client);
        return;
    }
    
    snprintf(tampon, TAILLE_TAMPON, "=== CONTENU DU FICHIER ===\n");
    int position = strlen(tampon);
    
    char ligne[256];
    int nombre_lignes = 0;
    while (fgets(ligne, sizeof(ligne), fichier) && position < TAILLE_TAMPON - 300) {
        snprintf(tampon + position, TAILLE_TAMPON - position, "%s", ligne);
        position = strlen(tampon);
        nombre_lignes++;
    }
    
    if (nombre_lignes == 0) {
        snprintf(tampon + position, TAILLE_TAMPON - position, "(Fichier vide)\n");
    }
    
    fclose(fichier);
    send(socket_client, tampon, strlen(tampon), 0);
    close(socket_client);
}

int main() {
    int socket_serveur, socket_client;
    struct sockaddr_in adresse_serveur, adresse_client;
    socklen_t longueur_client;
    
    printf("[SERVICE CONTENU] Démarrage sur port %d\n", PORT_CONTENU);
    
    signal(SIGCHLD, gestionnaire_sigchld);
    signal(SIGINT, gestionnaire_signal);
    signal(SIGTERM, gestionnaire_signal);
    enregistrer_mon_pid();
    
    socket_serveur = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_serveur < 0) {
        perror("[SERVICE CONTENU] Erreur socket");
        exit(1);
    }
    
    int opt = 1;
    setsockopt(socket_serveur, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    memset(&adresse_serveur, 0, sizeof(adresse_serveur));
    adresse_serveur.sin_family = AF_INET;
    adresse_serveur.sin_port = htons(PORT_CONTENU);
    adresse_serveur.sin_addr.s_addr = INADDR_ANY;
    
    if (bind(socket_serveur, (struct sockaddr*)&adresse_serveur, sizeof(adresse_serveur)) < 0) {
        perror("[SERVICE CONTENU] Erreur bind");
        close(socket_serveur);
        exit(1);
    }
    
    if (listen(socket_serveur, 5) < 0) {
        perror("[SERVICE CONTENU] Erreur listen");
        close(socket_serveur);
        exit(1);
    }
    
    printf("[SERVICE CONTENU] Prêt\n");
    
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