#include "simulation.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static bool est_obstacle(TypeCase t) {
    return (t == CASE_OBSTACLE_FORET ||
            t == CASE_OBSTACLE_EAU ||
            t == CASE_OBSTACLE_FALAISE);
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

// Génère des massifs cohérents : chaque massif placé contient STRICTEMENT au moins 4 cases contiguës
static void generer_obstacles_aleatoires(Simulation *sim) {
    const TypeCase types_disponibles[3] = {
        CASE_OBSTACLE_FORET,
        CASE_OBSTACLE_EAU,
        CASE_OBSTACLE_FALAISE
    };
    const int dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

    int nb_massifs = 6 + rand() % 3; // 6 à 8 massifs naturels (forêts, lacs, falaises)

    for (int m = 0; m < nb_massifs; m++) {
        // Garantit d'avoir au moins 2 massifs de chaque type sur les 6 premiers
        TypeCase type_obs = (m < 6) ? types_disponibles[m % 3] : types_disponibles[rand() % 3];
        int taille_cible = 4 + rand() % 5; // Entre 4 et 8 cases par massif

        for (int essai = 0; essai < 80; essai++) {
            int sx = rand() % COLONNES;
            int sy = rand() % LIGNES;

            if (sim->grille[sy][sx] != CASE_LIBRE ||
                est_adjacent_point_special(sim, sx, sy) ||
                (sx == sim->drone.x && sy == sim->drone.y) ||
                (sx == sim->robot.x && sy == sim->robot.y)) {
                continue;
            }

            // Croissance organique (random walk / agrégation) depuis (sx, sy)
            Position cluster[12];
            int count = 0;
            cluster[count++] = (Position){sx, sy};

            for (int iter = 0; iter < 60 && count < taille_cible; iter++) {
                Position base = cluster[rand() % count];
                int d = rand() % 4;
                int nx = base.x + dirs[d][0];
                int ny = base.y + dirs[d][1];

                if (nx < 0 || nx >= COLONNES || ny < 0 || ny >= LIGNES) continue;
                if (sim->grille[ny][nx] != CASE_LIBRE) continue;
                if (est_adjacent_point_special(sim, nx, ny)) continue;
                if (nx == sim->drone.x && ny == sim->drone.y) continue;
                if (nx == sim->robot.x && ny == sim->robot.y) continue;

                bool deja_dans_cluster = false;
                for (int k = 0; k < count; k++) {
                    if (cluster[k].x == nx && cluster[k].y == ny) {
                        deja_dans_cluster = true;
                        break;
                    }
                }
                if (!deja_dans_cluster) {
                    cluster[count++] = (Position){nx, ny};
                }
            }

            // Validation stricte : on ne valide l'obstacle QUE s'il contient au moins 4 cases !
            if (count >= 4) {
                for (int k = 0; k < count; k++) {
                    sim->grille[cluster[k].y][cluster[k].x] = type_obs;
                }
                break;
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
    sim->dir_robot_x = 1;
    sim->dir_robot_y = 0;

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
    sim->accum_recharge_drone = 0.0f;
    sim->accum_recharge_robot = 0.0f;
    sim->charge_robot = 0;
    sim->dechets_recycles = 0;
    sim->tour = 0;
    sim->en_cours = true;

    strcpy(sim->statut_drone, "Pret au decollage (ZQSD)");
    strcpy(sim->statut_robot, "En attente au centre (IJKL)");
    strcpy(sim->statut_tech, "En veille au poste atelier");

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
        snprintf(sim->statut_drone, sizeof(sim->statut_drone),
                 "%d dechet(s) repere(s) par le radar !", nouveaux_detectes);
    }
}

// Recharge progressive : 1 seconde sur la case = +20% de la batterie max
void mettre_a_jour_recharges_temps_reel(Simulation *sim, float dt) {
    bool drone_remorque = (sim->etat_tech == TECH_VERS_RECHARGE && sim->cible_depannage == 1);
    TypeCase case_drone = sim->grille[sim->drone.y][sim->drone.x];

    if (!drone_remorque && (case_drone == CASE_STATION_RECHARGE || case_drone == CASE_CENTRE_COLLECTE)) {
        if (sim->batterie_drone < BATTERIE_MAX_DRONE) {
            sim->accum_recharge_drone += (0.20f * (float)BATTERIE_MAX_DRONE) * dt;
            if (sim->accum_recharge_drone >= 1.0f) {
                int gain = (int)sim->accum_recharge_drone;
                sim->batterie_drone += gain;
                sim->accum_recharge_drone -= (float)gain;
                if (sim->batterie_drone >= BATTERIE_MAX_DRONE) {
                    sim->batterie_drone = BATTERIE_MAX_DRONE;
                    sim->accum_recharge_drone = 0.0f;
                    strcpy(sim->statut_drone, "Batterie pleine (100%)");
                } else {
                    int pct = (sim->batterie_drone * 100) / BATTERIE_MAX_DRONE;
                    snprintf(sim->statut_drone, sizeof(sim->statut_drone), "Recharge en cours... (%d%%)", pct);
                }
            }
        }
    } else {
        sim->accum_recharge_drone = 0.0f;
    }

    bool robot_remorque = (sim->etat_tech == TECH_VERS_RECHARGE && sim->cible_depannage == 2);
    TypeCase case_robot = sim->grille[sim->robot.y][sim->robot.x];

    if (!robot_remorque && (case_robot == CASE_STATION_RECHARGE || case_robot == CASE_CENTRE_COLLECTE)) {
        if (sim->batterie_robot < BATTERIE_MAX_ROBOT) {
            sim->accum_recharge_robot += (0.20f * (float)BATTERIE_MAX_ROBOT) * dt;
            if (sim->accum_recharge_robot >= 1.0f) {
                int gain = (int)sim->accum_recharge_robot;
                sim->batterie_robot += gain;
                sim->accum_recharge_robot -= (float)gain;
                if (sim->batterie_robot >= BATTERIE_MAX_ROBOT) {
                    sim->batterie_robot = BATTERIE_MAX_ROBOT;
                    sim->accum_recharge_robot = 0.0f;
                    strcpy(sim->statut_robot, "Batterie pleine (100%)");
                } else {
                    int pct = (sim->batterie_robot * 100) / BATTERIE_MAX_ROBOT;
                    snprintf(sim->statut_robot, sizeof(sim->statut_robot), "Recharge en cours... (%d%%)", pct);
                }
            }
        }
    } else {
        sim->accum_recharge_robot = 0.0f;
    }
}

void mettre_a_jour_technicien(Simulation *sim) {
    if (sim->etat_tech == TECH_INACTIF) {
        if (sim->batterie_drone <= 0) {
            sim->etat_tech = TECH_VERS_UNITE;
            sim->cible_depannage = 1;
            strcpy(sim->statut_tech, "En route vers le Drone en panne");
        } else if (sim->batterie_robot <= 0) {
            sim->etat_tech = TECH_VERS_UNITE;
            sim->cible_depannage = 2;
            strcpy(sim->statut_tech, "En route vers le Robot en panne");
        } else {
            strcpy(sim->statut_tech, "En veille au poste atelier");
            return;
        }
    }

    if (sim->etat_tech == TECH_VERS_UNITE) {
        Position pos_unite = (sim->cible_depannage == 1) ? sim->drone : sim->robot;
        if (sim->technicien.x == pos_unite.x && sim->technicien.y == pos_unite.y) {
            sim->destination_tech = trouver_point_recharge_le_plus_proche(sim, pos_unite);
            sim->etat_tech = TECH_VERS_RECHARGE;
            snprintf(sim->statut_tech, sizeof(sim->statut_tech),
                     "Remorquage du %s vers la recharge",
                     sim->cible_depannage == 1 ? "Drone" : "Robot");
        } else {
            avancer_technicien_vers(sim, pos_unite);
        }
    } else if (sim->etat_tech == TECH_VERS_RECHARGE) {
        if (sim->technicien.x == sim->destination_tech.x && sim->technicien.y == sim->destination_tech.y) {
            if (sim->cible_depannage == 1) {
                sim->drone = sim->destination_tech;
                sim->batterie_drone = 1;
                strcpy(sim->statut_drone, "Depose sur borne : recharge...");
                detecter_dechets_autour_drone(sim);
            } else if (sim->cible_depannage == 2) {
                sim->robot = sim->destination_tech;
                sim->batterie_robot = 1;
                strcpy(sim->statut_robot, "Depose sur borne : recharge...");
                if (sim->grille[sim->robot.y][sim->robot.x] == CASE_CENTRE_COLLECTE && sim->charge_robot > 0) {
                    sim->dechets_recycles += sim->charge_robot;
                    sim->charge_robot = 0;
                }
            }
            strcpy(sim->statut_tech, "Retour vers le poste atelier");
            sim->cible_depannage = 0;
            sim->etat_tech = TECH_RETOUR_POSTE;
        } else {
            avancer_technicien_vers(sim, sim->destination_tech);
            if (sim->cible_depannage == 1) {
                sim->drone = sim->technicien;
                strcpy(sim->statut_drone, "Remorque par le technicien");
            } else if (sim->cible_depannage == 2) {
                sim->robot = sim->technicien;
                strcpy(sim->statut_robot, "Remorque par le technicien");
            }
        }
    } else if (sim->etat_tech == TECH_RETOUR_POSTE) {
        if (sim->batterie_drone <= 0) {
            sim->etat_tech = TECH_VERS_UNITE;
            sim->cible_depannage = 1;
            strcpy(sim->statut_tech, "Bifurque vers le Drone en panne");
            return;
        } else if (sim->batterie_robot <= 0) {
            sim->etat_tech = TECH_VERS_UNITE;
            sim->cible_depannage = 2;
            strcpy(sim->statut_tech, "Bifurque vers le Robot en panne");
            return;
        }

        if (sim->technicien.x == sim->poste_technicien.x && sim->technicien.y == sim->poste_technicien.y) {
            sim->etat_tech = TECH_INACTIF;
            strcpy(sim->statut_tech, "En veille au poste atelier");
        } else {
            avancer_technicien_vers(sim, sim->poste_technicien);
        }
    }
}

void deplacer_drone(Simulation *sim, int dx, int dy) {
    if (sim->batterie_drone <= 0) {
        strcpy(sim->statut_drone, "En panne (0%) - Attente technicien");
        return;
    }

    int nx = sim->drone.x + dx;
    int ny = sim->drone.y + dy;

    if (nx >= 0 && nx < COLONNES && ny >= 0 && ny < LIGNES) {
        if (!est_obstacle(sim->grille[ny][nx])) {
            sim->drone.x = nx;
            sim->drone.y = ny;
            sim->batterie_drone--;
            sim->accum_recharge_drone = 0.0f;

            if (sim->grille[ny][nx] == CASE_STATION_RECHARGE || sim->grille[ny][nx] == CASE_CENTRE_COLLECTE) {
                strcpy(sim->statut_drone, "Sur zone de recharge (+20%/s)");
            } else if (sim->batterie_drone == 0) {
                strcpy(sim->statut_drone, "EN PANNE (0%) ! Appel atelier");
            } else if (sim->batterie_drone <= 12) {
                strcpy(sim->statut_drone, "Batterie faible ! Cherche borne");
            } else {
                strcpy(sim->statut_drone, "Patrouille et scan de la zone");
            }

            detecter_dechets_autour_drone(sim);
        } else {
            strcpy(sim->statut_drone, "Obstacle bloque le passage");
        }
    }
}

void deplacer_robot(Simulation *sim, int dx, int dy) {
    if (dx != 0 || dy != 0) {
        sim->dir_robot_x = dx;
        sim->dir_robot_y = dy;
    }

    if (sim->batterie_robot <= 0) {
        strcpy(sim->statut_robot, "En panne (0%) - Attente technicien");
        return;
    }

    int nx = sim->robot.x + dx;
    int ny = sim->robot.y + dy;

    if (nx >= 0 && nx < COLONNES && ny >= 0 && ny < LIGNES) {
        if (!est_obstacle(sim->grille[ny][nx])) {
            sim->robot.x = nx;
            sim->robot.y = ny;
            sim->batterie_robot--;
            sim->accum_recharge_robot = 0.0f;
            strcpy(sim->statut_robot, "En deplacement sur la reserve");

            if (sim->grille[ny][nx] == CASE_DECHET_DETECTE) {
                if (sim->charge_robot < CAPACITE_ROBOT) {
                    TypeDechet td = sim->types_dechets[ny][nx];
                    sim->grille[ny][nx] = CASE_LIBRE;
                    sim->types_dechets[ny][nx] = DECHET_AUCUN;
                    sim->charge_robot++;
                    if (td >= DECHET_PLASTIQUE && td <= DECHET_VERRE) {
                        sim->stats.recycles[td]++;
                    }
                    snprintf(sim->statut_robot, sizeof(sim->statut_robot),
                             "Collecte : %s (%d/%d)",
                             td == DECHET_PLASTIQUE ? "Plastique" : (td == DECHET_METAL ? "Metal" : "Verre"),
                             sim->charge_robot, CAPACITE_ROBOT);
                } else {
                    strcpy(sim->statut_robot, "Benne pleine (3/3) -> Direction centre");
                }
            }

            if (sim->grille[ny][nx] == CASE_CENTRE_COLLECTE) {
                if (sim->charge_robot > 0) {
                    int nb = sim->charge_robot;
                    sim->dechets_recycles += nb;
                    sim->charge_robot = 0;
                    snprintf(sim->statut_robot, sizeof(sim->statut_robot),
                             "%d dechet(s) deposes + Recharge (+20%%/s)", nb);
                } else {
                    strcpy(sim->statut_robot, "Sur centre de tri : recharge (+20%/s)");
                }
            } else if (sim->grille[ny][nx] == CASE_STATION_RECHARGE) {
                strcpy(sim->statut_robot, "Sur borne : recharge (+20%/s)");
            } else if (sim->batterie_robot == 0) {
                strcpy(sim->statut_robot, "EN PANNE (0%) ! Appel atelier");
            } else if (sim->batterie_robot <= 10) {
                strcpy(sim->statut_robot, "Batterie faible ! Cherche borne");
            }
        } else {
            strcpy(sim->statut_robot, "Obstacle bloque le passage");
        }
    }
}
