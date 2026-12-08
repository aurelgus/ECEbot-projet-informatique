#ifndef AFFICHAGE_H
#define AFFICHAGE_H

#include "simulation.h"

void init_affichage(void);
void afficher_simulation(Simulation *sim, float dt);
void fermer_affichage(void);

#endif
