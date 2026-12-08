#include <stdio.h>
#include "raylib.h"
#include "simulation.h"
#include "affichage.h"

int main(void) {
    Simulation sim;
    float timer_tech = 0.0f;
    float timer_auto = 0.0f;
    float timer_hold_drone = 0.0f;
    float timer_hold_robot = 0.0f;

    init_affichage();
    init_simulation(&sim);

    while (sim.en_cours && !WindowShouldClose()) {
        float dt = GetFrameTime();

        // Détection fiable de la touche M sur clavier AZERTY français (KEY_M = 77, KEY_SEMICOLON = 59 selon mapping GLFW/AZERTY)
        bool touche_mode_pressee = IsKeyPressed(KEY_M) || IsKeyPressed(KEY_SEMICOLON);
        int caractere = 0;
        while ((caractere = GetCharPressed()) > 0) {
            if (caractere == 'm' || caractere == 'M') {
                touche_mode_pressee = true;
            }
        }
        if (touche_mode_pressee) {
            basculer_mode_simulation(&sim);
        }

        // Sélection du robot actif (R1 -> R2 -> R3) en mode manuel via TAB
        if (IsKeyPressed(KEY_TAB)) {
            sim.robot_actif_manuel = (sim.robot_actif_manuel + 1) % NB_ROBOTS;
        }

        if (sim.mode == MODE_MANUEL) {
            bool action_effectuee = false;

            int dx_d = 0, dy_d = 0;
            if (IsKeyDown(KEY_W) || IsKeyDown(KEY_Z)) dy_d = -1;
            else if (IsKeyDown(KEY_S)) dy_d = 1;
            else if (IsKeyDown(KEY_A) || IsKeyDown(KEY_Q)) dx_d = -1;
            else if (IsKeyDown(KEY_D)) dx_d = 1;

            if (dx_d != 0 || dy_d != 0) {
                bool appui_instantane = IsKeyPressed(KEY_W) || IsKeyPressed(KEY_Z) ||
                                        IsKeyPressed(KEY_S) || IsKeyPressed(KEY_A) ||
                                        IsKeyPressed(KEY_Q) || IsKeyPressed(KEY_D);
                timer_hold_drone += dt;
                if (appui_instantane || timer_hold_drone >= 0.11f) {
                    timer_hold_drone = 0.0f;
                    deplacer_drone(&sim, dx_d, dy_d);
                    action_effectuee = true;
                }
            } else {
                timer_hold_drone = 0.0f;
            }

            int dx_r = 0, dy_r = 0;
            if (IsKeyDown(KEY_I)) dy_r = -1;
            else if (IsKeyDown(KEY_K)) dy_r = 1;
            else if (IsKeyDown(KEY_J)) dx_r = -1;
            else if (IsKeyDown(KEY_L)) dx_r = 1;

            if (dx_r != 0 || dy_r != 0) {
                bool appui_instantane = IsKeyPressed(KEY_I) || IsKeyPressed(KEY_K) ||
                                        IsKeyPressed(KEY_J) || IsKeyPressed(KEY_L);
                timer_hold_robot += dt;
                if (appui_instantane || timer_hold_robot >= 0.11f) {
                    timer_hold_robot = 0.0f;
                    deplacer_robot_index(&sim, sim.robot_actif_manuel, dx_r, dy_r);
                    action_effectuee = true;
                }
            } else {
                timer_hold_robot = 0.0f;
            }

            if (action_effectuee && sim.en_cours) {
                sim.tour++;
                if (sim.tour % 12 == 0) {
                    generer_dechet_aleatoire(&sim);
                    detecter_dechets_autour_drone(&sim);
                }
            }
        } else {
            timer_auto += dt;
            if (timer_auto >= 0.16f) {
                timer_auto = 0.0f;
                executer_tour_automatique(&sim);
            }
        }

        if (IsKeyPressed(KEY_N)) {
            init_simulation(&sim);
        } else if (IsKeyPressed(KEY_X)) {
            sim.en_cours = false;
        }

        if (sim.en_cours) {
            mettre_a_jour_recharges_temps_reel(&sim, dt);
        }

        bool unite_en_panne = (sim.batterie_drone <= 0);
        for (int i = 0; i < NB_ROBOTS; i++) {
            if (sim.robots[i].batterie <= 0) unite_en_panne = true;
        }

        if (sim.en_cours && (sim.etat_tech != TECH_INACTIF || unite_en_panne)) {
            timer_tech += dt;
            if (timer_tech >= 0.11f) {
                timer_tech = 0.0f;
                mettre_a_jour_technicien(&sim);
            }
        } else {
            timer_tech = 0.0f;
        }

        afficher_simulation(&sim, dt);
    }

    fermer_affichage();
    printf("\n=== BILAN DE LA SIMULATION ===\n");
    printf("Dechets recycles : %d\n", sim.dechets_recycles);
    printf("- Plastique : %d detectes / %d tries\n", sim.stats.detectes[DECHET_PLASTIQUE], sim.stats.recycles[DECHET_PLASTIQUE]);
    printf("- Metal     : %d detectes / %d tries\n", sim.stats.detectes[DECHET_METAL],     sim.stats.recycles[DECHET_METAL]);
    printf("- Verre     : %d detectes / %d tries\n", sim.stats.detectes[DECHET_VERRE],     sim.stats.recycles[DECHET_VERRE]);
    return 0;
}
