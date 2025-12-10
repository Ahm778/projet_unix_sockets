#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include "config_systeme.h"

int main() {
    int socket_client;
    struct sockaddr_in adresse_serveur;
    char tampon[TAILLE_TAMPON];
    char adresse_serveur_str[100];
    int port_serveur;
    char nom_utilisateur[LONGUEUR_NOM_UTILISATEUR];
    char mot_de_passe[LONGUEUR_MOT_PASSE];
    char repertoire[TAILLE_TAMPON];
    int authentifie = 0;

    printf("=== CLIENT TCP - SERVICE LISTE FICHIERS ===\n");

    // Lecture des infos du serveur
    FILE *fichier_info = fopen(FICHIER_INFO_SYSTEME, "r");
    if (fichier_info == NULL) {
        perror("[CLIENT] Fichier info serveur introuvable");
        printf("[CLIENT] Lancez le serveur d'abord!\n");
        exit(1);
    }

    if (fscanf(fichier_info, "%s %d", adresse_serveur_str, &port_serveur) != 2) {
        fprintf(stderr, "[CLIENT] Format fichier invalide\n");
        fclose(fichier_info);
        exit(1);
    }
    fclose(fichier_info);

    printf("[CLIENT] Serveur: %s:%d\n", adresse_serveur_str, port_serveur);

    // Création socket client
    socket_client = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_client < 0) {
        perror("[CLIENT] Erreur création socket");
        exit(1);
    }

    // Connexion au serveur
    memset(&adresse_serveur, 0, sizeof(adresse_serveur));
    adresse_serveur.sin_family = AF_INET;
    adresse_serveur.sin_port = htons(port_serveur);
    
    if (inet_pton(AF_INET, adresse_serveur_str, &adresse_serveur.sin_addr) <= 0) {
        perror("[CLIENT] Adresse IP invalide");
        close(socket_client);
        exit(1);
    }

    if (connect(socket_client, (struct sockaddr*)&adresse_serveur, sizeof(adresse_serveur)) < 0) {
        perror("[CLIENT] Erreur connexion serveur");
        close(socket_client);
        exit(1);
    }

    printf("[CLIENT] Connecté au serveur\n\n");

    // AUTHENTIFICATION
    printf("=== AUTHENTIFICATION ===\n");
    printf("Nom d'utilisateur: ");
    scanf("%s", nom_utilisateur);
    printf("Mot de passe: ");
    scanf("%s", mot_de_passe);
    
    // Envoyer identifiants
    snprintf(tampon, TAILLE_TAMPON, "AUTH:%s:%s", nom_utilisateur, mot_de_passe);
    send(socket_client, tampon, strlen(tampon), 0);
    
    // Recevoir réponse
    memset(tampon, 0, TAILLE_TAMPON);
    int octets_recus = recv(socket_client, tampon, TAILLE_TAMPON - 1, 0);
    
    if (octets_recus > 0) {
        tampon[octets_recus] = '\0';
        printf("\n[CLIENT] Réponse: %s\n", tampon);
        
        if (strstr(tampon, "AUTH_SUCCESS") != NULL) {
            authentifie = 1;
        } else {
            printf("[CLIENT] Authentification échouée\n");
            close(socket_client);
            return 1;
        }
    }

    // SERVICE PRINCIPAL - LISTE FICHIERS
    if (authentifie) {
        printf("\n=== SERVICE LISTE FICHIERS ===\n");
        printf("Tapez 'QUITTER' pour quitter\n\n");
        
        while (1) {
            printf("Nom du répertoire à lister: ");
            scanf("%s", repertoire);
            
            if (strcmp(repertoire, "QUITTER") == 0) {
                send(socket_client, "QUITTER", 7, 0);
                break;
            }
            
            // Envoyer le nom du répertoire
            send(socket_client, repertoire, strlen(repertoire), 0);
            
            // Recevoir la liste
            memset(tampon, 0, TAILLE_TAMPON);
            octets_recus = recv(socket_client, tampon, TAILLE_TAMPON - 1, 0);
            
            if (octets_recus > 0) {
                tampon[octets_recus] = '\0';
                printf("\n=== LISTE DES FICHIERS ===\n%s\n", tampon);
            } else {
                printf("[CLIENT] Serveur déconnecté\n");
                break;
            }
        }
    }
    
    printf("[CLIENT] Déconnexion...\n");
    close(socket_client);
    printf("[CLIENT] Au revoir!\n");
    return 0;
}