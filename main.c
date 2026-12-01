#include <stdio.h>
#include "raylib.h"
#include "simulation.h"
#include "affichage.h"

int main(void) {
    Simulation sim;
    float timer_tech = 0.0f;
    float timer_hold_drone = 0.0f;
    float timer_hold_robot = 0.0f;

    init_affichage();
    init_simulation(&sim);

    while (sim.en_cours && !WindowShouldClose()) {
        float dt = GetFrameTime();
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
                deplacer_robot(&sim, dx_r, dy_r);
                action_effectuee = true;
            }
        } else {
            timer_hold_robot = 0.0f;
        }

        if (IsKeyPressed(KEY_N)) {
            init_simulation(&sim);
            action_effectuee = false;
        } else if (IsKeyPressed(KEY_X)) {
            sim.en_cours = false;
            action_effectuee = false;
        }

        if (action_effectuee && sim.en_cours) {
            sim.tour++;
            // Apparition de nouveaux déchets légèrement plus fréquente sur la grande carte 35x25
            if (sim.tour % 10 == 0) {
                generer_dechet_aleatoire(&sim);
                detecter_dechets_autour_drone(&sim);
            }
        }

        if (sim.en_cours) {
            mettre_a_jour_recharges_temps_reel(&sim, dt);
        }

        if (sim.en_cours && (sim.etat_tech != TECH_INACTIF || sim.batterie_drone <= 0 || sim.batterie_robot <= 0)) {
            timer_tech += dt;
            if (timer_tech >= 0.12f) {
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
