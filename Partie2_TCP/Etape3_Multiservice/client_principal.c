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
    int authentifie = 0;
    int tentatives = 0;
    const int MAX_TENTATIVES = 3;

    printf("╔══════════════════════════════════════════════════╗\n");
    printf("║       CLIENT TCP - SYSTÈME MULTISERVICE          ║\n");
    printf("╚══════════════════════════════════════════════════╝\n\n");

    // Lecture des infos du serveur
    FILE *fichier_info = fopen(FICHIER_INFO_SYSTEME, "r");
    if (fichier_info == NULL) {
        perror("[CLIENT] Fichier infos_serveur_systeme.txt introuvable");
        printf("[CLIENT] Lancez le serveur d'abord!\n");
        exit(1);
    }

    if (fscanf(fichier_info, "%s %d", adresse_serveur_str, &port_serveur) != 2) {
        fprintf(stderr, "[CLIENT] Format du fichier invalide\n");
        fclose(fichier_info);
        exit(1);
    }
    fclose(fichier_info);

    printf("[CLIENT] Serveur cible: %s:%d\n", adresse_serveur_str, port_serveur);

    socket_client = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_client < 0) {
        perror("[CLIENT] Erreur socket");
        exit(1);
    }

    memset(&adresse_serveur, 0, sizeof(adresse_serveur));
    adresse_serveur.sin_family = AF_INET;
    adresse_serveur.sin_port = htons(port_serveur);
    
    if (inet_pton(AF_INET, adresse_serveur_str, &adresse_serveur.sin_addr) <= 0) {
        perror("[CLIENT] Adresse IP invalide");
        close(socket_client);
        exit(1);
    }

    if (connect(socket_client, (struct sockaddr*)&adresse_serveur, sizeof(adresse_serveur)) < 0) {
        perror("[CLIENT] Erreur connexion");
        close(socket_client);
        exit(1);
    }

    printf("[CLIENT] Connecté au proxy\n\n");

    // AUTHENTIFICATION AVEC 3 TENTATIVES
    printf("═══ AUTHENTIFICATION ═══\n");
    
    while (!authentifie && tentatives < MAX_TENTATIVES) {
        tentatives++;
        
        printf("\n─── Tentative %d/%d ───\n", tentatives, MAX_TENTATIVES);
        printf("Nom d'utilisateur: ");
        scanf("%s", nom_utilisateur);
        printf("Mot de passe: ");
        scanf("%s", mot_de_passe);
        getchar(); // Vider le buffer
        
        // Envoyer les identifiants
        snprintf(tampon, TAILLE_TAMPON, "AUTH:%s:%s", nom_utilisateur, mot_de_passe);
        send(socket_client, tampon, strlen(tampon), 0);
        
        // Recevoir la réponse
        memset(tampon, 0, TAILLE_TAMPON);
        int octets_recus = recv(socket_client, tampon, TAILLE_TAMPON - 1, 0);
        
        if (octets_recus > 0) {
            tampon[octets_recus] = '\0';
            
            if (strcmp(tampon, "AUTH_SUCCESS") == 0) {
                authentifie = 1;
                printf("\n Authentification réussie!\n");
            } else {
                printf("\n Authentification échouée\n");
                
                // Afficher un message différent selon le nombre de tentatives restantes
                if (tentatives < MAX_TENTATIVES) {
                    printf(" Il vous reste %d tentative(s)\n", MAX_TENTATIVES - tentatives);
                } else {
                    printf(" Nombre maximum de tentatives atteint\n");
                    printf(" Connexion refusée\n");
                }
            }
        } else {
            printf("\n Erreur de communication avec le serveur\n");
            break;
        }
    }

    // Si l'authentification a réussi, continuer avec les services
    if (authentifie) {
        printf("\n Bienvenue %s!\n\n", nom_utilisateur);
        
        // BOUCLE DE SERVICES 
        while (1) {
            // Recevoir le menu
            memset(tampon, 0, TAILLE_TAMPON);
            int octets_recus = recv(socket_client, tampon, TAILLE_TAMPON - 1, 0);
            
            if (octets_recus <= 0) {
                printf("[CLIENT] Proxy déconnecté\n");
                break;
            }
            
            tampon[octets_recus] = '\0';
            printf("%s", tampon);
            
            // Lire le choix
            char choix[10];
            printf("> ");
            fgets(choix, sizeof(choix), stdin);
            choix[strcspn(choix, "\n")] = 0;
            
            // Envoyer le choix
            send(socket_client, choix, strlen(choix), 0);
            
            // Recevoir la réponse
            memset(tampon, 0, TAILLE_TAMPON);
            octets_recus = recv(socket_client, tampon, TAILLE_TAMPON - 1, 0);
            
            if (octets_recus <= 0) {
                printf("[CLIENT] Proxy déconnecté\n");
                break;
            }
            
            tampon[octets_recus] = '\0';
            
            // Analyser le type de réponse
            if (strncmp(tampon, "PROMPT:", 7) == 0) {
                // C'est une demande d'entrée utilisateur
                char *texte_prompt = tampon + 7;
                printf("\n%s ", texte_prompt);
                
                char entree_utilisateur[TAILLE_TAMPON];
                fgets(entree_utilisateur, sizeof(entree_utilisateur), stdin);
                entree_utilisateur[strcspn(entree_utilisateur, "\n")] = 0;
                
                // Envoyer l'entrée utilisateur
                send(socket_client, entree_utilisateur, strlen(entree_utilisateur), 0);
                
                // Recevoir le résultat final
                memset(tampon, 0, TAILLE_TAMPON);
                octets_recus = recv(socket_client, tampon, TAILLE_TAMPON - 1, 0);
                if (octets_recus > 0) {
                    tampon[octets_recus] = '\0';
                    printf("\n%s\n", tampon);
                }
                
            } else if (strncmp(tampon, "QUIT:", 5) == 0) {
                // C'est un message de déconnexion
                char *message_quitter = tampon + 5;
                printf("\n%s\n", message_quitter);
                break;
                
            } else if (strncmp(tampon, "ERROR:", 6) == 0) {
                // C'est une erreur
                char *message_erreur = tampon + 6;
                printf("\n %s\n", message_erreur);
                
            } else {
                // C'est un résultat direct
                printf("\n%s\n", tampon);
            }
            
            // Pause pour la lisibilité
            printf("\n[Appuyez sur Entrée pour continuer...]");
            getchar();
        }
    } else {
        printf("\n Impossible de s'authentifier après %d tentatives\n", MAX_TENTATIVES);
    }
    
    printf("\n[CLIENT] Déconnexion...\n");
    close(socket_client);
    printf("[CLIENT] Au revoir!\n");
    return 0;
}