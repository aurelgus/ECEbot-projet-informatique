#include <stdio.h>
#include <ctype.h>
#include "affichage_console.h"
#include "simulation.h"
#include "affichage.h"

int main(void) {
    Simulation sim;
    int compteur_temps_tech = 0;

    init_affichage();
    init_simulation(&sim);
    afficher_simulation(&sim);

    while (sim.en_cours) {
        // 1. Gestion des entrées clavier du joueur
        if (kbhit()) {
            char touche = (char)tolower(getch());
            bool action_effectuee = true;

            switch (touche) {
                // Commandes Drone (ZQSD)
                case 'z': deplacer_drone(&sim, 0, -1); break;
                case 's': deplacer_drone(&sim, 0,  1); break;
                case 'q': deplacer_drone(&sim, -1, 0); break;
                case 'd': deplacer_drone(&sim,  1, 0); break;

                // Commandes Robot (IJKL)
                case 'i': deplacer_robot(&sim, 0, -1); break;
                case 'k': deplacer_robot(&sim, 0,  1); break;
                case 'j': deplacer_robot(&sim, -1, 0); break;
                case 'l': deplacer_robot(&sim,  1, 0); break;

                // Recommencer une nouvelle carte aléatoire (N)
                case 'n':
                    init_affichage();
                    init_simulation(&sim);
                    afficher_simulation(&sim);
                    action_effectuee = false;
                    break;

                // Quitter (X)
                case 'x':
                    sim.en_cours = false;
                    break;

                default:
                    action_effectuee = false;
                    break;
            }

            if (action_effectuee && sim.en_cours) {
                sim.tour++;
                recharger_unites_sur_station(&sim);

                // Apparition aléatoire d'un déchet tous les 12 tours
                if (sim.tour % 12 == 0) {
                    generer_dechet_aleatoire(&sim);
                    detecter_dechets_autour_drone(&sim);
                }
                afficher_simulation(&sim);
            }
        }

        // 2. Déplacement AUTOMATIQUE en temps réel du technicien en cas de panne
        if (sim.en_cours && (sim.etat_tech != TECH_INACTIF || sim.batterie_drone <= 0 || sim.batterie_robot <= 0)) {
            compteur_temps_tech++;
            if (compteur_temps_tech >= 7) { // Avance automatiquement toutes les 140 ms
                compteur_temps_tech = 0;
                mettre_a_jour_technicien(&sim);
                afficher_simulation(&sim);
            }
        } else {
            compteur_temps_tech = 0;
        }

        Sleep(20);
    }

    fermer_affichage();
    printf("\n=== BILAN DE LA SIMULATION ===\n");
    printf("Score total (dechets deposes au centre) : %d\n", sim.dechets_recycles);
    printf("- Plastique : %d detectes / %d tries\n", sim.stats.detectes[DECHET_PLASTIQUE], sim.stats.recycles[DECHET_PLASTIQUE]);
    printf("- Metal     : %d detectes / %d tries\n", sim.stats.detectes[DECHET_METAL],     sim.stats.recycles[DECHET_METAL]);
    printf("- Verre     : %d detectes / %d tries\n", sim.stats.detectes[DECHET_VERRE],     sim.stats.recycles[DECHET_VERRE]);
    return 0;
}
