#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <fcntl.h>
#include <sys/stat.h>
#include "config_systeme.h"

void enregistrer_mon_pid() {
    // Utiliser un verrou fichier pour éviter les conflits
    FILE *fichier = fopen(FICHIER_PIDS_SERVEURS, "a");
    if (fichier == NULL) {
        perror("Erreur ouverture fichier PIDs");
        return;
    }
    
    // S'assurer que le PID est bien écrit
    fprintf(fichier, "%d\n", getpid());
    fflush(fichier); // Forcer l'écriture
    fclose(fichier);
    
    printf("[PID %d] Serveur démarré et enregistré dans %s\n", getpid(), FICHIER_PIDS_SERVEURS);
}

void desenregistrer_mon_pid() {
    FILE *fichier = fopen(FICHIER_PIDS_SERVEURS, "r");
    if (fichier == NULL) {
        printf("[PID %d] Fichier PIDs déjà supprimé\n", getpid());
        return;
    }
    
    FILE *temp = fopen("pids_temp", "w");
    if (temp == NULL) {
        fclose(fichier);
        return;
    }
    
    pid_t pid_courant;
    int trouve = 0;
    while (fscanf(fichier, "%d", &pid_courant) == 1) {
        if (pid_courant != getpid()) {
            fprintf(temp, "%d\n", pid_courant);
        } else {
            trouve = 1;
        }
    }
    
    fclose(fichier);
    fclose(temp);
    
    if (trouve) {
        remove(FICHIER_PIDS_SERVEURS);
        rename("pids_temp", FICHIER_PIDS_SERVEURS);
        printf("[PID %d] Retiré du fichier PIDs\n", getpid());
    } else {
        remove("pids_temp");
    }
}

void arreter_tous_serveurs() {
    FILE *fichier = fopen(FICHIER_PIDS_SERVEURS, "r");
    if (fichier == NULL) {
        printf("Aucun serveur enregistré\n");
        return;
    }
    
    pid_t pid;
    printf("\n=== ARRÊT DE TOUS LES SERVEURS ===\n");
    
    while (fscanf(fichier, "%d", &pid) == 1) {
        if (pid != getpid()) {
            kill(pid, SIGTERM);
            printf(" Signal envoyé au PID %d\n", pid);
        }
    }
    
    fclose(fichier);
    
    // SUPPRESSION du fichier
    if (remove(FICHIER_PIDS_SERVEURS) == 0) {
        printf(" Fichier pids_serveurs supprimé\n");
    } else {
        printf(" Impossible de supprimer pids_serveurs\n");
    }
    
    printf("Tous les serveurs arrêtés\n");
}

// Gestionnaire de signal
void gestionnaire_signal(int sig) {
    (void)sig;
    printf("\n[PID %d] Réception du signal\n", getpid());
    
    if (getpid() == getppid() + 1) { // Le serveur principal
        arreter_tous_serveurs();
    }
    
    desenregistrer_mon_pid();
    exit(0);
}