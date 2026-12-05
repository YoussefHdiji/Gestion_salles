#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MAX_SALLES 30
#define MAX_RESERVATIONS 500
#define MAX_NOM 80
#define MAX_DATE 11
#define MAX_HEURE 6
#define MAX_EQUIPEMENTS 160


typedef struct {
    int id;
    char nom[MAX_NOM];
    int capacite;
    double tarif_horaire;
    char equipements[MAX_EQUIPEMENTS];
} Salle;
typedef struct {
    int id;
    char client[MAX_NOM];
    int salle_id;
    char date[MAX_DATE];
    char heure_debut[MAX_HEURE];
    char heure_fin[MAX_HEURE];
    int nombre_personnes;
    int statut;
    double montant;
} Reservation;

Salle salles[MAX_SALLES];
Reservation reservations[MAX_RESERVATIONS];
int nb_salles = 0;
int nb_reservations = 0;
int prochain_id = 1;



void lire_chaine(const char *message, char *dest, int taille) {
    printf("%s", message);
    if (fgets(dest, taille, stdin) == NULL) {
        dest[0] = '\0';
        return;
    }
    dest[strcspn(dest, "\n")] = '\0';
}
int lire_entier(const char *message, int min, int max) {
    char ligne[100], extra;
    int valeur;
    while (1) {
        printf("%s", message);
        if (!fgets(ligne, sizeof(ligne), stdin)) return min;
        if (sscanf(ligne, " %d %c", &valeur, &extra) == 1 &&
            valeur >= min && valeur <= max)
            return valeur;
        printf("Valeur invalide. Entrez un nombre entre %d et %d.\n", min, max);
    }
}
double lire_reel(const char *message, double min, double max) {
    char ligne[100], extra;
    double valeur;
    while (1) {
        printf("%s", message);
        if (!fgets(ligne, sizeof(ligne), stdin)) return min;
        if (sscanf(ligne, " %lf %c", &valeur, &extra) == 1 &&
            valeur >= min && valeur <= max)
            return valeur;
        printf("Valeur invalide. Entrez un montant entre %.2f et %.2f.\n", min, max);
    }
}
Salle *trouver_salle(int id) {
    for (int i = 0; i < nb_salles; i++)
        if (salles[i].id == id) return &salles[i];
    return NULL;
}
Reservation *trouver_reservation(int id) {
    for (int i = 0; i < nb_reservations; i++)
        if (reservations[i].id == id) return &reservations[i];
    return NULL;
}
int conversion(const char *heure) {
    int h, m;
    char extra;
    if (sscanf(heure, "%d:%d%c", &h, &m, &extra) != 2) return -1;
    if (h < 0 || h > 23 || m < 0 || m > 59) return -1;
    return h * 60 + m;
}
int date_valide(const char *date) {
    int a, m, j;
    char extra;
    if (sscanf(date, "%4d-%2d-%2d%c", &a, &m, &j, &extra) != 3)
        return 0;
    return a >= 2020 && m >= 1 && m <= 12 && j >= 1 && j <= 31;
}
int duree_heures(const char *debut, const char *fin) {
    int d = conversion(debut);
    int f = conversion(fin);
    if (d < 0 || f < 0 || f <= d) return 0;
    return f - d;
}





void sauvegarder_salles(void) {
    FILE *f = fopen("salles.txt", "w");
    if (!f) {
        printf("Erreur: impossible de sauvegarder salles.txt\n");
        return;
    }
    for (int i = 0; i < nb_salles; i++)
        fprintf(f, "%d|%s|%d|%.2f|%s\n", salles[i].id, salles[i].nom,
                salles[i].capacite, salles[i].tarif_horaire,
                salles[i].equipements);
    fclose(f);
}
void sauvegarder_reservations(void) {
    FILE *f = fopen("reservations.txt", "w");
    if (!f) {
        printf("Erreur: impossible de sauvegarder reservations.txt\n");
        return;
    }
    for (int i = 0; i < nb_reservations; i++) {
        Reservation r = reservations[i];
        fprintf(f, "%d|%s|%d|%s|%s|%s|%d|%d|%.2f\n",
                r.id, r.client, r.salle_id, r.date, r.heure_debut,
                r.heure_fin, r.nombre_personnes, r.statut, r.montant);
    }
    fclose(f);
}
void charger_salles(void) {
    FILE *f = fopen("salles.txt", "r");
    if (f) {
        char ligne[500];
        while (fgets(ligne, sizeof(ligne), f) && nb_salles < MAX_SALLES) {
            Salle s;
            if (sscanf(ligne, "%d|%79[^|]|%d|%lf|%159[^\n]",
                       &s.id, s.nom, &s.capacite, &s.tarif_horaire,
                       s.equipements) == 5)
                salles[nb_salles++] = s;
        }
        fclose(f);
    }
}
void charger_reservations(void) {
    FILE *f = fopen("reservations.txt", "r");
    if (!f) return;
    char ligne[500];
    while (fgets(ligne, sizeof(ligne), f) &&
           nb_reservations < MAX_RESERVATIONS) {
        Reservation r;
        if (sscanf(ligne, "%d|%79[^|]|%d|%10[^|]|%5[^|]|%5[^|]|%d|%d|%lf",
                   &r.id, r.client, &r.salle_id, r.date, r.heure_debut,
                   r.heure_fin, &r.nombre_personnes, &r.statut,
                   &r.montant) == 9) {
            reservations[nb_reservations++] = r;
            if (r.id >= prochain_id) prochain_id = r.id + 1;
        }
    }
    fclose(f);
}






int reservation_en_conflit(int salle_id, const char *date,const char *debut, const char *fin,int id_a_ignorer);

void afficher_salles(void) {
    printf("\n---------------- LISTE DES SALLES ----------------\n");
    printf("%-4s %-22s %-10s %-12s %s\n",
           "ID", "Nom", "Capacite", "Tarif/h", "Equipements");
    for (int i = 0; i < nb_salles; i++)
        printf("%-4d %-22s %-10d %-12.2f %s\n",
               salles[i].id, salles[i].nom, salles[i].capacite,
               salles[i].tarif_horaire, salles[i].equipements);
}
void ajouter_salle(void) {
    if (nb_salles >= MAX_SALLES) {
        printf("Nombre maximum de salles atteint.\n");
        return;
    }
    Salle s;
    s.id = 1;
    for (int i = 0; i < nb_salles; i++)
        if (salles[i].id >= s.id) s.id = salles[i].id + 1;

    lire_chaine("Nom de la salle: ", s.nom, sizeof(s.nom));
    s.capacite = lire_entier("Capacite maximale: ", 1, 1000);
    s.tarif_horaire = lire_reel("Tarif par heure (DT): ", 0, 100000);
    lire_chaine("Equipements: ", s.equipements, sizeof(s.equipements));

    salles[nb_salles++] = s;
    sauvegarder_salles();
    printf("Salle (ID %d) ajoutee.\n", s.id);
}
void modifier_tarif(void) {
    afficher_salles();
    int id = lire_entier("ID de la salle a modifier: ", 1, 100000);
    Salle *s = trouver_salle(id);
    if (!s) {
        printf("Salle introuvable.\n");
        return;
    }
    s->tarif_horaire = lire_reel("Nouveau tarif horaire (DT): ", 0, 100000);
    sauvegarder_salles();
    printf("Tarif mis a jour.\n");
}
void disponibilite(void) {
    char date[MAX_DATE], debut[MAX_HEURE], fin[MAX_HEURE];
    lire_chaine("Date (AAAA-MM-JJ): ", date, sizeof(date));
    lire_chaine("Heure de debut (HH:MM): ", debut, sizeof(debut));
    lire_chaine("Heure de fin (HH:MM): ", fin, sizeof(fin));

    if (!date_valide(date) || duree_heures(debut, fin) == 0) {
        printf("Date ou horaires invalides.\n");
        return;
    }
    printf("\nSalles disponibles le %s entre %s et %s:\n", date, debut, fin);
    int libres = 0;
    for (int i = 0; i < nb_salles; i++) {
        if (!reservation_en_conflit(salles[i].id, date, debut, fin, -1)) {
            printf("- %s | capacite %d | %.2f DT/heure\n",
                   salles[i].nom, salles[i].capacite,
                   salles[i].tarif_horaire);
            libres++;
        }
    }
    if (!libres) printf("Aucune salle libre sur cette periode.\n");
}





int reservation_en_conflit(int salle_id, const char *date,const char *debut, const char *fin,int id_a_ignorer) {
    int nouveau_debut = conversion(debut);
    int nouveau_fin = conversion(fin);

    for (int i = 0; i < nb_reservations; i++) {
        Reservation r = reservations[i];
        if (r.statut == 0 || r.salle_id != salle_id ||
            strcmp(r.date, date) != 0 || r.id == id_a_ignorer)
            continue;

        int ancien_debut = conversion(r.heure_debut);
        int ancien_fin = conversion(r.heure_fin);
        if (nouveau_debut < ancien_fin && ancien_debut < nouveau_fin)
            return 1;
    }
    return 0;
}
double calculer_montant(Salle *s, int duree_minutes) {
    return s->tarif_horaire * ((double)duree_minutes / 60.0);
}





void afficher_reservation(Reservation r) {
    printf("ID: %d | Client: %s | Salle: %d | Date: %s | %s-%s | "
           "Personnes: %d | %s | Montant: %.2f DT\n",
           r.id, r.client, r.salle_id, r.date, r.heure_debut, r.heure_fin,
           r.nombre_personnes, r.statut ? "ACTIVE" : "ANNULEE", r.montant);
}
void creer_reservation(void) {
    if (nb_reservations >= MAX_RESERVATIONS) {
        printf("Limite de reservations atteinte.\n");
        return;
    }
    if (nb_salles == 0) {
        printf("Aucune salle disponible.\n");
        return;
    }

    Reservation r;
    r.id = prochain_id++;
    r.statut = 1;

    lire_chaine("Nom du client: ", r.client, sizeof(r.client));
    if (strlen(r.client) == 0) {
        printf("Le nom du client est obligatoire.\n");
        prochain_id--;
        return;
    }

    afficher_salles();
    r.salle_id = lire_entier("ID de la salle: ", 1, 100000);
    Salle *s = trouver_salle(r.salle_id);
    if (!s) {
        printf("Salle inexistante.\n");
        prochain_id--;
        return;
    }

    lire_chaine("Date (AAAA-MM-JJ): ", r.date, sizeof(r.date));
    if (!date_valide(r.date)) {
        printf("Format de date invalide. Exemple: 2026-12-05\n");
        prochain_id--;
        return;
    }

    lire_chaine("Heure de debut (HH:MM): ", r.heure_debut,sizeof(r.heure_debut));
    lire_chaine("Heure de fin (HH:MM): ", r.heure_fin, sizeof(r.heure_fin));

    int duree = int lire_entier("La duree de votre reservation(en H): ", 1, 8);
    if (duree == 0) {
        printf("Heures invalides: l'heure de fin doit etre apres le debut.\n");
        prochain_id--;
        return;
    }

    r.nombre_personnes = lire_entier("Nombre de personnes: ", 1, 1000);
    if (r.nombre_personnes > s->capacite) {
        printf("Reservation refusee: capacite de la salle = %d personnes.\n",
               s->capacite);
        prochain_id--;
        return;
    }

    if (reservation_en_conflit(r.salle_id, r.date, r.heure_debut,
                               r.heure_fin, -1)) {
        printf("Reservation refusee: cette salle est deja reservee "
               "pendant une partie de cette periode.\n");
        prochain_id--;
        return;
    }

    r.montant = calculer_montant(s, duree);
    printf("\nRecapitulatif: %s, salle %s, duree %.2f h, prix %.2f DT\n",
           r.client, s->nom, duree / 60.0, r.montant);
    if (lire_entier("Confirmer? (1=Oui, 0=Non): ", 0, 1) == 0) {
        printf("Reservation abandonnee.\n");
        prochain_id--;
        return;
    }

    reservations[nb_reservations++] = r;
    sauvegarder_reservations();
    printf("Reservation creee avec succes. Numero: %d\n", r.id);
}
void afficher_toutes_reservations(void) {
    printf("\n---------------- RESERVATIONS ----------------\n");
    if (nb_reservations == 0) {
        printf("Aucune reservation.\n");
        return;
    }
    for (int i = 0; i < nb_reservations; i++)
        afficher_reservation(reservations[i]);
}
void annuler_reservation(void) {
    int id = lire_entier("Numero de reservation a annuler: ", 1, 1000000);
    Reservation *r = trouver_reservation(id);
    if (!r) {
        printf("Reservation introuvable.\n");
        return;
    }
    if (!r->statut) {
        printf("Cette reservation est deja annulee.\n");
        return;
    }
    r->statut = 0;
    sauvegarder_reservations();
    printf("Reservation %d annulee.\n", id);
}
void rechercher_reservation(void) {
    char recherche[MAX_NOM];
    lire_chaine("Nom du client (ou numero d'ID): ", recherche,
                sizeof(recherche));
    int trouve = 0;
    for (int i = 0; i < nb_reservations; i++) {
        char id_texte[20];
        sprintf(id_texte, "%d", reservations[i].id);
        if (strstr(reservations[i].client, recherche) != NULL ||strcmp(id_texte, recherche) == 0) {
            afficher_reservation(reservations[i]);
            trouve = 1;
        }
    }
    if (trouve == 0) printf("Aucun resultat.\n");
}




void generer_facture(void) {
    int id = lire_entier("Numero de reservation pour la facture: ", 1, 1000000);
    Reservation *r = trouver_reservation(id);
    if (!r || !r->statut) {
        printf("Reservation active introuvable.\n");
        return;
    }
    Salle *s = trouver_salle(r->salle_id);
    int duree = duree_heures(r->heure_debut, r->heure_fin);

    FILE *f = fopen("factures.txt", "a");
    if (!f) {
        printf("Impossible d'ouvrir factures.txt\n");
        return;
    }
    fprintf(f, "========== FACTURE ==========\n");
    fprintf(f, "Facture pour reservation: %d\nClient: %s\n",
            r->id, r->client);
    fprintf(f, "Salle: %s (ID %d)\nDate: %s\nHoraire: %s - %s\n",
            s ? s->nom : "Inconnue", r->salle_id, r->date,
            r->heure_debut, r->heure_fin);
    fprintf(f, "Duree: %.2f heure(s)\nMontant: %.2f DT\n\n",
            duree / 60.0, r->montant);
    fclose(f);

    printf("\n========== FACTURE ==========\n");
    printf("Client: %s\nSalle: %s\nDate: %s\n",
           r->client, s ? s->nom : "Inconnue", r->date);
    printf("Horaire: %s - %s\nDuree: %.2f heure(s)\n",
           r->heure_debut, r->heure_fin, duree / 60.0);
    printf("TOTAL A PAYER: %.2f DT\n", r->montant);
    printf("Facture ajoutee dans factures.txt\n");
}





void afficher_menu(void) {
    printf("\n============================================\n");
    printf("   SYSTEME DE GESTION DE RESERVATIONS\n");
    printf("============================================\n");
    printf("1. Afficher les salles\n");
    printf("2. Ajouter une salle\n");
    printf("3. Modifier le tarif d'une salle\n");
    printf("4. Creer une reservation\n");
    printf("5. Afficher toutes les reservations\n");
    printf("6. Annuler une reservation\n");
    printf("7. Generer une facture\n");
    printf("8. Sauvegarder les donnees\n");
    printf("9. Rechercher une reservation\n");
    printf("0. Quitter\n");
}
int main(void) {
    charger_salles();
    charger_reservations();

    printf("Bienvenue! %d salle(s) et %d reservation(s) chargee(s).\n",
           nb_salles, nb_reservations);

    int choix;
    do {
        afficher_menu();
        choix = lire_entier("Votre choix: ", 0, 9);

        switch (choix) {
            case 1: afficher_salles(); break;
            case 2: ajouter_salle(); break;
            case 3: modifier_tarif(); break;
            case 4: creer_reservation(); break;
            case 5: afficher_toutes_reservations(); break;
            case 6: annuler_reservation(); break;
            case 7: generer_facture(); break;
            case 8:
                sauvegarder_salles();
                sauvegarder_reservations();
                printf("Toutes les donnees ont ete sauvegardees.\n");
                break;
            case 9: rechercher_reservation(); break;
            case 0:
                sauvegarder_salles();
                sauvegarder_reservations();
                printf("Donnees sauvegardees. Au revoir!\n");
                break;
        }
    } while (choix != 0);
    return 0;
}
