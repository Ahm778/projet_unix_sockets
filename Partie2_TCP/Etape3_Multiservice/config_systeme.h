#ifndef CONFIG_SYSTEME_H
#define CONFIG_SYSTEME_H

#define TAILLE_TAMPON 1024
#define FICHIER_INFO_SYSTEME "infos_serveur_systeme.txt"
#define FICHIER_UTILISATEURS "utilisateurs.txt"
#define FICHIER_PIDS_SERVEURS "pids_serveurs"
#define MAX_UTILISATEURS 100
#define LONGUEUR_NOM_UTILISATEUR 50
#define LONGUEUR_MOT_PASSE 50

// Ports des serveurs spécialisés
#define PORT_PRINCIPAL 8080 
#define PORT_DATE 8081
#define PORT_FICHIERS 8082
#define PORT_CONTENU 8083
#define PORT_STATS 8084

typedef struct {
    char nom_utilisateur[LONGUEUR_NOM_UTILISATEUR];
    char mot_de_passe[LONGUEUR_MOT_PASSE];
} Utilisateur;

int charger_utilisateurs(Utilisateur utilisateurs[]);
int authentifier_utilisateur(Utilisateur utilisateurs[], int nombre_utilisateurs, 
                             char *nom_utilisateur, char *mot_de_passe);

extern void enregistrer_mon_pid(void);
extern void desenregistrer_mon_pid(void);
extern void arreter_tous_serveurs(void);
extern void gestionnaire_signal(int sig);

#endif