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

void creer_utilisateurs()
{
    int nombre_clients;
    char nom_utilisateur[LONGUEUR_NOM_UTILISATEUR];
    char mot_de_passe[LONGUEUR_MOT_PASSE];

    printf("=== CREATION DES UTILISATEURS ===\n");
    printf("Nombre de clients à ajouter: ");
    scanf("%d", &nombre_clients);
    getchar();

    FILE *fichier = fopen(FICHIER_UTILISATEURS, "w");
    if (fichier == NULL)
    {
        perror("Erreur création fichier utilisateurs");
        exit(1);
    }

    for (int i = 0; i < nombre_clients; i++)
    {
        printf("\n--- Client %d ---\n", i + 1);
        printf("Nom d'utilisateur: ");
        fgets(nom_utilisateur, LONGUEUR_NOM_UTILISATEUR, stdin);
        nom_utilisateur[strcspn(nom_utilisateur, "\n")] = 0;

        printf("Mot de passe: ");
        fgets(mot_de_passe, LONGUEUR_MOT_PASSE, stdin);
        mot_de_passe[strcspn(mot_de_passe, "\n")] = 0;

        fprintf(fichier, "%s:%s\n", nom_utilisateur, mot_de_passe);
        printf("Utilisateur '%s' ajouté\n", nom_utilisateur);
    }

    fclose(fichier);
    printf("\n %d utilisateurs créés\n\n", nombre_clients);
}

void envoyer_menu(int socket_client)
{
    char menu[TAILLE_TAMPON];
    snprintf(menu, TAILLE_TAMPON,
             "\n╔════════════════════════════════════════╗\n"
             "║    MENU DES SERVICES DISPONIBLES         ║\n"
             "╠══════════════════════════════════════════╣\n"
             "║ 1. Date et heure du serveur              ║\n"
             "║ 2. Liste des fichiers d'un répertoire    ║\n"
             "║ 3. Contenu d'un fichier                  ║\n"
             "║ 4. Durée de connexion                    ║\n"
             "║ 5. QUITTER - Se déconnecter              ║\n"
             "╚══════════════════════════════════════════╝\n"
             "Votre choix: ");
    send(socket_client, menu, strlen(menu), 0);
}

// Fonction pour relayer la requête vers un serveur spécialisé
int relayer_vers_serveur(int port, const char *requete, char *reponse)
{
    int socket_serveur;
    struct sockaddr_in adresse_serveur;

    // Créer socket
    socket_serveur = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_serveur < 0)
    {
        return -1;
    }

    // Configurer timeout de connexion
    struct timeval timeout;
    timeout.tv_sec = 2;
    timeout.tv_usec = 0;
    setsockopt(socket_serveur, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    setsockopt(socket_serveur, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

    // Configuration adresse serveur spécialisé
    memset(&adresse_serveur, 0, sizeof(adresse_serveur));
    adresse_serveur.sin_family = AF_INET;
    adresse_serveur.sin_port = htons(port);
    adresse_serveur.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Connexion au serveur spécialisé
    if (connect(socket_serveur, (struct sockaddr *)&adresse_serveur, sizeof(adresse_serveur)) < 0)
    {
        close(socket_serveur);
        return -1;
    }

    // Envoyer la requête
    if (send(socket_serveur, requete, strlen(requete), 0) < 0)
    {
        close(socket_serveur);
        return -1;
    }

    // Recevoir la réponse
    memset(reponse, 0, TAILLE_TAMPON);
    int octets_recus = recv(socket_serveur, reponse, TAILLE_TAMPON - 1, 0);
    if (octets_recus <= 0)
    {
        close(socket_serveur);
        return -1;
    }

    reponse[octets_recus] = '\0';
    close(socket_serveur);
    return 0;
}

void gestionnaire_sigchld(int sig)
{
    (void)sig;
    while (waitpid(-1, NULL, WNOHANG) > 0);
}

void gerer_client(int socket_client, struct sockaddr_in adresse_client) {
    char tampon[TAILLE_TAMPON];
    char nom_utilisateur[LONGUEUR_NOM_UTILISATEUR];
    Utilisateur utilisateurs[MAX_UTILISATEURS];
    int nombre_utilisateurs;
    int authentifie = 0;
    time_t debut_connexion = time(NULL);
    
    printf("[SERVEUR] Connexion de %s:%d\n", 
           inet_ntoa(adresse_client.sin_addr), ntohs(adresse_client.sin_port));
    
    nombre_utilisateurs = charger_utilisateurs(utilisateurs);
    if (nombre_utilisateurs == 0) {
        send(socket_client, "Erreur: Aucun utilisateur", 26, 0);
        close(socket_client);
        return;
    }
    
    // AUTHENTIFICATION
    while (!authentifie) {
        memset(tampon, 0, TAILLE_TAMPON);
        int octets = recv(socket_client, tampon, TAILLE_TAMPON, 0);
        if (octets <= 0) {
            close(socket_client);
            return;
        }
        tampon[octets] = '\0';
        
        if (strncmp(tampon, "AUTH:", 5) == 0) {
            char *identifiants = tampon + 5;
            char *utilisateur = strtok(identifiants, ":");
            char *mot_passe = strtok(NULL, ":");
            
            if (utilisateur && mot_passe) {
                strcpy(nom_utilisateur, utilisateur);
                if (authentifier_utilisateur(utilisateurs, nombre_utilisateurs, utilisateur, mot_passe)) {
                    authentifie = 1;
                    send(socket_client, "AUTH_SUCCESS", 12, 0);
                    printf("[SERVEUR] %s authentifié\n", nom_utilisateur);
                } else {
                    send(socket_client, "AUTH_FAILED", 11, 0);
                    printf("[SERVEUR] Échec auth pour %s\n", utilisateur);
                }
            }
        }
    }
    
    // BOUCLE DE SERVICE
    int actif = 1;
    while (actif) {
        envoyer_menu(socket_client);
        
        memset(tampon, 0, TAILLE_TAMPON);
        int octets = recv(socket_client, tampon, TAILLE_TAMPON, 0);
        if (octets <= 0) {
            printf("[SERVEUR] %s déconnecté (perte connexion)\n", nom_utilisateur);
            break;
        }
        tampon[octets] = '\0';
        
        printf("[SERVEUR] %s choisit: %s\n", nom_utilisateur, tampon);
        
        char reponse[TAILLE_TAMPON];
        int port_cible = 0;
        char requete_service[TAILLE_TAMPON];
        
        if (strcmp(tampon, "1") == 0) {
            // ===== SERVICE 1: DATE ET HEURE =====
            port_cible = PORT_DATE;
            printf("[SERVEUR] → Redirection vers service DATE (port %d)\n", port_cible);
            
            if (relayer_vers_serveur(port_cible, "GET_DATE", reponse) == 0) {
                send(socket_client, reponse, strlen(reponse), 0);
                printf("[SERVEUR] Date envoyée à %s\n", nom_utilisateur);
            } else {
                strcpy(reponse, "⚠️ Service DATE indisponible");
                send(socket_client, reponse, strlen(reponse), 0);
                printf("[SERVEUR] Service DATE indisponible\n");
            }
            
        } else if (strcmp(tampon, "2") == 0) {
            // ===== SERVICE 2: LISTE FICHIERS =====
            port_cible = PORT_FICHIERS;
            printf("[SERVEUR] → Redirection vers service FICHIERS (port %d)\n", port_cible);
            
            // Demander le répertoire au client
            send(socket_client, "PROMPT:Entrez le répertoire:", 29, 0);
            
            // Recevoir le répertoire
            memset(tampon, 0, TAILLE_TAMPON);
            octets = recv(socket_client, tampon, TAILLE_TAMPON, 0);
            if (octets > 0) {
                tampon[octets] = '\0';
                
                // Nettoyer le chemin (supprimer espaces/newlines)
                tampon[strcspn(tampon, "\r\n")] = 0;
                
                printf("[SERVEUR] Répertoire demandé: '%s'\n", tampon);
                
                // Envoyer directement le chemin au serveur spécialisé (SANS guillemets)
                snprintf(requete_service, TAILLE_TAMPON, "%s", tampon);
                
                if (relayer_vers_serveur(port_cible, requete_service, reponse) == 0) {
                    send(socket_client, reponse, strlen(reponse), 0);
                    printf("[SERVEUR] Liste fichiers envoyée à %s\n", nom_utilisateur);
                } else {
                    strcpy(reponse, "⚠️ Service FICHIERS indisponible");
                    send(socket_client, reponse, strlen(reponse), 0);
                    printf("[SERVEUR] Service FICHIERS indisponible\n");
                }
            } else {
                printf("[SERVEUR] Erreur réception répertoire\n");
            }
            
        } else if (strcmp(tampon, "3") == 0) {
            // ===== SERVICE 3: CONTENU FICHIER =====
            port_cible = PORT_CONTENU;
            printf("[SERVEUR] → Redirection vers service CONTENU (port %d)\n", port_cible);
            
            // Demander le fichier au client
            send(socket_client, "PROMPT:Entrez le fichier:", 26, 0);
            
            // Recevoir le fichier
            memset(tampon, 0, TAILLE_TAMPON);
            octets = recv(socket_client, tampon, TAILLE_TAMPON, 0);
            if (octets > 0) {
                tampon[octets] = '\0';
                
                // Nettoyer le chemin (supprimer espaces/newlines)
                tampon[strcspn(tampon, "\r\n")] = 0;
                
                printf("[SERVEUR] Fichier demandé: '%s'\n", tampon);
                
                // Envoyer directement le chemin au serveur spécialisé (SANS guillemets)
                snprintf(requete_service, TAILLE_TAMPON, "%s", tampon);
                
                if (relayer_vers_serveur(port_cible, requete_service, reponse) == 0) {
                    send(socket_client, reponse, strlen(reponse), 0);
                    printf("[SERVEUR] Contenu fichier envoyé à %s\n", nom_utilisateur);
                } else {
                    strcpy(reponse, " Service CONTENU indisponible");
                    send(socket_client, reponse, strlen(reponse), 0);
                    printf("[SERVEUR] Service CONTENU indisponible\n");
                }
            } else {
                printf("[SERVEUR] Erreur réception fichier\n");
            }
            
        } else if (strcmp(tampon, "4") == 0) {
            // ===== SERVICE 4: DURÉE DE CONNEXION =====
            port_cible = PORT_STATS;
            printf("[SERVEUR] → Redirection vers service STATS (port %d)\n", port_cible);
            
            // Calculer la durée de connexion
            time_t courant = time(NULL);
            double temps_ecoule = difftime(courant, debut_connexion);
            snprintf(requete_service, TAILLE_TAMPON, "TIME %.0f", temps_ecoule);
            
            printf("[SERVEUR] Durée connexion: %.0f secondes\n", temps_ecoule);
            
            if (relayer_vers_serveur(port_cible, requete_service, reponse) == 0) {
                send(socket_client, reponse, strlen(reponse), 0);
                printf("[SERVEUR] Stats envoyées à %s\n", nom_utilisateur);
            } else {
                strcpy(reponse, "⚠️ Service STATS indisponible");
                send(socket_client, reponse, strlen(reponse), 0);
                printf("[SERVEUR] Service STATS indisponible\n");
            }
            
        } else if (strcmp(tampon, "5") == 0 || strcmp(tampon, "QUITTER") == 0) {
            // ===== SERVICE 5: DÉCONNEXION =====
            printf("[SERVEUR] %s demande la déconnexion\n", nom_utilisateur);
            send(socket_client, "QUIT:Au revoir!", 15, 0);
            actif = 0;
            
        } else {
            // ===== CHOIX INVALIDE =====
            printf("[SERVEUR] Choix invalide de %s: '%s'\n", nom_utilisateur, tampon);
            send(socket_client, "ERROR:Choix invalide (1-5)", 27, 0);
        }
        
        // Petite pause pour éviter les conflits de synchronisation
        usleep(10000); // 10ms
    }
    
    close(socket_client);
    printf("[SERVEUR] ═══ %s déconnecté ═══\n\n", nom_utilisateur);
}

int main(int argc, char *argv[])
{
    int socket_proxy, socket_client;
    struct sockaddr_in adresse_proxy, adresse_client;
    socklen_t longueur_client;
    char adresse[100];
    int port;

    if (argc != 3)
    {
        fprintf(stderr, "Usage: %s <adresse> <port>\n", argv[0]);
        fprintf(stderr, "Exemple: %s 127.0.0.1 8080\n", argv[0]);
        exit(1);
    }

    strcpy(adresse, argv[1]);
    port = atoi(argv[2]);

    printf("╔══════════════════════════════════════════════════╗\n");
    printf("║     SERVEUR PRINCIPAL - SYSTÈME MULTISERVICE     ║\n");
    printf("╚══════════════════════════════════════════════════╝\n\n");

    creer_utilisateurs();
    signal(SIGINT, gestionnaire_signal);
    signal(SIGTERM, gestionnaire_signal);
    enregistrer_mon_pid();
    printf("=== DÉMARRAGE DU SERVEUR PRINCIPAL ===\n");
    printf("Adresse: %s, Port: %d\n", adresse, port);
    printf("Services:\n");
    printf("  1. Date/Heure → Port %d\n", PORT_DATE);
    printf("  2. Liste fichiers → Port %d\n", PORT_FICHIERS);
    printf("  3. Contenu fichier → Port %d\n", PORT_CONTENU);
    printf("  4. Statistiques → Port %d\n\n", PORT_STATS);

    signal(SIGCHLD, gestionnaire_sigchld);

    socket_proxy = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_proxy < 0)
    {
        perror("[SERVEUR] Erreur création socket");
        exit(1);
    }

    int opt = 1;
    setsockopt(socket_proxy, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    memset(&adresse_proxy, 0, sizeof(adresse_proxy));
    adresse_proxy.sin_family = AF_INET;
    adresse_proxy.sin_port = htons(port);

    if (inet_pton(AF_INET, adresse, &adresse_proxy.sin_addr) <= 0)
    {
        perror("[SERVEUR] Adresse IP invalide");
        close(socket_proxy);
        exit(1);
    }

    if (bind(socket_proxy, (struct sockaddr *)&adresse_proxy, sizeof(adresse_proxy)) < 0)
    {
        perror("[SERVEUR] Erreur bind");
        close(socket_proxy);
        exit(1);
    }

    // Enregistrer les infos du serveur
    FILE *fichier_info = fopen(FICHIER_INFO_SYSTEME, "w");
    if (fichier_info == NULL)
    {
        perror("[SERVEUR] Erreur création fichier info");
        close(socket_proxy);
        exit(1);
    }
    fprintf(fichier_info, "%s %d", adresse, port);
    fclose(fichier_info);
    printf("[SERVEUR] Infos enregistrées dans %s\n", FICHIER_INFO_SYSTEME);

    if (listen(socket_proxy, 5) < 0)
    {
        perror("[SERVEUR] Erreur listen");
        close(socket_proxy);
        remove(FICHIER_INFO_SYSTEME);
        exit(1);
    }

    printf("[SERVEUR] En écoute sur %s:%d\n\n", adresse, port);

    while (1)
    {
        longueur_client = sizeof(adresse_client);
        socket_client = accept(socket_proxy, (struct sockaddr *)&adresse_client, &longueur_client);

        if (socket_client < 0)
        {
            perror("[SERVEUR] Erreur accept");
            continue;
        }

        if (fork() == 0)
        {
            close(socket_proxy);
            gerer_client(socket_client, adresse_client);
            exit(0);
        }
        close(socket_client);
    }

    close(socket_proxy);
    remove(FICHIER_INFO_SYSTEME);
    desenregistrer_mon_pid();
    return 0;
}