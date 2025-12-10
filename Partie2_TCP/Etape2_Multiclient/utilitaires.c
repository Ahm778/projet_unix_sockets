#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config_systeme.h"

// Charger les utilisateurs depuis le fichier
int charger_utilisateurs(Utilisateur utilisateurs[]) {
    FILE *fichier = fopen(FICHIER_UTILISATEURS, "r");
    if (fichier == NULL) {
        printf("[AUTH] Fichier %s non trouvé.\n", FICHIER_UTILISATEURS);
        return 0;
    }
    
    int nombre = 0;
    char ligne[TAILLE_TAMPON];
    
    while (fgets(ligne, sizeof(ligne), fichier) && nombre < MAX_UTILISATEURS) {
        // Supprimer le saut de ligne
        ligne[strcspn(ligne, "\n")] = 0;
        
        // Séparer nom_utilisateur et mot_de_passe
        char *token = strtok(ligne, ":");
        if (token != NULL) {
            strcpy(utilisateurs[nombre].nom_utilisateur, token);
            
            token = strtok(NULL, ":");
            if (token != NULL) {
                strcpy(utilisateurs[nombre].mot_de_passe, token);
                nombre++;
            }
        }
    }
    
    fclose(fichier);
    printf("[AUTH] %d utilisateurs chargés\n", nombre);
    return nombre;
}

// Authentifier un utilisateur
int authentifier_utilisateur(Utilisateur utilisateurs[], int nombre_utilisateurs, 
                            char *nom_utilisateur, char *mot_de_passe) {
    for (int i = 0; i < nombre_utilisateurs; i++) {
        if (strcmp(utilisateurs[i].nom_utilisateur, nom_utilisateur) == 0 && 
            strcmp(utilisateurs[i].mot_de_passe, mot_de_passe) == 0) {
            return 1; // Authentification réussie
        }
    }
    return 0; // Échec d'authentification
}