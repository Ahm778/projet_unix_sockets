#ifndef CONFIG_SYSTEME_H
#define CONFIG_SYSTEME_H

#define TAILLE_TAMPON 1024
#define FICHIER_INFO_SYSTEME "infos_serveur_systeme.txt"
#define FICHIER_UTILISATEURS "utilisateurs.txt"
#define MAX_UTILISATEURS 100
#define LONGUEUR_NOM_UTILISATEUR 50
#define LONGUEUR_MOT_PASSE 50

// Structure pour stocker les informations d'un utilisateur
typedef struct {
    char nom_utilisateur[LONGUEUR_NOM_UTILISATEUR];
    char mot_de_passe[LONGUEUR_MOT_PASSE];
} Utilisateur;

// Prototypes des fonctions d'authentification
int charger_utilisateurs(Utilisateur utilisateurs[]);
int authentifier_utilisateur(Utilisateur utilisateurs[], int nombre_utilisateurs, 
                             char *nom_utilisateur, char *mot_de_passe);

#endif