#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <time.h>
#include "config.h"

int main(int argc, char *argv[]) {
    int sock;
    struct sockaddr_in adresse_serveur;
    char tampon[TAILLE_BUFFER];
    int n;
    socklen_t longueur;
    char choix;
    char adresse_serveur_str[100];
    int port_serveur;
    
    // Lecture des informations du serveur depuis le fichier
    FILE *fichier_info = fopen(FICHIER_INFO_SERVEUR, "r");
    if (fichier_info == NULL) {
        perror("[CLIENT] Erreur: impossible de lire le fichier d'information");
        printf("[CLIENT] Vérifiez que le serveur est démarré\n");
        exit(EXIT_FAILURE);
    }
    
    if (fscanf(fichier_info, "%s %d", adresse_serveur_str, &port_serveur) != 2) {
        fprintf(stderr, "[CLIENT] Erreur: format de fichier invalide\n");
        fclose(fichier_info);
        exit(EXIT_FAILURE);
    }
    fclose(fichier_info);
    
    printf("[CLIENT] Serveur trouvé: %s:%d\n", adresse_serveur_str, port_serveur);
    
    // Initialisation du générateur aléatoire
    srand(time(NULL));
    
    // Création du socket UDP
    sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("[CLIENT] Erreur création socket");
        exit(EXIT_FAILURE);
    }
    
    printf("[CLIENT] Socket créé\n");
    
    // Configuration de l'adresse du serveur
    memset(&adresse_serveur, 0, sizeof(adresse_serveur));
    adresse_serveur.sin_family = AF_INET;
    adresse_serveur.sin_port = htons(port_serveur);
    
    // Conversion de l'adresse IP
    if (inet_pton(AF_INET, adresse_serveur_str, &adresse_serveur.sin_addr) <= 0) {
        perror("[CLIENT] Adresse IP invalide");
        close(sock);
        exit(EXIT_FAILURE);
    }
    
    longueur = sizeof(adresse_serveur);
    
    // Boucle pour plusieurs requêtes
    do {
        // Génération d'un nombre aléatoire n entre 1 et NMAX
        n = rand() % NMAX + 1;
        printf("\n═══════════════════════════════════════════\n");
        printf("[CLIENT] Requête vers %s:%d\n", adresse_serveur_str, port_serveur);
        printf("[CLIENT] Envoi du nombre n=%d...\n", n);
        
        // Envoi du nombre n au serveur
        sprintf(tampon, "%d", n);
        
        if (sendto(sock, tampon, strlen(tampon), 0, 
                   (struct sockaddr *)&adresse_serveur, longueur) < 0) {
            perror("[CLIENT] Erreur envoi");
            close(sock);
            exit(EXIT_FAILURE);
        }
        
        printf("[CLIENT] Nombre envoyé: %d\n", n);
        
        // Réception de la réponse
        memset(tampon, 0, TAILLE_BUFFER);
        int recv_len = recvfrom(sock, tampon, TAILLE_BUFFER, 0, 
                                (struct sockaddr *)&adresse_serveur, &longueur);
        
        if (recv_len < 0) {
            perror("[CLIENT] Erreur réception");
            close(sock);
            exit(EXIT_FAILURE);
        }
        
        // Affichage de la réponse
        tampon[recv_len] = '\0';
        printf("\n[CLIENT] Réponse serveur:\n");
        printf("%s\n", tampon);
        
        // Demander si l'utilisateur veut continuer
        printf("\n[CLIENT] Nouvelle requête ? (o/n): ");
        scanf(" %c", &choix);
        
        // Vider le buffer d'entrée
        while (getchar() != '\n');
        
    } while (choix == 'o' || choix == 'O');
    
    // Fermeture du socket
    close(sock);
    printf("\n[CLIENT] Connexion fermée\n");
    
    return 0;
}