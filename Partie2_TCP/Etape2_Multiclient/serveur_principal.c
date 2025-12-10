#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <dirent.h>
#include <signal.h>
#include "config_systeme.h"

// Fonction pour créer les utilisateurs
void creer_utilisateurs() {
    int nombre_clients;
    char nom_utilisateur[LONGUEUR_NOM_UTILISATEUR];
    char mot_de_passe[LONGUEUR_MOT_PASSE];
    
    printf("=== CREATION DES UTILISATEURS ===\n");
    printf("Nombre de clients à ajouter: ");
    scanf("%d", &nombre_clients);
    getchar(); // Vider le buffer
    
    FILE *fichier = fopen(FICHIER_UTILISATEURS, "w");
    if (fichier == NULL) {
        perror("Erreur création fichier utilisateurs");
        exit(1);
    }
    
    for (int i = 0; i < nombre_clients; i++) {
        printf("\n--- Client %d ---\n", i + 1);
        printf("Nom d'utilisateur: ");
        fgets(nom_utilisateur, LONGUEUR_NOM_UTILISATEUR, stdin);
        nom_utilisateur[strcspn(nom_utilisateur, "\n")] = 0;
        
        printf("Mot de passe: ");
        fgets(mot_de_passe, LONGUEUR_MOT_PASSE, stdin);
        mot_de_passe[strcspn(mot_de_passe, "\n")] = 0;
        
        // Écrire dans le fichier
        fprintf(fichier, "%s:%s\n", nom_utilisateur, mot_de_passe);
        printf(" Utilisateur '%s' ajouté\n", nom_utilisateur);
    }
    
    fclose(fichier);
    printf("\n %d utilisateurs créés dans %s\n\n", nombre_clients, FICHIER_UTILISATEURS);
}

// Fonction pour lister les fichiers d'un répertoire
void lister_fichiers_repertoire(const char* chemin_repertoire, char* tampon) {
    DIR *repertoire;
    struct dirent *entree;
    int position = 0;
    
    tampon[0] = '\0';
    
    repertoire = opendir(chemin_repertoire);
    if (repertoire == NULL) {
        snprintf(tampon, TAILLE_TAMPON, "Erreur: Répertoire '%s' non trouvé", chemin_repertoire);
        return;
    }
    
    snprintf(tampon, TAILLE_TAMPON, "=== FICHIERS DU RÉPERTOIRE '%s' ===\n", chemin_repertoire);
    position = strlen(tampon);
    
    while ((entree = readdir(repertoire)) != NULL) {
        // Ignorer les entrées . et ..
        if (strcmp(entree->d_name, ".") == 0 || strcmp(entree->d_name, "..") == 0) {
            continue;
        }
        
        snprintf(tampon + position, TAILLE_TAMPON - position, "- %s\n", entree->d_name);
        position = strlen(tampon);
        
        if (position >= TAILLE_TAMPON - 100) {
            strcat(tampon, "... (liste tronquée)");
            break;
        }
    }
    
    closedir(repertoire);
}

// Gestionnaire pour éviter les processus zombies
void gestionnaire_sigchld(int sig) {
    while (waitpid(-1, NULL, WNOHANG) > 0);
}

// Fonction pour gérer un client
void gerer_client(int socket_client, struct sockaddr_in adresse_client) {
    char tampon[TAILLE_TAMPON];
    int authentifie = 0;
    char nom_utilisateur[LONGUEUR_NOM_UTILISATEUR];
    Utilisateur utilisateurs[MAX_UTILISATEURS];
    int nombre_utilisateurs;
    
    printf("[SERVEUR] Nouvelle connexion de %s:%d\n", 
           inet_ntoa(adresse_client.sin_addr), ntohs(adresse_client.sin_port));
    
    // Charger les utilisateurs
    nombre_utilisateurs = charger_utilisateurs(utilisateurs);
    if (nombre_utilisateurs == 0) {
        char* message_erreur = "Erreur: Aucun utilisateur dans la base";
        send(socket_client, message_erreur, strlen(message_erreur), 0);
        close(socket_client);
        return;
    }
    
    // PHASE D'AUTHENTIFICATION
    while (!authentifie) {
        memset(tampon, 0, TAILLE_TAMPON);
        int octets_recus = recv(socket_client, tampon, TAILLE_TAMPON, 0);
        
        if (octets_recus <= 0) {
            printf("[SERVEUR] Client déconnecté pendant auth\n");
            close(socket_client);
            return;
        }
        
        tampon[octets_recus] = '\0';
        
        if (strncmp(tampon, "AUTH:", 5) == 0) {
            char *identifiants = tampon + 5;
            char *utilisateur = strtok(identifiants, ":");
            char *mot_passe = strtok(NULL, ":");
            
            if (utilisateur != NULL && mot_passe != NULL) {
                strcpy(nom_utilisateur, utilisateur);
                
                if (authentifier_utilisateur(utilisateurs, nombre_utilisateurs, utilisateur, mot_passe)) {
                    authentifie = 1;
                    char* message_succes = "AUTH_SUCCESS: Authentification réussie! Envoyez un nom de répertoire";
                    send(socket_client, message_succes, strlen(message_succes), 0);
                    printf("[SERVEUR] %s authentifié\n", nom_utilisateur);
                } else {
                    char* message_erreur = "AUTH_FAILED: Identifiants incorrects";
                    send(socket_client, message_erreur, strlen(message_erreur), 0);
                    printf("[SERVEUR] Echec auth pour %s\n", utilisateur);
                }
            }
        } else {
            char* message_erreur = "Format: AUTH:nom_utilisateur:mot_de_passe";
            send(socket_client, message_erreur, strlen(message_erreur), 0);
        }
    }
    
    // BOUCLE DE SERVICE - LISTE DES FICHIERS
    int client_actif = 1;
    while (client_actif) {
        memset(tampon, 0, TAILLE_TAMPON);
        int octets_recus = recv(socket_client, tampon, TAILLE_TAMPON, 0);
        
        if (octets_recus > 0) {
            tampon[octets_recus] = '\0';
            printf("[SERVEUR] %s demande: %s\n", nom_utilisateur, tampon);
            
            // Vérifier si c'est QUITTER
            if (strcmp(tampon, "QUITTER") == 0) {
                printf("[SERVEUR] %s se déconnecte\n", nom_utilisateur);
                char* message_au_revoir = "Au revoir!";
                send(socket_client, message_au_revoir, strlen(message_au_revoir), 0);
                client_actif = 0;
            } 
            // SERVICE: Liste des fichiers du répertoire
            else {
                char liste_fichiers[TAILLE_TAMPON];
                lister_fichiers_repertoire(tampon, liste_fichiers);
                send(socket_client, liste_fichiers, strlen(liste_fichiers), 0);
                printf("[SERVEUR] Liste envoyée à %s pour: %s\n", nom_utilisateur, tampon);
            }
        } 
        else if (octets_recus == 0) {
            printf("[SERVEUR] %s déconnecté\n", nom_utilisateur);
            client_actif = 0;
        } 
        else {
            perror("[SERVEUR] Erreur réception");
            client_actif = 0;
        }
    }
    
    close(socket_client);
    printf("[SERVEUR] Connexion %s fermée\n\n", nom_utilisateur);
}

int main(int argc, char *argv[]) {
    int socket_serveur, socket_client;
    struct sockaddr_in adresse_serveur, adresse_client;
    socklen_t longueur_client;
    int port;
    
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <adresse> <port>\n", argv[0]);
        exit(1);
    }
    port = atoi(argv[2]);
    
    printf("=== SERVEUR TCP MULTICLIENT - SERVICE LISTE FICHIERS ===\n");
    
    // ÉTAPE 1: Créer les utilisateurs via terminal
    creer_utilisateurs();
    
    // ÉTAPE 2: Démarrer le serveur
    printf("=== DÉMARRAGE DU SERVEUR ===\n");
    printf("Service: Liste des fichiers d'un répertoire\n");
    printf("Adresse: %s, Port: %d\n\n", argv[1], port);
    
    // Configurer le handler pour les processus zombies
    signal(SIGCHLD, gestionnaire_sigchld);
    
    // Création du socket serveur
    socket_serveur = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_serveur < 0) {
        perror("[SERVEUR] Erreur création socket");
        exit(1);
    }
    
    int opt = 1;
    setsockopt(socket_serveur, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    // Configuration adresse serveur
    memset(&adresse_serveur, 0, sizeof(adresse_serveur));
    adresse_serveur.sin_family = AF_INET;
    adresse_serveur.sin_port = htons(port);
    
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
    
    // Enregistrement des infos
    FILE *fichier_info = fopen(FICHIER_INFO_SYSTEME, "w");
    if (fichier_info == NULL) {
        perror("[SERVEUR] Erreur création fichier info");
        close(socket_serveur);
        exit(1);
    }
    fprintf(fichier_info, "%s %d", argv[1], port);
    fclose(fichier_info);
    
    // Mise en écoute
    if (listen(socket_serveur, 5) < 0) {
        perror("[SERVEUR] Erreur listen");
        close(socket_serveur);
        remove(FICHIER_INFO_SYSTEME);
        exit(1);
    }
    
    printf("[SERVEUR] Serveur en écoute sur %s:%d\n", argv[1], port);
    printf("[SERVEUR] Prêt à lister les répertoires...\n\n");
    
    // BOUCLE PRINCIPALE - ACCEPTE MULTIPLES CLIENTS
    while (1) {
        longueur_client = sizeof(adresse_client);
        socket_client = accept(socket_serveur, (struct sockaddr*)&adresse_client, &longueur_client);
        
        if (socket_client < 0) {
            perror("[SERVEUR] Erreur accept");
            continue;
        }
        
        // Créer un processus fils pour chaque client
        pid_t pid = fork();
        
        if (pid == 0) {
            // PROCESSUS FILS
            close(socket_serveur);
            gerer_client(socket_client, adresse_client);
            exit(0);
        } else if (pid > 0) {
            // PROCESSUS PÈRE
            close(socket_client);
            printf("[SERVEUR] Nouveau processus (PID: %d) pour client\n", pid);
            printf("=================================\n\n");
        } else {
            perror("[SERVEUR] Erreur fork");
            close(socket_client);
        }
    }
    
    close(socket_serveur);
    remove(FICHIER_INFO_SYSTEME);
    return 0;
}