#ifndef SIMULATION_H
#define SIMULATION_H

#include <stdbool.h>

// Dimensions de la réserve naturelle : 35 colonnes x 25 lignes
#define LIGNES 25
#define COLONNES 35
#define CAPACITE_ROBOT 3
#define NB_ROBOTS 3

// Constantes batterie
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

// Mode de fonctionnement de la simulation
typedef enum {
    MODE_MANUEL = 0,
    MODE_AUTOMATIQUE
} ModeSimulation;

// Coordonnées sur la grille
typedef struct {
    int x;
    int y;
} Position;

// Structure d'un robot de collecte (architecture multi-robots)
typedef struct {
    int id;
    Position pos;
    int dir_x;
    int dir_y;
    int batterie;
    float accum_recharge;
    int charge;
    bool en_panne;
    bool en_recharge_auto; // Hystérésis de recharge : empêche l'oscillation sur 2 cases
    Position cible_actuelle;
    bool a_cible;
    char statut[64];
} RobotCollecte;

// Statistiques par type de déchet
typedef struct {
    int detectes[4];
    int recycles[4];
} StatsDechets;

// État du technicien de dépannage
typedef enum {
    TECH_INACTIF = 0,
    TECH_VERS_UNITE,
    TECH_VERS_RECHARGE,
    TECH_RETOUR_POSTE
} EtatTechnicien;

// État complet de la simulation (Moteur pur)
typedef struct {
    TypeCase grille[LIGNES][COLONNES];
    TypeDechet types_dechets[LIGNES][COLONNES];

    ModeSimulation mode;

    // Drone de reconnaissance
    Position drone;
    int batterie_drone;
    float accum_recharge_drone;
    bool drone_en_recharge_auto;
    int dir_patrouille_x;
    int dir_patrouille_y;
    char statut_drone[64];

    // Flotte de robots coopératifs
    RobotCollecte robots[NB_ROBOTS];
    int robot_actif_manuel;

    // Technicien et file d'intervention
    Position poste_technicien;
    Position technicien;
    EtatTechnicien etat_tech;
    int cible_type;         // 0 = aucune, 1 = drone, 2 = robot
    int cible_robot_idx;    // Index du robot remorqué (0 .. NB_ROBOTS-1)
    Position destination_tech;
    char statut_tech[64];

    int dechets_recycles;
    StatsDechets stats;

    int tour;
    bool en_cours;
} Simulation;

// Prototypes du moteur
void init_simulation(Simulation *sim);
void basculer_mode_simulation(Simulation *sim);
void generer_dechet_aleatoire(Simulation *sim);
void detecter_dechets_autour_drone(Simulation *sim);
void deplacer_drone(Simulation *sim, int dx, int dy);
void deplacer_robot_index(Simulation *sim, int idx, int dx, int dy);
void executer_tour_automatique(Simulation *sim);
void mettre_a_jour_recharges_temps_reel(Simulation *sim, float dt);
void mettre_a_jour_technicien(Simulation *sim);

#endif
