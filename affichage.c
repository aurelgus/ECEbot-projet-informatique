#include "affichage.h"
#include "affichage_console.h"
#include <stdio.h>

void init_affichage(void) {
    clrscr();
    hide_cursor();
}

void fermer_affichage(void) {
    set_color(WHITE, BLACK);
    show_cursor();
}

void afficher_simulation(const Simulation *sim) {
    int ligne = 0;

    gotoxy(0, ligne++);
    text_color(LIGHTGREEN);
    printf("=== ECOBOTS : PROTECTION DE LA RESERVE NATURELLE ===               ");

    gotoxy(0, ligne++);
    text_color(LIGHTGRAY);
    printf("  +");
    for (int x = 0; x < COLONNES; x++) printf("--");
    printf("+     ");

    for (int y = 0; y < LIGNES; y++) {
        gotoxy(0, ligne++);
        text_color(LIGHTGRAY);
        printf("  |");

        for (int x = 0; x < COLONNES; x++) {
            bool est_drone = (x == sim->drone.x && y == sim->drone.y);
            bool est_robot = (x == sim->robot.x && y == sim->robot.y);
            bool est_tech_actif = (sim->etat_tech != TECH_INACTIF &&
                                   x == sim->technicien.x && y == sim->technicien.y);

            if (est_tech_actif) {
                text_color(LIGHTRED);
                printf("T ");
            } else if (est_drone && est_robot) {
                text_color(LIGHTCYAN);
                printf("DR");
            } else if (est_drone) {
                text_color(LIGHTCYAN);
                printf("D ");
            } else if (est_robot) {
                text_color(YELLOW);
                printf("R ");
            } else {
                switch (sim->grille[y][x]) {
                    case CASE_LIBRE:
                    case CASE_DECHET_CACHE:
                        text_color(DARKGRAY);
                        printf(". ");
                        break;
                    case CASE_OBSTACLE_FORET:
                        text_color(GREEN);
                        printf("##");
                        break;
                    case CASE_OBSTACLE_EAU:
                        text_color(CYAN);
                        printf("~~");
                        break;
                    case CASE_CENTRE_COLLECTE:
                        text_color(LIGHTBLUE);
                        printf("C ");
                        break;
                    case CASE_STATION_RECHARGE:
                        text_color(LIGHTMAGENTA);
                        printf("S ");
                        break;
                    case CASE_POSTE_TECHNICIEN:
                        text_color(BROWN);
                        printf(sim->etat_tech == TECH_INACTIF ? "T " : "t ");
                        break;
                    case CASE_DECHET_DETECTE:
                        switch (sim->types_dechets[y][x]) {
                            case DECHET_PLASTIQUE:
                                text_color(LIGHTRED);
                                printf("P ");
                                break;
                            case DECHET_METAL:
                                text_color(WHITE);
                                printf("M ");
                                break;
                            case DECHET_VERRE:
                                text_color(LIGHTGREEN);
                                printf("V ");
                                break;
                            default:
                                text_color(LIGHTRED);
                                printf("! ");
                                break;
                        }
                        break;
                }
            }
        }
        text_color(LIGHTGRAY);
        printf("|     ");
    }

    gotoxy(0, ligne++);
    text_color(LIGHTGRAY);
    printf("  +");
    for (int x = 0; x < COLONNES; x++) printf("--");
    printf("+     ");

    gotoxy(0, ligne++);
    text_color(WHITE);
    printf("  Tour:%-3d | Bat.Drone:", sim->tour);
    text_color(sim->batterie_drone > 15 ? LIGHTCYAN : LIGHTRED);
    printf("%2d/%d", sim->batterie_drone, BATTERIE_MAX_DRONE);

    text_color(WHITE);
    printf(" | Bat.Robot:");
    text_color(sim->batterie_robot > 15 ? YELLOW : LIGHTRED);
    printf("%2d/%d", sim->batterie_robot, BATTERIE_MAX_ROBOT);

    text_color(WHITE);
    printf(" | Benne:%d/%d | Score:", sim->charge_robot, CAPACITE_ROBOT);
    text_color(LIGHTGREEN);
    printf("%-3d   ", sim->dechets_recycles);

    gotoxy(0, ligne++);
    text_color(LIGHTGRAY);
    printf("  Stats (Detectes/Tries) -> ");
    text_color(LIGHTRED);   printf("Plastique(P): %d/%d  ", sim->stats.detectes[DECHET_PLASTIQUE], sim->stats.recycles[DECHET_PLASTIQUE]);
    text_color(WHITE);      printf("Metal(M): %d/%d  ",     sim->stats.detectes[DECHET_METAL],     sim->stats.recycles[DECHET_METAL]);
    text_color(LIGHTGREEN); printf("Verre(V): %d/%d      ", sim->stats.detectes[DECHET_VERRE],     sim->stats.recycles[DECHET_VERRE]);

    gotoxy(0, ligne++);
    text_color(YELLOW);
    printf("  Info : %-72s", sim->message_alerte);

    gotoxy(0, ligne++);
    text_color(LIGHTGRAY);
    printf("  ");
    text_color(LIGHTCYAN);    printf("D"); text_color(LIGHTGRAY); printf(":Drone(ZQSD) ");
    text_color(YELLOW);       printf("R"); text_color(LIGHTGRAY); printf(":Robot(IJKL) ");
    text_color(BROWN);        printf("T"); text_color(LIGHTGRAY); printf(":Tech(Auto) ");
    text_color(LIGHTBLUE);    printf("C"); text_color(LIGHTGRAY); printf(":Centre ");
    text_color(LIGHTMAGENTA); printf("S"); text_color(LIGHTGRAY); printf(":Borne ");
    text_color(GREEN);        printf("##"); text_color(LIGHTGRAY); printf(":Foret ");
    text_color(CYAN);         printf("~~"); text_color(LIGHTGRAY); printf(":Eau [N:Carte | X:Quitter]");
}
