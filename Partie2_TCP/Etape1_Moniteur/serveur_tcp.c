#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <time.h>
#include "config_tcp.h"

void obtenir_date_heure(char* tampon) {
    time_t temps;
    struct tm* infos_temps;
    
    time(&temps);
    infos_temps = localtime(&temps);
    
    strftime(tampon, TAILLE_BUFFER, "Date: %A %d %B %Y\nHeure: %H:%M:%S", infos_temps);
}

int main(int argc, char *argv[]) {
    int socket_serveur, socket_client;
    struct sockaddr_in adresse_serveur, adresse_client;
    socklen_t longueur_client;
    char tampon[TAILLE_BUFFER];
    int port;
    
    // Vérification des arguments
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <adresse> <port>\n", argv[0]);
        exit(1);
    }
    port = atoi(argv[2]);
    
    printf("=== SERVEUR TCP - SERVICE DATE/HEURE ===\n");
    printf("[SERVEUR] Service disponible: Date et heure\n");
    
    // Création du socket serveur
    socket_serveur = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_serveur < 0) {
        perror("[SERVEUR] Erreur création socket");
        exit(1);
    }
    printf("[SERVEUR] Socket créé\n");
    
    // Configuration adresse serveur
    memset(&adresse_serveur, 0, sizeof(adresse_serveur));
    adresse_serveur.sin_family = AF_INET;
    adresse_serveur.sin_port = htons(port);
    
    // Conversion de l'adresse IP
    if (inet_pton(AF_INET, argv[1], &adresse_serveur.sin_addr) <= 0) {
        perror("[SERVEUR] Adresse IP invalide");
        close(socket_serveur);
        exit(1);
    }
    
    // Liaison du socket
    if (bind(socket_serveur, (struct sockaddr*)&adresse_serveur, sizeof(adresse_serveur)) < 0) {
        perror("[SERVEUR] Erreur bind");
        close(socket_serveur);
        exit(1);
    }
    printf("[SERVEUR] Lié à %s:%d\n", argv[1], port);
    
    // Enregistrement des informations
    FILE *fichier_info = fopen(FICHIER_INFO_SERVEUR, "w");
    if (fichier_info == NULL) {
        perror("[SERVEUR] Erreur création fichier info");
        close(socket_serveur);
        exit(1);
    }
    fprintf(fichier_info, "%s %d", argv[1], port);
    fclose(fichier_info);
    printf("[SERVEUR] Informations enregistrées dans %s\n", FICHIER_INFO_SERVEUR);
    
    // Mise en écoute
    if (listen(socket_serveur, 1) < 0) {
        perror("[SERVEUR] Erreur listen");
        close(socket_serveur);
        remove(FICHIER_INFO_SERVEUR);
        exit(1);
    }
    printf("[SERVEUR] En écoute...\n\n");
    
    // Boucle principale
    while (1) {
        printf("[SERVEUR] Attente client...\n");
        
        // Acceptation connexion
        longueur_client = sizeof(adresse_client);
        socket_client = accept(socket_serveur, (struct sockaddr*)&adresse_client, &longueur_client);
        
        if (socket_client < 0) {
            perror("[SERVEUR] Erreur accept");
            continue;
        }
        
        printf("[SERVEUR] Client connecté: %s:%d\n", 
               inet_ntoa(adresse_client.sin_addr), 
               ntohs(adresse_client.sin_port));
        
        // Gestion client
        int client_actif = 1;
        while (client_actif) {
            // Réception message
            memset(tampon, 0, TAILLE_BUFFER);
            int octets_recus = recv(socket_client, tampon, TAILLE_BUFFER, 0);
            
            if (octets_recus > 0) {
                tampon[octets_recus] = '\0';
                printf("[SERVEUR] Message reçu: %s\n", tampon);
                
                // Vérification demande date/heure
                if (strstr(tampon, "DATE") != NULL) {
                    char date_heure[TAILLE_BUFFER];
                    obtenir_date_heure(date_heure);
                    
                    // Envoi date/heure
                    send(socket_client, date_heure, strlen(date_heure), 0);
                    printf("[SERVEUR] Date/heure envoyée\n");
                } 
                // Gestion déconnexion
                else if (strstr(tampon, "QUIT") != NULL) {
                    printf("[SERVEUR] Client demande déconnexion\n");
                    client_actif = 0;
                }
                else {
                    char* message = "Service non reconnu. Envoyez 'DATE' ou 'QUIT'";
                    send(socket_client, message, strlen(message), 0);
                }
            } 
            else if (octets_recus == 0) {
                // Client déconnecté
                printf("[SERVEUR] Client déconnecté\n");
                client_actif = 0;
            } 
            else {
                // Erreur
                perror("[SERVEUR] Erreur réception");
                client_actif = 0;
            }
        }
        
        // Fermeture connexion client
        close(socket_client);
        printf("[SERVEUR] Connexion client fermée\n\n");
    }
    
    close(socket_serveur);
    remove(FICHIER_INFO_SERVEUR);
    return 0;
}