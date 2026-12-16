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

static bool case_occupee_par_autre_robot(const Simulation *sim, int idx_ignore, int x, int y) {
    for (int i = 0; i < NB_ROBOTS; i++) {
        if (i == idx_ignore) continue;
        if (sim->robots[i].pos.x == x && sim->robots[i].pos.y == y) {
            return true;
        }
    }
    return false;
}

static bool case_est_libre_et_sans_unite(const Simulation *sim, int x, int y) {
    if (sim->grille[y][x] != CASE_LIBRE) return false;
    if (x == sim->drone.x && y == sim->drone.y) return false;
    if (x == sim->technicien.x && y == sim->technicien.y) return false;
    if (case_occupee_par_autre_robot(sim, -1, x, y)) return false;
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
    for (int tentatives = 0; tentatives < 300; tentatives++) {
        int x = rand() % COLONNES;
        int y = rand() % LIGNES;
        if (sim->grille[y][x] == CASE_LIBRE && !est_adjacent_point_special(sim, x, y)) {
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
    const TypeCase types_disponibles[3] = {
        CASE_OBSTACLE_FORET,
        CASE_OBSTACLE_EAU,
        CASE_OBSTACLE_FALAISE
    };
    const int dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    int nb_massifs = 12 + rand() % 5;

    for (int m = 0; m < nb_massifs; m++) {
        TypeCase type_obs = (m < 9) ? types_disponibles[m % 3] : types_disponibles[rand() % 3];
        int taille_cible = 4 + rand() % 7;

        for (int essai = 0; essai < 100; essai++) {
            int sx = rand() % COLONNES;
            int sy = rand() % LIGNES;

            if (sim->grille[sy][sx] != CASE_LIBRE ||
                est_adjacent_point_special(sim, sx, sy) ||
                (sx == sim->drone.x && sy == sim->drone.y) ||
                case_occupee_par_autre_robot(sim, -1, sx, sy)) {
                continue;
            }

            Position cluster[14];
            int count = 0;
            cluster[count++] = (Position){sx, sy};

            for (int iter = 0; iter < 80 && count < taille_cible; iter++) {
                Position base = cluster[rand() % count];
                int d = rand() % 4;
                int nx = base.x + dirs[d][0];
                int ny = base.y + dirs[d][1];

                if (nx < 0 || nx >= COLONNES || ny < 0 || ny >= LIGNES) continue;
                if (sim->grille[ny][nx] != CASE_LIBRE) continue;
                if (est_adjacent_point_special(sim, nx, ny)) continue;
                if (nx == sim->drone.x && ny == sim->drone.y) continue;
                if (case_occupee_par_autre_robot(sim, -1, nx, ny)) continue;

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

            if (count >= 4) {
                for (int k = 0; k < count; k++) {
                    sim->grille[cluster[k].y][cluster[k].x] = type_obs;
                }
                break;
            }
        }
    }
}

// Plus court chemin BFS contournant les obstacles et les autres robots
static bool calculer_prochain_pas_bfs(const Simulation *sim, Position depart, Position cible,
                                      int idx_robot_ignore, bool eviter_robots, Position *pas_out) {
    if (depart.x == cible.x && depart.y == cible.y) return false;

    bool visite[LIGNES][COLONNES] = {{false}};
    Position parent[LIGNES][COLONNES];
    Position file[LIGNES * COLONNES];
    int tete = 0, queue = 0;

    visite[depart.y][depart.x] = true;
    parent[depart.y][depart.x] = depart;
    file[queue++] = depart;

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
            if (nx < 0 || nx >= COLONNES || ny < 0 || ny >= LIGNES) continue;
            if (visite[ny][nx]) continue;
            if (est_obstacle(sim->grille[ny][nx])) continue;

            if (eviter_robots && !(nx == cible.x && ny == cible.y) &&
                case_occupee_par_autre_robot(sim, idx_robot_ignore, nx, ny)) {
                continue;
            }

            visite[ny][nx] = true;
            parent[ny][nx] = cur;
            file[queue++] = (Position){nx, ny};
        }
    }

    if (!trouve) return false;

    Position etape = cible;
    while (!(parent[etape.y][etape.x].x == depart.x &&
             parent[etape.y][etape.x].y == depart.y)) {
        etape = parent[etape.y][etape.x];
    }
    *pas_out = etape;
    return true;
}

static Position trouver_point_recharge_le_plus_proche(const Simulation *sim, Position depart, bool uniquement_centre) {
    Position meilleur = depart;
    int dist_min = 999999;

    for (int y = 0; y < LIGNES; y++) {
        for (int x = 0; x < COLONNES; x++) {
            TypeCase tc = sim->grille[y][x];
            bool valide = uniquement_centre
                          ? (tc == CASE_CENTRE_COLLECTE)
                          : (tc == CASE_STATION_RECHARGE || tc == CASE_CENTRE_COLLECTE);
            if (valide) {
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
    Position etape;
    if (calculer_prochain_pas_bfs(sim, sim->technicien, cible, -1, false, &etape)) {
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

    sim->mode = MODE_AUTOMATIQUE;

    int nb_centres = 4 + rand() % 2;
    Position centres[6];
    int nb_places = 0;
    for (int i = 0; i < nb_centres; i++) {
        Position c;
        if (placer_case_speciale_aleatoire(sim, CASE_CENTRE_COLLECTE, &c)) {
            centres[nb_places++] = c;
        }
    }
    if (nb_places == 0) {
        centres[0] = (Position){2, 2};
        sim->grille[2][2] = CASE_CENTRE_COLLECTE;
        nb_places = 1;
    }

    sim->drone = centres[0];
    sim->batterie_drone = BATTERIE_MAX_DRONE;
    sim->accum_recharge_drone = 0.0f;
    sim->drone_en_recharge_auto = false;
    sim->dir_patrouille_x = 1;
    sim->dir_patrouille_y = 1;
    strcpy(sim->statut_drone, "Patrouille autonome active");

    for (int i = 0; i < 4; i++) {
        placer_case_speciale_aleatoire(sim, CASE_STATION_RECHARGE, NULL);
    }

    placer_case_speciale_aleatoire(sim, CASE_POSTE_TECHNICIEN, &sim->poste_technicien);
    sim->technicien = sim->poste_technicien;
    sim->etat_tech = TECH_INACTIF;
    sim->cible_type = 0;
    sim->cible_robot_idx = -1;
    sim->destination_tech = sim->poste_technicien;
    strcpy(sim->statut_tech, "En veille au poste atelier");

    generer_obstacles_aleatoires(sim);

    for (int i = 0; i < NB_ROBOTS; i++) {
        sim->robots[i].id = i + 1;
        Position pos_depart = centres[i % nb_places];
        if (case_occupee_par_autre_robot(sim, i, pos_depart.x, pos_depart.y)) {
            const int dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
            for (int d = 0; d < 4; d++) {
                int nx = pos_depart.x + dirs[d][0];
                int ny = pos_depart.y + dirs[d][1];
                if (nx >= 0 && nx < COLONNES && ny >= 0 && ny < LIGNES &&
                    !est_obstacle(sim->grille[ny][nx]) &&
                    !case_occupee_par_autre_robot(sim, i, nx, ny)) {
                    pos_depart = (Position){nx, ny};
                    break;
                }
            }
        }
        sim->robots[i].pos = pos_depart;
        sim->robots[i].dir_x = 1;
        sim->robots[i].dir_y = 0;
        sim->robots[i].batterie = BATTERIE_MAX_ROBOT;
        sim->robots[i].accum_recharge = 0.0f;
        sim->robots[i].charge = 0;
        sim->robots[i].en_panne = false;
        sim->robots[i].en_recharge_auto = false;
        sim->robots[i].cible_actuelle = pos_depart;
        sim->robots[i].a_cible = false;
        snprintf(sim->robots[i].statut, sizeof(sim->robots[i].statut), "R%d : Pret (IA active)", i + 1);
    }
    sim->robot_actif_manuel = 0;

    sim->dechets_recycles = 0;
    sim->tour = 0;
    sim->en_cours = true;

    for (int t = 0; t < 4; t++) {
        sim->stats.detectes[t] = 0;
        sim->stats.recycles[t] = 0;
    }

    for (int i = 0; i < 16; i++) {
        generer_dechet_aleatoire(sim);
    }
    detecter_dechets_autour_drone(sim);
}

void basculer_mode_simulation(Simulation *sim) {
    if (sim->mode == MODE_MANUEL) {
        sim->mode = MODE_AUTOMATIQUE;
        strcpy(sim->statut_drone, "Mode AUTO : scan autonome");
        for (int i = 0; i < NB_ROBOTS; i++) {
            if (sim->robots[i].batterie > 0) {
                snprintf(sim->robots[i].statut, sizeof(sim->robots[i].statut), "R%d : Recherche dechet", i + 1);
            }
        }
    } else {
        sim->mode = MODE_MANUEL;
        sim->drone_en_recharge_auto = false;
        strcpy(sim->statut_drone, "Mode MANUEL : ZQSD");
        for (int i = 0; i < NB_ROBOTS; i++) {
            sim->robots[i].en_recharge_auto = false;
            if (sim->robots[i].batterie > 0) {
                snprintf(sim->robots[i].statut, sizeof(sim->robots[i].statut),
                         i == sim->robot_actif_manuel ? "R%d : Actif (IJKL)" : "R%d : En veille (TAB)", i + 1);
            }
        }
    }
}

void generer_dechet_aleatoire(Simulation *sim) {
    for (int tentatives = 0; tentatives < 200; tentatives++) {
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
                 "+%d dechet(s) detecte(s) !", nouveaux_detectes);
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
                strcpy(sim->statut_drone, "Sur zone de recharge (+22%/s)");
            } else if (sim->batterie_drone == 0) {
                strcpy(sim->statut_drone, "EN PANNE (0%) ! Appel atelier");
            } else if (sim->batterie_drone <= 22) {
                strcpy(sim->statut_drone, "Batterie faible ! Cherche borne");
            } else {
                strcpy(sim->statut_drone, sim->mode == MODE_AUTOMATIQUE ? "Patrouille autonome..." : "Patrouille manuelle");
            }

            detecter_dechets_autour_drone(sim);
        } else {
            strcpy(sim->statut_drone, "Obstacle bloque le passage");
        }
    }
}

void deplacer_robot_index(Simulation *sim, int idx, int dx, int dy) {
    if (idx < 0 || idx >= NB_ROBOTS) return;
    RobotCollecte *rob = &sim->robots[idx];

    if (dx != 0 || dy != 0) {
        rob->dir_x = dx;
        rob->dir_y = dy;
    }

    if (rob->batterie <= 0) {
        rob->en_panne = true;
        snprintf(rob->statut, sizeof(rob->statut), "R%d : En panne (0%%) !", rob->id);
        return;
    }

    int nx = rob->pos.x + dx;
    int ny = rob->pos.y + dy;

    if (nx < 0 || nx >= COLONNES || ny < 0 || ny >= LIGNES) return;

    if (est_obstacle(sim->grille[ny][nx])) {
        snprintf(rob->statut, sizeof(rob->statut), "R%d : Obstacle devant", rob->id);
        return;
    }

    if (sim->grille[ny][nx] != CASE_CENTRE_COLLECTE && case_occupee_par_autre_robot(sim, idx, nx, ny)) {
        snprintf(rob->statut, sizeof(rob->statut), "R%d : Cede passage a un allie", rob->id);
        return;
    }

    rob->pos.x = nx;
    rob->pos.y = ny;
    rob->batterie--;
    rob->accum_recharge = 0.0f;
    snprintf(rob->statut, sizeof(rob->statut), "R%d : En mission", rob->id);

    if (sim->grille[ny][nx] == CASE_DECHET_DETECTE) {
        if (rob->charge < CAPACITE_ROBOT) {
            TypeDechet td = sim->types_dechets[ny][nx];
            sim->grille[ny][nx] = CASE_LIBRE;
            sim->types_dechets[ny][nx] = DECHET_AUCUN;
            rob->charge++;
            rob->a_cible = false;
            if (td >= DECHET_PLASTIQUE && td <= DECHET_VERRE) {
                sim->stats.recycles[td]++;
            }
            snprintf(rob->statut, sizeof(rob->statut), "R%d : Ramasse (%d/%d)", rob->id, rob->charge, CAPACITE_ROBOT);
        } else {
            snprintf(rob->statut, sizeof(rob->statut), "R%d : Benne pleine (3/3)", rob->id);
        }
    }

    if (sim->grille[ny][nx] == CASE_CENTRE_COLLECTE) {
        if (rob->charge > 0) {
            int nb = rob->charge;
            sim->dechets_recycles += nb;
            rob->charge = 0;
            rob->a_cible = false;
            snprintf(rob->statut, sizeof(rob->statut), "R%d : +%d trie(s) + Charge", rob->id, nb);
        } else {
            snprintf(rob->statut, sizeof(rob->statut), "R%d : Recharge au centre", rob->id);
        }
    } else if (sim->grille[ny][nx] == CASE_STATION_RECHARGE) {
        snprintf(rob->statut, sizeof(rob->statut), "R%d : Recharge sur borne", rob->id);
    } else if (rob->batterie == 0) {
        rob->en_panne = true;
        snprintf(rob->statut, sizeof(rob->statut), "R%d : EN PANNE (0%%) !", rob->id);
    } else if (rob->batterie <= 22) {
        snprintf(rob->statut, sizeof(rob->statut), "R%d : Batterie faible !", rob->id);
    }
}

// IA du drone avec hystérésis de recharge (évite tout aller-retour sur 2 cases)
static void ia_drone(Simulation *sim) {
    if (sim->batterie_drone <= 0) return;

    TypeCase case_actuelle = sim->grille[sim->drone.y][sim->drone.x];

    // Activation du cycle de recharge sous 26%, désactivation uniquement une fois revenu à >= 90%
    if (sim->batterie_drone <= 26) {
        sim->drone_en_recharge_auto = true;
    } else if (sim->batterie_drone >= (BATTERIE_MAX_DRONE * 90) / 100) {
        sim->drone_en_recharge_auto = false;
    }

    if (sim->drone_en_recharge_auto) {
        if (case_actuelle == CASE_STATION_RECHARGE || case_actuelle == CASE_CENTRE_COLLECTE) {
            int pct = (sim->batterie_drone * 100) / BATTERIE_MAX_DRONE;
            snprintf(sim->statut_drone, sizeof(sim->statut_drone), "AUTO : Recharge (%d%%/90%%)", pct);
            return;
        }
        Position borne = trouver_point_recharge_le_plus_proche(sim, sim->drone, false);
        Position pas;
        if (calculer_prochain_pas_bfs(sim, sim->drone, borne, -1, false, &pas)) {
            deplacer_drone(sim, pas.x - sim->drone.x, pas.y - sim->drone.y);
            strcpy(sim->statut_drone, "AUTO : Rejoint borne recharge");
            return;
        }
    }

    Position cible_scan = {-1, -1};
    int dist_min = 999999;
    for (int y = 0; y < LIGNES; y++) {
        for (int x = 0; x < COLONNES; x++) {
            if (sim->grille[y][x] == CASE_DECHET_CACHE) {
                int d = abs(x - sim->drone.x) + abs(y - sim->drone.y);
                if (d < dist_min) {
                    dist_min = d;
                    cible_scan = (Position){x, y};
                }
            }
        }
    }

    if (cible_scan.x != -1) {
        Position pas;
        if (calculer_prochain_pas_bfs(sim, sim->drone, cible_scan, -1, false, &pas)) {
            deplacer_drone(sim, pas.x - sim->drone.x, pas.y - sim->drone.y);
            return;
        }
    }

    int nx = sim->drone.x + sim->dir_patrouille_x;
    if (nx >= 1 && nx < COLONNES - 1 && !est_obstacle(sim->grille[sim->drone.y][nx])) {
        deplacer_drone(sim, sim->dir_patrouille_x, 0);
    } else {
        sim->dir_patrouille_x = -sim->dir_patrouille_x;
        int ny = sim->drone.y + sim->dir_patrouille_y * 2;
        if (ny < 1 || ny >= LIGNES - 1) {
            sim->dir_patrouille_y = -sim->dir_patrouille_y;
            ny = sim->drone.y + sim->dir_patrouille_y;
        }
        if (ny >= 0 && ny < LIGNES && !est_obstacle(sim->grille[ny][sim->drone.x])) {
            deplacer_drone(sim, 0, (ny > sim->drone.y) ? 1 : -1);
        }
    }
}

// Calcule la longueur exacte du chemin BFS (contourne les obstacles) pour comparer les vraies distances
static int longueur_chemin_bfs(const Simulation *sim, Position depart, Position cible) {
    if (depart.x == cible.x && depart.y == cible.y) return 0;

    bool visite[LIGNES][COLONNES] = {{false}};
    int dist[LIGNES][COLONNES];
    Position file[LIGNES * COLONNES];
    int tete = 0, queue = 0;

    visite[depart.y][depart.x] = true;
    dist[depart.y][depart.x] = 0;
    file[queue++] = depart;

    const int dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

    while (tete < queue) {
        Position cur = file[tete++];
        int d_cur = dist[cur.y][cur.x];

        for (int i = 0; i < 4; i++) {
            int nx = cur.x + dirs[i][0];
            int ny = cur.y + dirs[i][1];
            if (nx < 0 || nx >= COLONNES || ny < 0 || ny >= LIGNES) continue;
            if (visite[ny][nx]) continue;
            if (est_obstacle(sim->grille[ny][nx])) continue;

            if (nx == cible.x && ny == cible.y) {
                return d_cur + 1;
            }
            visite[ny][nx] = true;
            dist[ny][nx] = d_cur + 1;
            file[queue++] = (Position){nx, ny};
        }
    }
    return 999999;
}

// Attribution centralisée 1-pour-1 (un déchet = au maximum UN robot, strictement le plus proche)
static void attribuer_cibles_dechets_exclusives(const Simulation *sim, Position cibles_out[NB_ROBOTS], bool a_cible_out[NB_ROBOTS]) {
    for (int i = 0; i < NB_ROBOTS; i++) {
        cibles_out[i] = (Position){-1, -1};
        a_cible_out[i] = false;
    }

    Position dechets[LIGNES * COLONNES];
    int nb_dechets = 0;
    for (int y = 0; y < LIGNES; y++) {
        for (int x = 0; x < COLONNES; x++) {
            if (sim->grille[y][x] == CASE_DECHET_DETECTE) {
                dechets[nb_dechets++] = (Position){x, y};
            }
        }
    }
    if (nb_dechets == 0) return;

    // Identifier les robots disponibles pour une collecte
    bool robot_dispo[NB_ROBOTS] = {false};
    for (int r = 0; r < NB_ROBOTS; r++) {
        const RobotCollecte *rob = &sim->robots[r];
        if (rob->batterie > 0 && !rob->en_recharge_auto && rob->charge < CAPACITE_ROBOT) {
            robot_dispo[r] = true;
        }
    }

    // Matrice des distances réelles (BFS) entre chaque robot disponible et chaque déchet détecté
    int couts[NB_ROBOTS][LIGNES * COLONNES];
    for (int r = 0; r < NB_ROBOTS; r++) {
        for (int d = 0; d < nb_dechets; d++) {
            if (!robot_dispo[r]) {
                couts[r][d] = 999999;
            } else {
                int dist = longueur_chemin_bfs(sim, sim->robots[r].pos, dechets[d]);
                // Léger bonus de continuité (-1) si ce robot visait déjà ce déchet (évite tout changement d'avis à égalité)
                if (dist < 999999 &&
                    sim->robots[r].a_cible &&
                    sim->robots[r].cible_actuelle.x == dechets[d].x &&
                    sim->robots[r].cible_actuelle.y == dechets[d].y &&
                    dist > 0) {
                    dist -= 1;
                }
                couts[r][d] = dist;
            }
        }
    }

    // Appariement glouton global sur la matrice (robot, déchet) par distance minimale croissante :
    // garantit qu'un déchet n'est jamais assigné à deux robots et que le plus proche l'obtient toujours.
    bool dechet_pris[LIGNES * COLONNES] = {false};
    int nb_assignes = 0;

    while (nb_assignes < NB_ROBOTS && nb_assignes < nb_dechets) {
        int meilleur_r = -1;
        int meilleur_d = -1;
        int meilleur_cout = 999999;

        for (int r = 0; r < NB_ROBOTS; r++) {
            if (!robot_dispo[r] || a_cible_out[r]) continue;
            for (int d = 0; d < nb_dechets; d++) {
                if (dechet_pris[d]) continue;
                if (couts[r][d] < meilleur_cout) {
                    meilleur_cout = couts[r][d];
                    meilleur_r = r;
                    meilleur_d = d;
                }
            }
        }

        if (meilleur_r == -1 || meilleur_d == -1) break;

        a_cible_out[meilleur_r] = true;
        cibles_out[meilleur_r] = dechets[meilleur_d];
        dechet_pris[meilleur_d] = true;
        nb_assignes++;
    }
}

// IA des robots avec hystérésis de recharge et affectation exclusive des déchets
static void ia_robot(Simulation *sim, int idx, bool a_dechet_assigne, Position dechet_assigne) {
    RobotCollecte *rob = &sim->robots[idx];
    if (rob->batterie <= 0) return;

    TypeCase tc = sim->grille[rob->pos.y][rob->pos.x];

    // Seuil d'entrée en recharge : <= 24 (30%). Sortie uniquement quand batterie >= 90% (72) !
    if (rob->batterie <= 24) {
        rob->en_recharge_auto = true;
    } else if (rob->batterie >= (BATTERIE_MAX_ROBOT * 90) / 100) {
        rob->en_recharge_auto = false;
    }

    // 1. Cycle de recharge verrouillé jusqu'à 90%
    if (rob->en_recharge_auto) {
        if (tc == CASE_STATION_RECHARGE || tc == CASE_CENTRE_COLLECTE) {
            rob->a_cible = false;
            int pct = (rob->batterie * 100) / BATTERIE_MAX_ROBOT;
            snprintf(rob->statut, sizeof(rob->statut), "R%d : Recharge (%d%%/90%%)", rob->id, pct);
            return;
        }
        Position borne = trouver_point_recharge_le_plus_proche(sim, rob->pos, false);
        rob->cible_actuelle = borne;
        rob->a_cible = true;
        Position pas;
        if (calculer_prochain_pas_bfs(sim, rob->pos, borne, idx, true, &pas)) {
            deplacer_robot_index(sim, idx, pas.x - rob->pos.x, pas.y - rob->pos.y);
            snprintf(rob->statut, sizeof(rob->statut), "R%d : Rejoint borne", rob->id);
            return;
        }
    }

    // 2. Si benne pleine (3/3) OU (benne >= 1 et aucun déchet ne lui est attribué) -> vider au centre de tri
    if (rob->charge >= CAPACITE_ROBOT || (rob->charge > 0 && !a_dechet_assigne)) {
        Position centre = trouver_point_recharge_le_plus_proche(sim, rob->pos, true);
        rob->cible_actuelle = centre;
        rob->a_cible = true;
        Position pas;
        if (calculer_prochain_pas_bfs(sim, rob->pos, centre, idx, true, &pas)) {
            deplacer_robot_index(sim, idx, pas.x - rob->pos.x, pas.y - rob->pos.y);
            snprintf(rob->statut, sizeof(rob->statut), "R%d : Retour centre (%d/3)", rob->id, rob->charge);
            return;
        }
    }

    // 3. Collecter uniquement le déchet qui lui est exclusivement attribué
    if (a_dechet_assigne && dechet_assigne.x != -1) {
        rob->cible_actuelle = dechet_assigne;
        rob->a_cible = true;
        Position pas;
        if (calculer_prochain_pas_bfs(sim, rob->pos, dechet_assigne, idx, true, &pas)) {
            deplacer_robot_index(sim, idx, pas.x - rob->pos.x, pas.y - rob->pos.y);
            snprintf(rob->statut, sizeof(rob->statut), "R%d : Cible (%d,%d)", rob->id, dechet_assigne.x, dechet_assigne.y);
            return;
        }
    }

    // 4. Aucun déchet libre à collecter -> reste en veille immobile (n'empiète pas sur les alliés)
    rob->a_cible = false;
    snprintf(rob->statut, sizeof(rob->statut), "R%d : En veille (pret)", rob->id);
}

void executer_tour_automatique(Simulation *sim) {
    if (!sim->en_cours || sim->mode != MODE_AUTOMATIQUE) return;

    ia_drone(sim);

    Position cibles[NB_ROBOTS];
    bool a_cible[NB_ROBOTS];
    attribuer_cibles_dechets_exclusives(sim, cibles, a_cible);

    for (int i = 0; i < NB_ROBOTS; i++) {
        ia_robot(sim, i, a_cible[i], cibles[i]);
    }

    sim->tour++;
    if (sim->tour % 14 == 0) {
        generer_dechet_aleatoire(sim);
        detecter_dechets_autour_drone(sim);
    }
}

void mettre_a_jour_recharges_temps_reel(Simulation *sim, float dt) {
    bool drone_remorque = (sim->etat_tech == TECH_VERS_RECHARGE && sim->cible_type == 1);
    TypeCase case_drone = sim->grille[sim->drone.y][sim->drone.x];

    if (!drone_remorque && (case_drone == CASE_STATION_RECHARGE || case_drone == CASE_CENTRE_COLLECTE)) {
        if (sim->batterie_drone < BATTERIE_MAX_DRONE) {
            sim->accum_recharge_drone += (0.25f * (float)BATTERIE_MAX_DRONE) * dt;
            if (sim->accum_recharge_drone >= 1.0f) {
                int gain = (int)sim->accum_recharge_drone;
                sim->batterie_drone += gain;
                sim->accum_recharge_drone -= (float)gain;
                if (sim->batterie_drone >= BATTERIE_MAX_DRONE) {
                    sim->batterie_drone = BATTERIE_MAX_DRONE;
                    sim->accum_recharge_drone = 0.0f;
                    sim->drone_en_recharge_auto = false;
                    strcpy(sim->statut_drone, "Drone : Batterie 100%");
                }
            }
        }
    } else {
        sim->accum_recharge_drone = 0.0f;
    }

    for (int i = 0; i < NB_ROBOTS; i++) {
        RobotCollecte *rob = &sim->robots[i];
        bool rob_remorque = (sim->etat_tech == TECH_VERS_RECHARGE && sim->cible_type == 2 && sim->cible_robot_idx == i);
        TypeCase case_rob = sim->grille[rob->pos.y][rob->pos.x];

        if (!rob_remorque && (case_rob == CASE_STATION_RECHARGE || case_rob == CASE_CENTRE_COLLECTE)) {
            if (rob->batterie < BATTERIE_MAX_ROBOT) {
                rob->accum_recharge += (0.25f * (float)BATTERIE_MAX_ROBOT) * dt;
                if (rob->accum_recharge >= 1.0f) {
                    int gain = (int)rob->accum_recharge;
                    rob->batterie += gain;
                    rob->accum_recharge -= (float)gain;
                    if (rob->batterie >= BATTERIE_MAX_ROBOT) {
                        rob->batterie = BATTERIE_MAX_ROBOT;
                        rob->accum_recharge = 0.0f;
                        rob->en_panne = false;
                        rob->en_recharge_auto = false;
                        snprintf(rob->statut, sizeof(rob->statut), "R%d : Batterie 100%%", rob->id);
                    }
                }
            }
        } else {
            rob->accum_recharge = 0.0f;
        }
    }
}

void mettre_a_jour_technicien(Simulation *sim) {
    if (sim->etat_tech == TECH_INACTIF) {
        if (sim->batterie_drone <= 0) {
            sim->etat_tech = TECH_VERS_UNITE;
            sim->cible_type = 1;
            sim->cible_robot_idx = -1;
            strcpy(sim->statut_tech, "Secours Drone en panne");
        } else {
            for (int i = 0; i < NB_ROBOTS; i++) {
                if (sim->robots[i].batterie <= 0) {
                    sim->etat_tech = TECH_VERS_UNITE;
                    sim->cible_type = 2;
                    sim->cible_robot_idx = i;
                    snprintf(sim->statut_tech, sizeof(sim->statut_tech), "Secours Robot R%d", i + 1);
                    break;
                }
            }
        }
        if (sim->etat_tech == TECH_INACTIF) {
            strcpy(sim->statut_tech, "En veille au poste atelier");
            return;
        }
    }

    if (sim->etat_tech == TECH_VERS_UNITE) {
        Position pos_unite = (sim->cible_type == 1)
                             ? sim->drone
                             : sim->robots[sim->cible_robot_idx].pos;
        if (sim->technicien.x == pos_unite.x && sim->technicien.y == pos_unite.y) {
            sim->destination_tech = trouver_point_recharge_le_plus_proche(sim, pos_unite, false);
            sim->etat_tech = TECH_VERS_RECHARGE;
            if (sim->cible_type == 1) {
                strcpy(sim->statut_tech, "Remorquage Drone -> borne");
            } else {
                snprintf(sim->statut_tech, sizeof(sim->statut_tech), "Remorquage R%d -> borne", sim->cible_robot_idx + 1);
            }
        } else {
            avancer_technicien_vers(sim, pos_unite);
        }
    } else if (sim->etat_tech == TECH_VERS_RECHARGE) {
        if (sim->technicien.x == sim->destination_tech.x && sim->technicien.y == sim->destination_tech.y) {
            if (sim->cible_type == 1) {
                sim->drone = sim->destination_tech;
                sim->batterie_drone = 2;
                sim->drone_en_recharge_auto = true;
                strcpy(sim->statut_drone, "Depose borne : recharge...");
                detecter_dechets_autour_drone(sim);
            } else if (sim->cible_type == 2 && sim->cible_robot_idx >= 0) {
                RobotCollecte *rob = &sim->robots[sim->cible_robot_idx];
                rob->pos = sim->destination_tech;
                rob->batterie = 2;
                rob->en_panne = false;
                rob->en_recharge_auto = true;
                snprintf(rob->statut, sizeof(rob->statut), "R%d : Recharge borne...", rob->id);
                if (sim->grille[rob->pos.y][rob->pos.x] == CASE_CENTRE_COLLECTE && rob->charge > 0) {
                    sim->dechets_recycles += rob->charge;
                    rob->charge = 0;
                }
            }
            strcpy(sim->statut_tech, "Retour vers poste atelier");
            sim->cible_type = 0;
            sim->cible_robot_idx = -1;
            sim->etat_tech = TECH_RETOUR_POSTE;
        } else {
            avancer_technicien_vers(sim, sim->destination_tech);
            if (sim->cible_type == 1) {
                sim->drone = sim->technicien;
                strcpy(sim->statut_drone, "Remorque par technicien");
            } else if (sim->cible_type == 2 && sim->cible_robot_idx >= 0) {
                sim->robots[sim->cible_robot_idx].pos = sim->technicien;
                snprintf(sim->robots[sim->cible_robot_idx].statut, 64, "R%d : Remorque...", sim->cible_robot_idx + 1);
            }
        }
    } else if (sim->etat_tech == TECH_RETOUR_POSTE) {
        if (sim->batterie_drone <= 0) {
            sim->etat_tech = TECH_VERS_UNITE;
            sim->cible_type = 1;
            strcpy(sim->statut_tech, "Bifurque vers Drone");
            return;
        }
        for (int i = 0; i < NB_ROBOTS; i++) {
            if (sim->robots[i].batterie <= 0) {
                sim->etat_tech = TECH_VERS_UNITE;
                sim->cible_type = 2;
                sim->cible_robot_idx = i;
                snprintf(sim->statut_tech, sizeof(sim->statut_tech), "Bifurque vers R%d", i + 1);
                return;
            }
        }

        if (sim->technicien.x == sim->poste_technicien.x && sim->technicien.y == sim->poste_technicien.y) {
            sim->etat_tech = TECH_INACTIF;
            strcpy(sim->statut_tech, "En veille au poste atelier");
        } else {
            avancer_technicien_vers(sim, sim->poste_technicien);
        }
    }
}
