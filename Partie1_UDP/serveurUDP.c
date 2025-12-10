#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <time.h>
#include <netdb.h>
#include "config.h"

int main(int argc, char *argv[]) {
    int socket_serveur;
    struct sockaddr_in adresse_serveur, adresse_client;
    socklen_t longueur_client;
    char tampon[TAILLE_BUFFER];
    int port, n, i;
    
    // Vérification des arguments
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <adresse> <port>\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    port = atoi(argv[2]);
    
    // Initialisation du générateur aléatoire
    srand(time(NULL));
    
    // Création du socket UDP
    socket_serveur = socket(AF_INET, SOCK_DGRAM, 0);
    if (socket_serveur < 0) {
        perror("[SERVEUR] Erreur création socket");
        exit(EXIT_FAILURE);
    }
    
    printf("[SERVEUR] Socket créé\n");
    
    // Configuration de l'adresse du serveur
    memset(&adresse_serveur, 0, sizeof(adresse_serveur));
    adresse_serveur.sin_family = AF_INET;
    adresse_serveur.sin_port = htons(port);
    
    // Conversion de l'adresse IP
    if (inet_pton(AF_INET, argv[1], &adresse_serveur.sin_addr) <= 0) {
        perror("[SERVEUR] Adresse IP invalide");
        close(socket_serveur);
        exit(EXIT_FAILURE);
    }
    
    // Liaison du socket
    if (bind(socket_serveur, (struct sockaddr *)&adresse_serveur, sizeof(adresse_serveur)) < 0) {
        perror("[SERVEUR] Erreur bind");
        close(socket_serveur);
        exit(EXIT_FAILURE);
    }
    
    printf("[SERVEUR] En écoute sur %s:%s...\n\n", argv[1], argv[2]);
    
    // Enregistrement des informations dans un fichier
    FILE *fichier_info = fopen(FICHIER_INFO_SERVEUR, "w");
    if (fichier_info == NULL) {
        perror("[SERVEUR] Erreur création fichier info");
        close(socket_serveur);
        exit(EXIT_FAILURE);
    }
    
    fprintf(fichier_info, "%s %s", argv[1], argv[2]);
    fclose(fichier_info);
    
    printf("[SERVEUR] Informations enregistrées dans %s\n", FICHIER_INFO_SERVEUR);
    
    // Boucle principale du serveur
    while (1) {
        memset(tampon, 0, TAILLE_BUFFER);
        longueur_client = sizeof(adresse_client);
        
        // Réception du message
        int recv_len = recvfrom(socket_serveur, tampon, TAILLE_BUFFER, 0,
                                (struct sockaddr *)&adresse_client, &longueur_client);
        
        if (recv_len < 0) {
            perror("Erreur réception");
            continue;
        }
        
        tampon[recv_len] = '\0';
        
        // Affichage des informations du client
        printf("[SERVEUR] Message de %s:%d\n", 
               inet_ntoa(adresse_client.sin_addr), 
               ntohs(adresse_client.sin_port));
        
        // Conversion du nombre reçu
        n = atoi(tampon);
        printf("[SERVEUR] Nombre reçu: %d\n", n);
        
        // Vérification de n
        if (n < 1 || n > NMAX) {
            sprintf(tampon, "[SERVEUR] Erreur: n doit être entre 1 et %d", NMAX);
        } else {
            // Génération de n nombres aléatoires
            memset(tampon, 0, TAILLE_BUFFER);
            
            for (i = 0; i < n; i++) {
                int nombre = rand() % NMAX + 1;
                char temp[50];
                sprintf(temp, "%d", nombre);
                
                if (i == 0) {
                    strcpy(tampon, temp);
                } else {
                    strcat(tampon, " ");
                    strcat(tampon, temp);
                }
            }
        }
        
        // Envoi de la réponse
        if (sendto(socket_serveur, tampon, strlen(tampon), 0,
                   (struct sockaddr *)&adresse_client, longueur_client) < 0) {
            perror("[SERVEUR] Erreur envoi");
        } else {
            printf("[SERVEUR] Réponse envoyée: %s\n", tampon);
        }
        
        printf("------------------------------------\n\n");
    }
    
    close(socket_serveur);
    // Supprimer le fichier d'information
    remove(FICHIER_INFO_SERVEUR);
    return 0;
}