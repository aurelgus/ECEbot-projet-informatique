#include "affichage.h"
#include "raylib.h"
#include <stdio.h>
#include <math.h>

#define TAILLE_CASE 44
#define MARGE_X 24
#define MARGE_Y 64
#define LARGEUR_GRILLE (COLONNES * TAILLE_CASE)
#define HAUTEUR_GRILLE (LIGNES * TAILLE_CASE)
#define LARGEUR_HUD 385
#define LARGEUR_FENETRE (MARGE_X * 3 + LARGEUR_GRILLE + LARGEUR_HUD)
#define HAUTEUR_FENETRE (MARGE_Y + HAUTEUR_GRILLE + 28)

static Font police_ui;
static bool police_chargee = false;

// Positions visuelles interpolées pour des déplacements parfaitement fluides
static float vis_drone_x = -1.0f;
static float vis_drone_y = -1.0f;
static float vis_robot_x = -1.0f;
static float vis_robot_y = -1.0f;
static float vis_tech_x  = -1.0f;
static float vis_tech_y  = -1.0f;

void init_affichage(void) {
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(LARGEUR_FENETRE, HAUTEUR_FENETRE, "EcoBots - Simulation de Protection de la Reserve Naturelle");
    SetTargetFPS(60);

    // Polices modernes, esthétiques et très lisibles sous Windows (Bahnschrift / Calibri / Segoe UI)
    const char *chemins_polices[] = {
        "C:/Windows/Fonts/bahnschrift.ttf",
        "C:/Windows/Fonts/calibri.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf"
    };
    for (int i = 0; i < 4; i++) {
        if (FileExists(chemins_polices[i])) {
            police_ui = LoadFontEx(chemins_polices[i], 36, NULL, 250);
            SetTextureFilter(police_ui.texture, TEXTURE_FILTER_BILINEAR);
            police_chargee = true;
            break;
        }
    }
    if (!police_chargee) {
        police_ui = GetFontDefault();
    }
}

void fermer_affichage(void) {
    if (police_chargee) {
        UnloadFont(police_ui);
        police_chargee = false;
    }
    if (IsWindowReady()) {
        CloseWindow();
    }
}

static void ecrire_texte(const char *texte, float x, float y, float taille, Color couleur) {
    DrawTextEx(police_ui, texte, (Vector2){x, y}, taille, 0.6f, couleur);
}

static void dessiner_barre_progression(float x, float y, float w, float h, int val, int max_val, Color couleur_pleine) {
    float ratio = (max_val > 0) ? (float)val / (float)max_val : 0.0f;
    if (ratio < 0.0f) ratio = 0.0f;
    if (ratio > 1.0f) ratio = 1.0f;

    DrawRectangleRounded((Rectangle){x, y, w, h}, 0.4f, 8, (Color){32, 39, 47, 255});
    if (ratio > 0.0f) {
        DrawRectangleRounded((Rectangle){x, y, w * ratio, h}, 0.4f, 8, couleur_pleine);
    }
    DrawRectangleRoundedLines((Rectangle){x, y, w, h}, 0.4f, 8, (Color){82, 96, 110, 255});
}

// =========================================================================
// ICÔNES ET DESIGNS VUE DU DESSUS (Bâtiments, Robot, Drone, Technicien)
// =========================================================================

// Centre de tri : bâtiment architectural avec toit bleu et symbole de recyclage
static void dessiner_centre_tri(float px, float py, float s) {
    float cx = px + s * 0.5f;
    float cy = py + s * 0.5f;

    // Ombre et dalle béton
    DrawRectangleRounded((Rectangle){px + 3.0f, py + 4.0f, s - 6.0f, s - 6.0f}, 0.22f, 6, (Color){18, 42, 68, 170});
    DrawRectangleRounded((Rectangle){px + 3.0f, py + 2.0f, s - 6.0f, s - 6.0f}, 0.22f, 6, (Color){34, 112, 176, 255});
    DrawRectangleRoundedLines((Rectangle){px + 3.0f, py + 2.0f, s - 6.0f, s - 6.0f}, 0.22f, 6, (Color){185, 228, 255, 255});

    // Verrière centrale claire
    DrawCircle((int)cx, (int)cy, s * 0.30f, (Color){225, 245, 255, 240});

    // Triangle de recyclage vert émeraude à 3 flèches
    Color vert_tri = (Color){28, 168, 86, 255};
    Vector2 p1 = {cx, cy - 8.5f};
    Vector2 p2 = {cx + 8.0f, cy + 5.5f};
    Vector2 p3 = {cx - 8.0f, cy + 5.5f};
    DrawLineEx(p1, p2, 2.4f, vert_tri);
    DrawLineEx(p2, p3, 2.4f, vert_tri);
    DrawLineEx(p3, p1, 2.4f, vert_tri);
    DrawCircle((int)p1.x, (int)p1.y, 2.2f, vert_tri);
    DrawCircle((int)p2.x, (int)p2.y, 2.2f, vert_tri);
    DrawCircle((int)p3.x, (int)p3.y, 2.2f, vert_tri);
}

// Borne de recharge : plateforme énergétique avec éclair haute tension
static void dessiner_station_recharge(float px, float py, float s, float temps) {
    float cx = px + s * 0.5f;
    float cy = py + s * 0.5f;

    DrawRectangleRounded((Rectangle){px + 4.0f, py + 4.0f, s - 8.0f, s - 8.0f}, 0.28f, 6, (Color){92, 42, 128, 255});
    DrawRectangleRoundedLines((Rectangle){px + 4.0f, py + 4.0f, s - 8.0f, s - 8.0f}, 0.28f, 6, (Color){224, 176, 255, 255});

    // Anneau énergétique pulsant
    float r_anneau = s * 0.30f + sinf(temps * 3.5f) * 1.2f;
    DrawCircleLines((int)cx, (int)cy, r_anneau, (Color){255, 232, 102, 210});

    // Éclair doré central
    Vector2 t1[3] = {{cx + 2.0f, cy - 11.0f}, {cx - 6.0f, cy + 1.5f}, {cx + 1.0f, cy + 1.5f}};
    Vector2 t2[3] = {{cx - 2.0f, cy + 11.0f}, {cx + 6.0f, cy - 1.5f}, {cx - 1.0f, cy - 1.5f}};
    DrawTriangle(t1[0], t1[1], t1[2], (Color){255, 224, 72, 255});
    DrawTriangle(t2[0], t2[1], t2[2], (Color){255, 224, 72, 255});
}

// Poste du technicien : atelier orange avec clé à molette mécanique
static void dessiner_poste_technicien(float px, float py, float s) {
    float cx = px + s * 0.5f;
    float cy = py + s * 0.5f;

    DrawRectangleRounded((Rectangle){px + 4.0f, py + 4.0f, s - 8.0f, s - 8.0f}, 0.24f, 6, (Color){204, 84, 16, 255});
    DrawRectangleRoundedLines((Rectangle){px + 4.0f, py + 4.0f, s - 8.0f, s - 8.0f}, 0.24f, 6, (Color){255, 224, 185, 255});

    // Clé à molette blanche en diagonale
    DrawLineEx((Vector2){cx - 7.5f, cy + 7.5f}, (Vector2){cx + 6.5f, cy - 6.5f}, 4.2f, WHITE);
    DrawCircle((int)(cx - 8.0f), (int)(cy + 8.0f), 4.2f, WHITE);
    DrawCircle((int)(cx + 7.5f), (int)(cy - 7.5f), 5.2f, WHITE);
    // Encoche de la clé à molette
    DrawCircle((int)(cx + 9.2f), (int)(cy - 9.2f), 2.6f, (Color){204, 84, 16, 255});
}

// Robot collecteur vu du dessus (chenilles latérales, benne arrière, cabine avant et phares)
static void dessiner_robot_dessus(float rx, float ry, float s, int charge, int batterie, int dir_x, int dir_y) {
    float cx = rx + s * 0.5f;
    float cy = ry + s * 0.5f;

    // Ombre portée
    DrawRectangleRounded((Rectangle){rx + 5.0f, ry + 8.0f, s - 10.0f, s - 12.0f}, 0.28f, 6, (Color){0, 0, 0, 65});

    // Chenilles crantées gauche/droite ou haut/bas selon l'orientation
    bool vertical = (dir_y != 0 && dir_x == 0);
    if (!vertical) {
        // Chenilles haut et bas
        DrawRectangleRounded((Rectangle){rx + 6.0f, ry + 5.0f, s - 12.0f, 6.0f}, 0.4f, 4, (Color){38, 46, 54, 255});
        DrawRectangleRounded((Rectangle){rx + 6.0f, ry + s - 11.0f, s - 12.0f, 6.0f}, 0.4f, 4, (Color){38, 46, 54, 255});
        // Châssis jaune industriel
        DrawRectangleRounded((Rectangle){rx + 8.0f, ry + 9.0f, s - 16.0f, s - 18.0f}, 0.25f, 6, (Color){241, 196, 15, 255});
        DrawRectangleRoundedLines((Rectangle){rx + 8.0f, ry + 9.0f, s - 16.0f, s - 18.0f}, 0.25f, 6, (Color){52, 64, 74, 255});

        // Cabine avant et benne arrière selon dir_x
        float avant_x = (dir_x >= 0) ? (rx + s - 16.0f) : (rx + 10.0f);
        float benne_x = (dir_x >= 0) ? (rx + 10.0f) : (rx + s - 22.0f);
        DrawRectangleRounded((Rectangle){avant_x, ry + 12.0f, 6.0f, s - 24.0f}, 0.3f, 4, (Color){44, 62, 80, 255});
        DrawRectangleRounded((Rectangle){benne_x, ry + 12.0f, 12.0f, s - 24.0f}, 0.2f, 4, (Color){185, 145, 12, 255});

        // Pastilles de déchets dans la benne (0 à 3)
        for (int i = 0; i < charge && i < 3; i++) {
            DrawCircle((int)(benne_x + 6.0f), (int)(ry + 15.5f + i * 6.5f), 2.4f, (Color){46, 204, 113, 255});
        }
    } else {
        // Chenilles gauche et droite
        DrawRectangleRounded((Rectangle){rx + 5.0f, ry + 6.0f, 6.0f, s - 12.0f}, 0.4f, 4, (Color){38, 46, 54, 255});
        DrawRectangleRounded((Rectangle){rx + s - 11.0f, ry + 6.0f, 6.0f, s - 12.0f}, 0.4f, 4, (Color){38, 46, 54, 255});
        // Châssis jaune industriel
        DrawRectangleRounded((Rectangle){rx + 9.0f, ry + 8.0f, s - 18.0f, s - 16.0f}, 0.25f, 6, (Color){241, 196, 15, 255});
        DrawRectangleRoundedLines((Rectangle){rx + 9.0f, ry + 8.0f, s - 18.0f, s - 16.0f}, 0.25f, 6, (Color){52, 64, 74, 255});

        float avant_y = (dir_y > 0) ? (ry + s - 16.0f) : (ry + 10.0f);
        float benne_y = (dir_y > 0) ? (ry + 10.0f) : (ry + s - 22.0f);
        DrawRectangleRounded((Rectangle){rx + 12.0f, avant_y, s - 24.0f, 6.0f}, 0.3f, 4, (Color){44, 62, 80, 255});
        DrawRectangleRounded((Rectangle){rx + 12.0f, benne_y, s - 24.0f, 12.0f}, 0.2f, 4, (Color){185, 145, 12, 255});

        for (int i = 0; i < charge && i < 3; i++) {
            DrawCircle((int)(rx + 15.5f + i * 6.5f), (int)(benne_y + 6.0f), 2.4f, (Color){46, 204, 113, 255});
        }
    }

    // Gyrophare central (clignote rouge si batterie 0%, sinon orange ambré)
    Color col_gyro = (batterie <= 0) ? RED : (Color){255, 118, 26, 255};
    DrawCircle((int)cx, (int)cy, 3.3f, col_gyro);
    DrawCircleLines((int)cx, (int)cy, 3.3f, WHITE);
}

// Technicien vu du dessus (casque de chantier jaune, épaules orange haute visibilité, sac à outils)
static void dessiner_technicien_dessus(float tcx, float tcy) {
    // Ombre au sol
    DrawCircle((int)tcx, (int)(tcy + 3.0f), 13.0f, (Color){0, 0, 0, 65});

    // Épaules / gilet haute visibilité orange
    DrawEllipse((int)tcx, (int)tcy, 13.0f, 9.0f, (Color){235, 108, 22, 255});
    DrawEllipseLines((int)tcx, (int)tcy, 13.0f, 9.0f, WHITE);

    // Bandes réfléchissantes sur les épaules
    DrawLineEx((Vector2){tcx - 8.0f, tcy - 5.0f}, (Vector2){tcx - 8.0f, tcy + 5.0f}, 2.0f, (Color){220, 255, 120, 255});
    DrawLineEx((Vector2){tcx + 8.0f, tcy - 5.0f}, (Vector2){tcx + 8.0f, tcy + 5.0f}, 2.0f, (Color){220, 255, 120, 255});

    // Casque de chantier jaune vu du dessus
    DrawCircle((int)tcx, (int)tcy, 6.8f, (Color){255, 214, 10, 255});
    DrawCircleLines((int)tcx, (int)tcy, 6.8f, (Color){60, 48, 12, 255});
    DrawLineEx((Vector2){tcx, tcy - 5.5f}, (Vector2){tcx, tcy + 5.5f}, 1.8f, (Color){212, 168, 0, 255});
}

void afficher_simulation(const Simulation *sim, float dt) {
    float temps = (float)GetTime();

    if (vis_drone_x < 0.0f || fabsf((float)sim->drone.x - vis_drone_x) > 3.5f || fabsf((float)sim->drone.y - vis_drone_y) > 3.5f) {
        vis_drone_x = (float)sim->drone.x;
        vis_drone_y = (float)sim->drone.y;
    }
    if (vis_robot_x < 0.0f || fabsf((float)sim->robot.x - vis_robot_x) > 3.5f || fabsf((float)sim->robot.y - vis_robot_y) > 3.5f) {
        vis_robot_x = (float)sim->robot.x;
        vis_robot_y = (float)sim->robot.y;
    }
    if (vis_tech_x < 0.0f || fabsf((float)sim->technicien.x - vis_tech_x) > 3.5f || fabsf((float)sim->technicien.y - vis_tech_y) > 3.5f) {
        vis_tech_x = (float)sim->technicien.x;
        vis_tech_y = (float)sim->technicien.y;
    }

    float vitesse_lissage = 16.0f * dt;
    if (vitesse_lissage > 1.0f) vitesse_lissage = 1.0f;
    vis_drone_x += ((float)sim->drone.x - vis_drone_x) * vitesse_lissage;
    vis_drone_y += ((float)sim->drone.y - vis_drone_y) * vitesse_lissage;
    vis_robot_x += ((float)sim->robot.x - vis_robot_x) * vitesse_lissage;
    vis_robot_y += ((float)sim->robot.y - vis_robot_y) * vitesse_lissage;
    vis_tech_x  += ((float)sim->technicien.x - vis_tech_x) * vitesse_lissage;
    vis_tech_y  += ((float)sim->technicien.y - vis_tech_y) * vitesse_lissage;

    BeginDrawing();
    ClearBackground((Color){18, 23, 29, 255});

    // Bandeau supérieur
    DrawRectangle(0, 0, LARGEUR_FENETRE, 48, (Color){13, 17, 22, 255});
    DrawLine(0, 48, LARGEUR_FENETRE, 48, (Color){48, 60, 72, 255});
    ecrire_texte("ECOBOTS : RESERVE NATURELLE", (float)MARGE_X, 11.0f, 24.0f, (Color){94, 214, 133, 255});
    ecrire_texte("Drone : [Z Q S D]   |   Robot : [I J K L]   |   Nouvelle carte : [N]   |   Quitter : [X / Echap]",
                 (float)(MARGE_X + 375), 15.0f, 17.0f, (Color){192, 204, 216, 255});

    // Cadre de la carte
    DrawRectangleRounded((Rectangle){(float)(MARGE_X - 6), (float)(MARGE_Y - 6), (float)(LARGEUR_GRILLE + 12), (float)(HAUTEUR_GRILLE + 12)},
                         0.015f, 8, (Color){44, 58, 48, 255});

    // Dessin des cases de la carte
    for (int y = 0; y < LIGNES; y++) {
        for (int x = 0; x < COLONNES; x++) {
            int px = MARGE_X + x * TAILLE_CASE;
            int py = MARGE_Y + y * TAILLE_CASE;

            // Sol prairie naturel
            Color col_sol = ((x + y) % 2 == 0) ? (Color){164, 212, 138, 255} : (Color){155, 204, 129, 255};
            DrawRectangle(px, py, TAILLE_CASE, TAILLE_CASE, col_sol);
            if ((x * 7 + y * 13) % 5 == 0) {
                DrawCircle(px + 12, py + 30, 2.0f, (Color){138, 190, 112, 255});
                DrawCircle(px + 31, py + 14, 2.0f, (Color){138, 190, 112, 255});
            }

            TypeCase tc = sim->grille[y][x];
            if (tc == CASE_OBSTACLE_FORET) {
                DrawRectangle(px, py, TAILLE_CASE, TAILLE_CASE, (Color){76, 148, 72, 255});
                DrawEllipse(px + 22, py + 36, 13.0f, 5.0f, (Color){45, 95, 45, 160});
                DrawRectangle(px + 19, py + 25, 6, 11, (Color){110, 72, 38, 255});
                DrawCircle(px + 22, py + 19, 13.0f, (Color){34, 108, 44, 255});
                DrawCircle(px + 17, py + 15, 8.0f, (Color){56, 142, 66, 255});
                DrawCircle(px + 26, py + 17, 7.0f, (Color){44, 124, 54, 255});
            } else if (tc == CASE_OBSTACLE_EAU) {
                DrawRectangle(px, py, TAILLE_CASE, TAILLE_CASE, (Color){48, 146, 212, 255});
                float vague = sinf(temps * 2.8f + (float)(x + y) * 0.8f) * 2.2f;
                DrawLineEx((Vector2){(float)(px + 7), (float)(py + 15) + vague},
                           (Vector2){(float)(px + 23), (float)(py + 15) - vague}, 2.2f, (Color){185, 232, 255, 210});
                DrawLineEx((Vector2){(float)(px + 19), (float)(py + 29) - vague},
                           (Vector2){(float)(px + 36), (float)(py + 29) + vague}, 2.2f, (Color){185, 232, 255, 210});
            } else if (tc == CASE_OBSTACLE_FALAISE) {
                // Nouvel obstacle infranchissable : falaise rocheuse stratifiée
                DrawRectangle(px, py, TAILLE_CASE, TAILLE_CASE, (Color){108, 98, 92, 255});
                // Reliefs rocheux anguleux et strates géologiques
                Vector2 roc1[3] = {{(float)(px + 4), (float)(py + 38)}, {(float)(px + 16), (float)(py + 10)}, {(float)(px + 28), (float)(py + 38)}};
                Vector2 roc2[3] = {{(float)(px + 18), (float)(py + 38)}, {(float)(px + 30), (float)(py + 14)}, {(float)(px + 41), (float)(py + 38)}};
                DrawTriangle(roc1[0], roc1[2], roc1[1], (Color){82, 74, 70, 255});
                DrawTriangle(roc2[0], roc2[2], roc2[1], (Color){132, 122, 114, 255});
                // Arêtes claires et fissures
                DrawLineEx((Vector2){(float)(px + 16), (float)(py + 10)}, (Vector2){(float)(px + 21), (float)(py + 24)}, 2.0f, (Color){175, 166, 158, 220});
                DrawLineEx((Vector2){(float)(px + 30), (float)(py + 14)}, (Vector2){(float)(px + 34), (float)(py + 27)}, 2.0f, (Color){190, 182, 174, 220});
            } else if (tc == CASE_CENTRE_COLLECTE) {
                dessiner_centre_tri((float)px, (float)py, (float)TAILLE_CASE);
            } else if (tc == CASE_STATION_RECHARGE) {
                dessiner_station_recharge((float)px, (float)py, (float)TAILLE_CASE, temps);
            } else if (tc == CASE_POSTE_TECHNICIEN) {
                dessiner_poste_technicien((float)px, (float)py, (float)TAILLE_CASE);
            } else if (tc == CASE_DECHET_DETECTE) {
                TypeDechet td = sim->types_dechets[y][x];
                Color c_dechet = RED;
                const char *label = "!";
                if (td == DECHET_PLASTIQUE) { c_dechet = (Color){231, 76, 60, 255}; label = "P"; }
                else if (td == DECHET_METAL) { c_dechet = (Color){115, 130, 138, 255}; label = "M"; }
                else if (td == DECHET_VERRE) { c_dechet = (Color){34, 166, 90, 255}; label = "V"; }

                float pulse = 13.0f + sinf(temps * 4.5f) * 1.2f;
                DrawCircle(px + TAILLE_CASE / 2, py + TAILLE_CASE / 2 + 2, pulse, (Color){0, 0, 0, 55});
                DrawCircle(px + TAILLE_CASE / 2, py + TAILLE_CASE / 2, pulse, c_dechet);
                DrawCircleLines(px + TAILLE_CASE / 2, py + TAILLE_CASE / 2, pulse, WHITE);
                ecrire_texte(label, (float)(px + 17), (float)(py + 12), 18.0f, WHITE);
            }

            DrawRectangleLines(px, py, TAILLE_CASE, TAILLE_CASE, (Color){0, 0, 0, 20});
        }
    }

    // Zone de scan radar 3x3 fluide centrée sur le drone
    {
        float scan_cx = (float)MARGE_X + (vis_drone_x + 0.5f) * (float)TAILLE_CASE;
        float scan_cy = (float)MARGE_Y + (vis_drone_y + 0.5f) * (float)TAILLE_CASE;
        float taille_scan = (float)(TAILLE_CASE * 3);
        DrawRectangleRounded((Rectangle){scan_cx - taille_scan / 2.0f, scan_cy - taille_scan / 2.0f, taille_scan, taille_scan},
                             0.12f, 8, (Color){52, 231, 228, 36});
        DrawRectangleRoundedLines((Rectangle){scan_cx - taille_scan / 2.0f, scan_cy - taille_scan / 2.0f, taille_scan, taille_scan},
                                  0.12f, 8, (Color){52, 231, 228, 125});
    }

    // Dessin fluide du Robot vu du dessus
    {
        float rx = (float)MARGE_X + vis_robot_x * (float)TAILLE_CASE;
        float ry = (float)MARGE_Y + vis_robot_y * (float)TAILLE_CASE;
        dessiner_robot_dessus(rx, ry, (float)TAILLE_CASE, sim->charge_robot, sim->batterie_robot,
                              sim->dir_robot_x, sim->dir_robot_y);
    }

    // Dessin fluide du Drone vu du dessus avec ombre au sol et 4 rotors animés
    {
        float dcx = (float)MARGE_X + (vis_drone_x + 0.5f) * (float)TAILLE_CASE;
        float dcy = (float)MARGE_Y + (vis_drone_y + 0.5f) * (float)TAILLE_CASE;
        float flottement = sinf(temps * 5.0f) * 2.0f;

        DrawCircle((int)dcx, (int)(dcy + 7.0f), 11.0f, (Color){0, 0, 0, 50});
        DrawLineEx((Vector2){dcx - 11.0f, dcy - 11.0f + flottement}, (Vector2){dcx + 11.0f, dcy + 11.0f + flottement}, 2.6f, (Color){45, 55, 65, 255});
        DrawLineEx((Vector2){dcx + 11.0f, dcy - 11.0f + flottement}, (Vector2){dcx - 11.0f, dcy + 11.0f + flottement}, 2.6f, (Color){45, 55, 65, 255});

        float rayon_helice = 5.5f + sinf(temps * 25.0f) * 0.6f;
        DrawCircle((int)(dcx - 11.0f), (int)(dcy - 11.0f + flottement), rayon_helice, (Color){225, 248, 255, 195});
        DrawCircle((int)(dcx + 11.0f), (int)(dcy - 11.0f + flottement), rayon_helice, (Color){225, 248, 255, 195});
        DrawCircle((int)(dcx - 11.0f), (int)(dcy + 11.0f + flottement), rayon_helice, (Color){225, 248, 255, 195});
        DrawCircle((int)(dcx + 11.0f), (int)(dcy + 11.0f + flottement), rayon_helice, (Color){225, 248, 255, 195});

        DrawCircle((int)dcx, (int)(dcy + flottement), 10.5f, (Color){0, 180, 216, 255});
        DrawCircleLines((int)dcx, (int)(dcy + flottement), 10.5f, WHITE);
        DrawCircle((int)dcx, (int)(dcy + flottement), 3.5f, (sim->batterie_drone <= 0) ? RED : (Color){220, 250, 255, 255});
    }

    // Dessin fluide du Technicien vu du dessus lorsqu'il est en intervention
    if (sim->etat_tech != TECH_INACTIF) {
        float tcx = (float)MARGE_X + (vis_tech_x + 0.5f) * (float)TAILLE_CASE;
        float tcy = (float)MARGE_Y + (vis_tech_y + 0.5f) * (float)TAILLE_CASE;
        dessiner_technicien_dessus(tcx, tcy);
    }

    // ==========================================
    // PANNEAU LATÉRAL (HUD) À DROITE DE LA GRILLE
    // ==========================================
    float hud_x = (float)(MARGE_X * 2 + LARGEUR_GRILLE);
    float hud_y = (float)(MARGE_Y - 6);
    DrawRectangleRounded((Rectangle){hud_x, hud_y, (float)LARGEUR_HUD, (float)(HAUTEUR_GRILLE + 12)}, 0.03f, 8, (Color){26, 33, 41, 255});
    DrawRectangleRoundedLines((Rectangle){hud_x, hud_y, (float)LARGEUR_HUD, (float)(HAUTEUR_GRILLE + 12)}, 0.03f, 8, (Color){58, 72, 86, 255});

    float cur_y = hud_y + 14.0f;
    float pad_x = hud_x + 18.0f;
    float inner_w = (float)(LARGEUR_HUD - 36);

    ecrire_texte(TextFormat("DECHETS RECYCLES : %d", sim->dechets_recycles), pad_x, cur_y, 22.0f, (Color){94, 214, 133, 255});
    cur_y += 26.0f;
    ecrire_texte(TextFormat("Tour actuel : %d", sim->tour), pad_x, cur_y, 17.0f, (Color){185, 198, 210, 255});
    cur_y += 28.0f;

    // Batterie Drone + action en cours
    int pct_drone = (sim->batterie_drone * 100) / BATTERIE_MAX_DRONE;
    Color col_bat_d = (sim->batterie_drone > 15) ? (Color){0, 184, 212, 255} : (Color){231, 76, 60, 255};
    ecrire_texte(TextFormat("Batterie Drone : %d / %d (%d%%)", sim->batterie_drone, BATTERIE_MAX_DRONE, pct_drone),
                 pad_x, cur_y, 16.0f, WHITE);
    cur_y += 20.0f;
    dessiner_barre_progression(pad_x, cur_y, inner_w, 13.0f, sim->batterie_drone, BATTERIE_MAX_DRONE, col_bat_d);
    cur_y += 17.0f;
    ecrire_texte(TextFormat("Drone : %s", sim->statut_drone), pad_x, cur_y, 15.0f, (Color){135, 225, 240, 255});
    cur_y += 24.0f;

    // Batterie Robot + action en cours
    int pct_robot = (sim->batterie_robot * 100) / BATTERIE_MAX_ROBOT;
    Color col_bat_r = (sim->batterie_robot > 12) ? (Color){241, 196, 15, 255} : (Color){231, 76, 60, 255};
    ecrire_texte(TextFormat("Batterie Robot : %d / %d (%d%%)", sim->batterie_robot, BATTERIE_MAX_ROBOT, pct_robot),
                 pad_x, cur_y, 16.0f, WHITE);
    cur_y += 20.0f;
    dessiner_barre_progression(pad_x, cur_y, inner_w, 13.0f, sim->batterie_robot, BATTERIE_MAX_ROBOT, col_bat_r);
    cur_y += 17.0f;
    ecrire_texte(TextFormat("Robot : %s", sim->statut_robot), pad_x, cur_y, 15.0f, (Color){250, 220, 115, 255});
    cur_y += 24.0f;

    // Benne Robot
    ecrire_texte(TextFormat("Benne Robot : %d / %d dechets", sim->charge_robot, CAPACITE_ROBOT), pad_x, cur_y, 16.0f, WHITE);
    cur_y += 20.0f;
    dessiner_barre_progression(pad_x, cur_y, inner_w, 13.0f, sim->charge_robot, CAPACITE_ROBOT, (Color){52, 152, 219, 255});
    cur_y += 23.0f;

    // Statut du Technicien
    DrawRectangleRounded((Rectangle){pad_x, cur_y, inner_w, 38.0f}, 0.2f, 6, (Color){40, 48, 58, 255});
    ecrire_texte(TextFormat("Technicien : %s", sim->statut_tech), pad_x + 10.0f, cur_y + 10.0f, 15.0f, (Color){245, 176, 65, 255});
    cur_y += 48.0f;

    // Statistiques par type de déchet
    DrawLine((int)pad_x, (int)cur_y, (int)(pad_x + inner_w), (int)cur_y, (Color){65, 80, 95, 255});
    cur_y += 10.0f;
    ecrire_texte("STATISTIQUES DECHETS (Detectes / Tries)", pad_x, cur_y, 15.0f, (Color){165, 180, 195, 255});
    cur_y += 22.0f;

    DrawCircle((int)(pad_x + 8.0f), (int)(cur_y + 9.0f), 6.5f, (Color){231, 76, 60, 255});
    ecrire_texte(TextFormat("Plastique (P) :  %d  /  %d", sim->stats.detectes[DECHET_PLASTIQUE], sim->stats.recycles[DECHET_PLASTIQUE]),
                 pad_x + 22.0f, cur_y, 16.0f, WHITE);
    cur_y += 22.0f;

    DrawCircle((int)(pad_x + 8.0f), (int)(cur_y + 9.0f), 6.5f, (Color){135, 150, 158, 255});
    ecrire_texte(TextFormat("Metal (M)     :  %d  /  %d", sim->stats.detectes[DECHET_METAL], sim->stats.recycles[DECHET_METAL]),
                 pad_x + 22.0f, cur_y, 16.0f, WHITE);
    cur_y += 22.0f;

    DrawCircle((int)(pad_x + 8.0f), (int)(cur_y + 9.0f), 6.5f, (Color){34, 166, 90, 255});
    ecrire_texte(TextFormat("Verre (V)     :  %d  /  %d", sim->stats.detectes[DECHET_VERRE], sim->stats.recycles[DECHET_VERRE]),
                 pad_x + 22.0f, cur_y, 16.0f, WHITE);
    cur_y += 28.0f;

    // Légende visuelle avec miniatures graphiques des nouveaux bâtiments et obstacles
    DrawLine((int)pad_x, (int)cur_y, (int)(pad_x + inner_w), (int)cur_y, (Color){65, 80, 95, 255});
    cur_y += 10.0f;
    ecrire_texte("LEGENDE CARTE", pad_x, cur_y, 15.0f, (Color){165, 180, 195, 255});
    cur_y += 22.0f;

    // Ligne 1 légende : Centre de tri + Borne recharge
    dessiner_centre_tri(pad_x, cur_y - 2.0f, 24.0f);
    ecrire_texte("Centre de tri", pad_x + 30.0f, cur_y + 2.0f, 15.0f, (Color){145, 205, 250, 255});

    dessiner_station_recharge(pad_x + 165.0f, cur_y - 2.0f, 24.0f, temps);
    ecrire_texte("Borne recharge", pad_x + 195.0f, cur_y + 2.0f, 15.0f, (Color){225, 185, 255, 255});
    cur_y += 30.0f;

    // Ligne 2 légende : Poste Technicien + Falaises
    dessiner_poste_technicien(pad_x, cur_y - 2.0f, 24.0f);
    ecrire_texte("Atelier technicien", pad_x + 30.0f, cur_y + 2.0f, 15.0f, (Color){248, 175, 85, 255});

    DrawRectangleRounded((Rectangle){pad_x + 167.0f, cur_y, 20.0f, 20.0f}, 0.2f, 4, (Color){108, 98, 92, 255});
    ecrire_texte("Falaises", pad_x + 195.0f, cur_y + 2.0f, 15.0f, (Color){195, 188, 182, 255});
    cur_y += 28.0f;

    // Ligne 3 légende : Forêt + Eau
    DrawRectangleRounded((Rectangle){pad_x + 2.0f, cur_y, 20.0f, 20.0f}, 0.2f, 4, (Color){56, 142, 66, 255});
    ecrire_texte("Foret", pad_x + 30.0f, cur_y + 2.0f, 15.0f, (Color){145, 215, 155, 255});

    DrawRectangleRounded((Rectangle){pad_x + 167.0f, cur_y, 20.0f, 20.0f}, 0.2f, 4, (Color){48, 146, 212, 255});
    ecrire_texte("Plan d'eau", pad_x + 195.0f, cur_y + 2.0f, 15.0f, (Color){135, 205, 245, 255});

    EndDrawing();
}
