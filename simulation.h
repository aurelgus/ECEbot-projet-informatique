#ifndef SIMULATION_H
#define SIMULATION_H

#include <stdbool.h>

// Dimensions agrandies de la réserve naturelle : 35 colonnes (longueur) x 25 lignes (largeur)
#define LIGNES 25
#define COLONNES 35
#define CAPACITE_ROBOT 3

// Constantes batterie adaptées à la taille de la grande carte (35x25)
#define BATTERIE_MAX_DRONE 95
#define BATTERIE_MAX_ROBOT 80

// Types de cases sur la grille
typedef enum {
    CASE_LIBRE = 0,
    CASE_OBSTACLE_FORET,
    CASE_OBSTACLE_EAU,
    CASE_OBSTACLE_FALAISE,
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
    int x; // Colonne (0 .. COLONNES-1)
    int y; // Ligne   (0 .. LIGNES-1)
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

// État complet de la simulation (Moteur pur)
typedef struct {
    TypeCase grille[LIGNES][COLONNES];
    TypeDechet types_dechets[LIGNES][COLONNES];

    Position drone;
    Position robot;
    int dir_robot_x; // Direction du dernier mouvement du robot (-1, 0, 1)
    int dir_robot_y;

    // Technicien et sa case dédiée
    Position poste_technicien;
    Position technicien;
    EtatTechnicien etat_tech;
    int cible_depannage;        // 0 = aucune, 1 = drone, 2 = robot
    Position destination_tech;  // Cible actuelle du technicien

    int batterie_drone;
    int batterie_robot;
    float accum_recharge_drone; // Accumulateur temps réel pour recharge 20%/s
    float accum_recharge_robot; // Accumulateur temps réel pour recharge 20%/s

    int charge_robot;       // Nombre de déchets actuellement portés par le robot
    int dechets_recycles;   // Total des déchets ramenés aux centres
    StatsDechets stats;     // Statistiques détaillées par type

    int tour;               // Compteur de tours / actions
    bool en_cours;          // État de la partie

    // États textuels simples en temps réel pour chaque acteur
    char statut_drone[64];
    char statut_robot[64];
    char statut_tech[64];
} Simulation;

// Prototypes du moteur
void init_simulation(Simulation *sim);
void generer_dechet_aleatoire(Simulation *sim);
void detecter_dechets_autour_drone(Simulation *sim);
void deplacer_drone(Simulation *sim, int dx, int dy);
void deplacer_robot(Simulation *sim, int dx, int dy);
void mettre_a_jour_recharges_temps_reel(Simulation *sim, float dt);
void mettre_a_jour_technicien(Simulation *sim);

#endif
