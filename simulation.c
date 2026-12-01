#include "simulation.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static bool est_obstacle(TypeCase t) {
    return (t == CASE_OBSTACLE_FORET || t == CASE_OBSTACLE_EAU);
}

static bool case_est_libre_et_sans_unite(const Simulation *sim, int x, int y) {
    if (sim->grille[y][x] != CASE_LIBRE) return false;
    if (x == sim->drone.x && y == sim->drone.y) return false;
    if (x == sim->robot.x && y == sim->robot.y) return false;
    if (x == sim->technicien.x && y == sim->technicien.y) return false;
    return true;
}

static bool est_adjacent_point_special(const Simulation *sim, int x, int y) {
    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            int nx = x + dx;
            int ny = y + dy;
            if (nx >= 0 && nx < COLONNES && ny >= 0 && ny < LIGNES) {
                TypeCase t = sim->grille[ny][nx];
                if (t == CASE_CENTRE_COLLECTE || t == CASE_STATION_RECHARGE || t == CASE_POSTE_TECHNICIEN) {
                    return true;
                }
            }
        }
    }
    return false;
}

static bool placer_case_speciale_aleatoire(Simulation *sim, TypeCase type, Position *pos_out) {
    for (int tentatives = 0; tentatives < 200; tentatives++) {
        int x = rand() % COLONNES;
        int y = rand() % LIGNES;
        if (sim->grille[y][x] == CASE_LIBRE) {
            sim->grille[y][x] = type;
            if (pos_out != NULL) {
                pos_out->x = x;
                pos_out->y = y;
            }
            return true;
        }
    }
    return false;
}

static void generer_obstacles_aleatoires(Simulation *sim) {
    int nb_blocs = 5 + rand() % 5;

    for (int b = 0; b < nb_blocs; b++) {
        int largeur = 1 + rand() % 4;
        int hauteur = 1 + rand() % 3;

        int start_x = rand() % (COLONNES - largeur + 1);
        int start_y = rand() % (LIGNES - hauteur + 1);

        TypeCase type_obs = (rand() % 2 == 0) ? CASE_OBSTACLE_FORET : CASE_OBSTACLE_EAU;

        for (int dy = 0; dy < hauteur; dy++) {
            for (int dx = 0; dx < largeur; dx++) {
                int x = start_x + dx;
                int y = start_y + dy;
                // Garde les abords immédiats des centres/bornes/poste libres pour ne jamais enfermer une unité
                if (sim->grille[y][x] == CASE_LIBRE &&
                    !est_adjacent_point_special(sim, x, y) &&
                    !(x == sim->drone.x && y == sim->drone.y) &&
                    !(x == sim->robot.x && y == sim->robot.y)) {
                    sim->grille[y][x] = type_obs;
                }
            }
        }
    }
}

static Position trouver_point_recharge_le_plus_proche(const Simulation *sim, Position depart) {
    Position meilleur = sim->poste_technicien;
    int dist_min = 999999;

    for (int y = 0; y < LIGNES; y++) {
        for (int x = 0; x < COLONNES; x++) {
            if (sim->grille[y][x] == CASE_STATION_RECHARGE || sim->grille[y][x] == CASE_CENTRE_COLLECTE) {
                int dist = abs(x - depart.x) + abs(y - depart.y);
                if (dist < dist_min) {
                    dist_min = dist;
                    meilleur.x = x;
                    meilleur.y = y;
                }
            }
        }
    }
    return meilleur;
}

// Plus court chemin (BFS) pour que le technicien contourne toujours la forêt et l'eau sans jamais se bloquer
static void avancer_technicien_vers(Simulation *sim, Position cible) {
    if (sim->technicien.x == cible.x && sim->technicien.y == cible.y) return;

    bool visite[LIGNES][COLONNES] = {{false}};
    Position parent[LIGNES][COLONNES];
    Position file[LIGNES * COLONNES];
    int tete = 0, queue = 0;

    visite[sim->technicien.y][sim->technicien.x] = true;
    parent[sim->technicien.y][sim->technicien.x] = sim->technicien;
    file[queue++] = sim->technicien;

    const int dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    bool trouve = false;

    while (tete < queue) {
        Position cur = file[tete++];
        if (cur.x == cible.x && cur.y == cible.y) {
            trouve = true;
            break;
        }

        for (int i = 0; i < 4; i++) {
            int nx = cur.x + dirs[i][0];
            int ny = cur.y + dirs[i][1];
            if (nx >= 0 && nx < COLONNES && ny >= 0 && ny < LIGNES &&
                !visite[ny][nx] && !est_obstacle(sim->grille[ny][nx])) {
                visite[ny][nx] = true;
                parent[ny][nx] = cur;
                file[queue++] = (Position){nx, ny};
            }
        }
    }

    if (trouve) {
        Position etape = cible;
        while (!(parent[etape.y][etape.x].x == sim->technicien.x &&
                 parent[etape.y][etape.x].y == sim->technicien.y)) {
            etape = parent[etape.y][etape.x];
        }
        sim->technicien = etape;
        return;
    }

    // Repli glouton si cible isolée par des obstacles aléatoires
    int dx = (sim->technicien.x < cible.x) ? 1 : (sim->technicien.x > cible.x ? -1 : 0);
    int dy = (sim->technicien.y < cible.y) ? 1 : (sim->technicien.y > cible.y ? -1 : 0);
    if (dx != 0 && !est_obstacle(sim->grille[sim->technicien.y][sim->technicien.x + dx])) {
        sim->technicien.x += dx;
    } else if (dy != 0 && !est_obstacle(sim->grille[sim->technicien.y + dy][sim->technicien.x])) {
        sim->technicien.y += dy;
    }
}

void init_simulation(Simulation *sim) {
    srand((unsigned int)time(NULL));

    for (int y = 0; y < LIGNES; y++) {
        for (int x = 0; x < COLONNES; x++) {
            sim->grille[y][x] = CASE_LIBRE;
            sim->types_dechets[y][x] = DECHET_AUCUN;
        }
    }

    int nb_centres = 2 + rand() % 2;
    Position premier_centre = {2, 2};
    for (int i = 0; i < nb_centres; i++) {
        Position c;
        if (placer_case_speciale_aleatoire(sim, CASE_CENTRE_COLLECTE, &c) && i == 0) {
            premier_centre = c;
        }
    }

    sim->drone = premier_centre;
    sim->robot = premier_centre;

    for (int i = 0; i < 2; i++) {
        placer_case_speciale_aleatoire(sim, CASE_STATION_RECHARGE, NULL);
    }

    placer_case_speciale_aleatoire(sim, CASE_POSTE_TECHNICIEN, &sim->poste_technicien);
    sim->technicien = sim->poste_technicien;
    sim->etat_tech = TECH_INACTIF;
    sim->cible_depannage = 0;
    sim->destination_tech = sim->poste_technicien;

    generer_obstacles_aleatoires(sim);

    sim->batterie_drone = BATTERIE_MAX_DRONE;
    sim->batterie_robot = BATTERIE_MAX_ROBOT;
    sim->charge_robot = 0;
    sim->dechets_recycles = 0;
    sim->tour = 0;
    sim->en_cours = true;
    strcpy(sim->message_alerte, "Mission lancee ! Explorez avec le drone (ZQSD).");

    for (int t = 0; t < 4; t++) {
        sim->stats.detectes[t] = 0;
        sim->stats.recycles[t] = 0;
    }

    for (int i = 0; i < 6; i++) {
        generer_dechet_aleatoire(sim);
    }
    detecter_dechets_autour_drone(sim);
}

void generer_dechet_aleatoire(Simulation *sim) {
    for (int tentatives = 0; tentatives < 150; tentatives++) {
        int x = rand() % COLONNES;
        int y = rand() % LIGNES;

        if (case_est_libre_et_sans_unite(sim, x, y)) {
            sim->grille[y][x] = CASE_DECHET_CACHE;
            sim->types_dechets[y][x] = (TypeDechet)(1 + rand() % 3);
            break;
        }
    }
}

void detecter_dechets_autour_drone(Simulation *sim) {
    int nouveaux_detectes = 0;

    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            int nx = sim->drone.x + dx;
            int ny = sim->drone.y + dy;

            if (nx >= 0 && nx < COLONNES && ny >= 0 && ny < LIGNES) {
                if (sim->grille[ny][nx] == CASE_DECHET_CACHE) {
                    sim->grille[ny][nx] = CASE_DECHET_DETECTE;
                    TypeDechet td = sim->types_dechets[ny][nx];
                    if (td >= DECHET_PLASTIQUE && td <= DECHET_VERRE) {
                        sim->stats.detectes[td]++;
                    }
                    nouveaux_detectes++;
                }
            }
        }
    }

    if (nouveaux_detectes > 0) {
        snprintf(sim->message_alerte, sizeof(sim->message_alerte),
                 "Alerte : %d nouveau(x) dechet(s) detecte(s) par le drone !", nouveaux_detectes);
    }
}

void recharger_unites_sur_station(Simulation *sim) {
    TypeCase case_drone = sim->grille[sim->drone.y][sim->drone.x];
    if ((case_drone == CASE_STATION_RECHARGE || case_drone == CASE_CENTRE_COLLECTE) &&
        sim->batterie_drone < BATTERIE_MAX_DRONE) {
        sim->batterie_drone += RECHARGE_PAR_ACTION;
        if (sim->batterie_drone > BATTERIE_MAX_DRONE) sim->batterie_drone = BATTERIE_MAX_DRONE;
    }

    TypeCase case_robot = sim->grille[sim->robot.y][sim->robot.x];
    if ((case_robot == CASE_STATION_RECHARGE || case_robot == CASE_CENTRE_COLLECTE) &&
        sim->batterie_robot < BATTERIE_MAX_ROBOT) {
        sim->batterie_robot += RECHARGE_PAR_ACTION;
        if (sim->batterie_robot > BATTERIE_MAX_ROBOT) sim->batterie_robot = BATTERIE_MAX_ROBOT;
    }
}

void mettre_a_jour_technicien(Simulation *sim) {
    // 1. Déclenchement automatique dès qu'une unité tombe à 0 de batterie
    if (sim->etat_tech == TECH_INACTIF) {
        if (sim->batterie_drone <= 0) {
            sim->etat_tech = TECH_VERS_UNITE;
            sim->cible_depannage = 1;
            strcpy(sim->message_alerte, "PANNE DRONE ! Le technicien (T) intervient automatiquement.");
        } else if (sim->batterie_robot <= 0) {
            sim->etat_tech = TECH_VERS_UNITE;
            sim->cible_depannage = 2;
            strcpy(sim->message_alerte, "PANNE ROBOT ! Le technicien (T) intervient automatiquement.");
        } else {
            return;
        }
    }

    // 2. Progression autonome pas à pas
    if (sim->etat_tech == TECH_VERS_UNITE) {
        Position pos_unite = (sim->cible_depannage == 1) ? sim->drone : sim->robot;
        if (sim->technicien.x == pos_unite.x && sim->technicien.y == pos_unite.y) {
            sim->destination_tech = trouver_point_recharge_le_plus_proche(sim, pos_unite);
            sim->etat_tech = TECH_VERS_RECHARGE;
            snprintf(sim->message_alerte, sizeof(sim->message_alerte),
                     "Technicien : remorquage du %s vers la recharge la plus proche !",
                     sim->cible_depannage == 1 ? "Drone" : "Robot");
        } else {
            avancer_technicien_vers(sim, pos_unite);
        }
    } else if (sim->etat_tech == TECH_VERS_RECHARGE) {
        if (sim->technicien.x == sim->destination_tech.x && sim->technicien.y == sim->destination_tech.y) {
            if (sim->cible_depannage == 1) {
                sim->drone = sim->destination_tech;
                sim->batterie_drone = BATTERIE_MAX_DRONE;
                detecter_dechets_autour_drone(sim);
            } else if (sim->cible_depannage == 2) {
                sim->robot = sim->destination_tech;
                sim->batterie_robot = BATTERIE_MAX_ROBOT;
                if (sim->grille[sim->robot.y][sim->robot.x] == CASE_CENTRE_COLLECTE && sim->charge_robot > 0) {
                    sim->dechets_recycles += sim->charge_robot;
                    sim->charge_robot = 0;
                }
            }
            snprintf(sim->message_alerte, sizeof(sim->message_alerte),
                     "%s depanne et recharge a 100%% ! Retour du technicien.",
                     sim->cible_depannage == 1 ? "Drone" : "Robot");
            sim->cible_depannage = 0;
            sim->etat_tech = TECH_RETOUR_POSTE;
        } else {
            avancer_technicien_vers(sim, sim->destination_tech);
            if (sim->cible_depannage == 1) sim->drone = sim->technicien;
            else if (sim->cible_depannage == 2) sim->robot = sim->technicien;
        }
    } else if (sim->etat_tech == TECH_RETOUR_POSTE) {
        if (sim->batterie_drone <= 0) {
            sim->etat_tech = TECH_VERS_UNITE;
            sim->cible_depannage = 1;
            strcpy(sim->message_alerte, "Nouvelle panne (Drone) ! Le technicien bifurque.");
            return;
        } else if (sim->batterie_robot <= 0) {
            sim->etat_tech = TECH_VERS_UNITE;
            sim->cible_depannage = 2;
            strcpy(sim->message_alerte, "Nouvelle panne (Robot) ! Le technicien bifurque.");
            return;
        }

        if (sim->technicien.x == sim->poste_technicien.x && sim->technicien.y == sim->poste_technicien.y) {
            sim->etat_tech = TECH_INACTIF;
            strcpy(sim->message_alerte, "Technicien de retour a son poste.");
        } else {
            avancer_technicien_vers(sim, sim->poste_technicien);
        }
    }
}

void deplacer_drone(Simulation *sim, int dx, int dy) {
    if (sim->batterie_drone <= 0) {
        strcpy(sim->message_alerte, "Drone en panne (0%) ! Le technicien arrive automatiquement...");
        return;
    }

    int nx = sim->drone.x + dx;
    int ny = sim->drone.y + dy;

    if (nx >= 0 && nx < COLONNES && ny >= 0 && ny < LIGNES) {
        if (!est_obstacle(sim->grille[ny][nx])) {
            sim->drone.x = nx;
            sim->drone.y = ny;
            sim->batterie_drone--;
            strcpy(sim->message_alerte, "Surveillance drone en cours...");

            if (sim->grille[ny][nx] == CASE_STATION_RECHARGE || sim->grille[ny][nx] == CASE_CENTRE_COLLECTE) {
                sim->batterie_drone = BATTERIE_MAX_DRONE;
                strcpy(sim->message_alerte, "Drone recharge a 100% !");
            } else if (sim->batterie_drone == 0) {
                strcpy(sim->message_alerte, "PANNE DRONE (0%) ! Le technicien quitte son poste...");
            } else if (sim->batterie_drone <= 10) {
                strcpy(sim->message_alerte, "ATTENTION : Batterie DRONE faible ! Rejoignez S ou C.");
            }

            detecter_dechets_autour_drone(sim);
        }
    }
}

void deplacer_robot(Simulation *sim, int dx, int dy) {
    if (sim->batterie_robot <= 0) {
        strcpy(sim->message_alerte, "Robot en panne (0%) ! Le technicien arrive automatiquement...");
        return;
    }

    int nx = sim->robot.x + dx;
    int ny = sim->robot.y + dy;

    if (nx >= 0 && nx < COLONNES && ny >= 0 && ny < LIGNES) {
        if (!est_obstacle(sim->grille[ny][nx])) {
            sim->robot.x = nx;
            sim->robot.y = ny;
            sim->batterie_robot--;
            strcpy(sim->message_alerte, "Deplacement robot...");

            if (sim->grille[ny][nx] == CASE_DECHET_DETECTE) {
                if (sim->charge_robot < CAPACITE_ROBOT) {
                    TypeDechet td = sim->types_dechets[ny][nx];
                    sim->grille[ny][nx] = CASE_LIBRE;
                    sim->types_dechets[ny][nx] = DECHET_AUCUN;
                    sim->charge_robot++;
                    if (td >= DECHET_PLASTIQUE && td <= DECHET_VERRE) {
                        sim->stats.recycles[td]++;
                    }
                    snprintf(sim->message_alerte, sizeof(sim->message_alerte),
                             "Dechet ramasse (%s) ! Charge : %d/%d",
                             td == DECHET_PLASTIQUE ? "Plastique" : (td == DECHET_METAL ? "Metal" : "Verre"),
                             sim->charge_robot, CAPACITE_ROBOT);
                } else {
                    strcpy(sim->message_alerte, "Benne du robot pleine (3/3) ! Videz au centre C.");
                }
            }

            if (sim->grille[ny][nx] == CASE_CENTRE_COLLECTE) {
                sim->batterie_robot = BATTERIE_MAX_ROBOT;
                if (sim->charge_robot > 0) {
                    sim->dechets_recycles += sim->charge_robot;
                    snprintf(sim->message_alerte, sizeof(sim->message_alerte),
                             "%d dechet(s) deposes au centre + Batterie robot rechargee !", sim->charge_robot);
                    sim->charge_robot = 0;
                } else {
                    strcpy(sim->message_alerte, "Robot recharge a 100% au centre de collecte !");
                }
            } else if (sim->grille[ny][nx] == CASE_STATION_RECHARGE) {
                sim->batterie_robot = BATTERIE_MAX_ROBOT;
                strcpy(sim->message_alerte, "Robot recharge a 100% sur la station S !");
            } else if (sim->batterie_robot == 0) {
                strcpy(sim->message_alerte, "PANNE ROBOT (0%) ! Le technicien quitte son poste...");
            } else if (sim->batterie_robot <= 10) {
                strcpy(sim->message_alerte, "ATTENTION : Batterie ROBOT faible ! Rejoignez S ou C.");
            }
        }
    }
}
