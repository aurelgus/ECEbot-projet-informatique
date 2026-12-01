#ifndef SIMULATION_H
#define SIMULATION_H

#include <stdbool.h>

#define LIGNES 15
#define COLONNES 25
#define CAPACITE_ROBOT 3

// Constantes batterie
#define BATTERIE_MAX_DRONE 60
#define BATTERIE_MAX_ROBOT 50
#define RECHARGE_PAR_ACTION 15

// Types de cases sur la grille
typedef enum {
    CASE_LIBRE = 0,
    CASE_OBSTACLE_FORET,
    CASE_OBSTACLE_EAU,
    CASE_CENTRE_COLLECTE,
    CASE_STATION_RECHARGE,
    CASE_POSTE_TECHNICIEN,
    CASE_DECHET_CACHE,
    CASE_DECHET_DETECTE
} TypeCase;

// Types de déchets
typedef enum {
    DECHET_AUCUN = 0,
    DECHET_PLASTIQUE,
    DECHET_METAL,
    DECHET_VERRE
} TypeDechet;

// Coordonnées sur la grille
typedef struct {
    int x; // Colonne
    int y; // Ligne
} Position;

// Statistiques par type de déchet
typedef struct {
    int detectes[4]; // Indexés par TypeDechet (1=Plastique, 2=Métal, 3=Verre)
    int recycles[4];
} StatsDechets;

// État du technicien de dépannage
typedef enum {
    TECH_INACTIF = 0,      // Au poste de garde
    TECH_VERS_UNITE,       // En route vers l'unité en panne
    TECH_VERS_RECHARGE,    // Transporte l'unité vers la borne/centre le plus proche
    TECH_RETOUR_POSTE      // Retourne à sa case dédiée
} EtatTechnicien;

// État complet de la simulation (Moteur)
typedef struct {
    TypeCase grille[LIGNES][COLONNES];
    TypeDechet types_dechets[LIGNES][COLONNES];

    Position drone;
    Position robot;

    // Technicien et sa case dédiée
    Position poste_technicien;
    Position technicien;
    EtatTechnicien etat_tech;
    int cible_depannage;        // 0 = aucune, 1 = drone, 2 = robot
    Position destination_tech;  // Cible actuelle du technicien (unité ou borne/centre)

    int batterie_drone;
    int batterie_robot;

    int charge_robot;       // Nombre de déchets actuellement portés par le robot
    int dechets_recycles;   // Score total de déchets ramenés aux centres
    StatsDechets stats;     // Statistiques détaillées par type

    int tour;               // Compteur de tours / actions
    bool en_cours;          // État de la partie
    char message_alerte[90];
} Simulation;

// Prototypes du moteur
void init_simulation(Simulation *sim);
void generer_dechet_aleatoire(Simulation *sim);
void detecter_dechets_autour_drone(Simulation *sim);
void deplacer_drone(Simulation *sim, int dx, int dy);
void deplacer_robot(Simulation *sim, int dx, int dy);
void recharger_unites_sur_station(Simulation *sim);
void mettre_a_jour_technicien(Simulation *sim);

#endif
