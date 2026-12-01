#include "affichage.h"
#include "raylib.h"
#include <stdio.h>
#include <math.h>

static Font police_ui;
static bool police_chargee = false;

static Font police_titre;
static bool police_titre_chargee = false;

static float vis_drone_x = -1.0f;
static float vis_drone_y = -1.0f;
static float vis_robot_x = -1.0f;
static float vis_robot_y = -1.0f;
static float vis_tech_x  = -1.0f;
static float vis_tech_y  = -1.0f;

void init_affichage(void) {
    // Récupération de la résolution native du moniteur principal pour un démarrage plein écran sans bordure
    int moniteur = GetCurrentMonitor();
    int largeur_ecran = GetMonitorWidth(moniteur);
    int hauteur_ecran = GetMonitorHeight(moniteur);
    if (largeur_ecran <= 0) largeur_ecran = 1920;
    if (hauteur_ecran <= 0) hauteur_ecran = 1080;

    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_FULLSCREEN_MODE);
    InitWindow(largeur_ecran, hauteur_ecran, "EcoBots - Reserve Naturelle");
    if (!IsWindowFullscreen()) {
        ToggleFullscreen();
    }
    SetTargetFPS(60);

    // Police courante de l'interface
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

    // Police de présentation distincte et expressive pour le titre principal (style slide)
    const char *chemins_polices_titre[] = {
        "C:/Windows/Fonts/impact.ttf",
        "C:/Windows/Fonts/arialbd.ttf",
        "C:/Windows/Fonts/segoeuib.ttf",
        "C:/Windows/Fonts/calibrib.ttf",
        "C:/Windows/Fonts/georgiaz.ttf"
    };
    for (int i = 0; i < 5; i++) {
        if (FileExists(chemins_polices_titre[i])) {
            police_titre = LoadFontEx(chemins_polices_titre[i], 64, NULL, 250);
            SetTextureFilter(police_titre.texture, TEXTURE_FILTER_BILINEAR);
            police_titre_chargee = true;
            break;
        }
    }
    if (!police_titre_chargee) {
        police_titre = police_ui;
    }
}

void fermer_affichage(void) {
    if (police_titre_chargee) {
        UnloadFont(police_titre);
        police_titre_chargee = false;
    }
    if (police_chargee) {
        UnloadFont(police_ui);
        police_chargee = false;
    }
    if (IsWindowReady()) {
        if (IsWindowFullscreen()) {
            ToggleFullscreen();
        }
        CloseWindow();
    }
}

static void ecrire_texte(const char *texte, float x, float y, float taille, Color couleur) {
    DrawTextEx(police_ui, texte, (Vector2){x, y}, taille, 0.6f, couleur);
}

static void ecrire_titre_slide(const char *texte, float x, float y, float taille, Color couleur_principale) {
    // Ombre portée douce + léger liseré pour un rendu titre de diapositive impactant
    DrawTextEx(police_titre, texte, (Vector2){x + 2.5f, y + 2.5f}, taille, 1.8f, (Color){6, 12, 16, 220});
    DrawTextEx(police_titre, texte, (Vector2){x, y}, taille, 1.8f, couleur_principale);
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

// Design dédié à chaque type de déchet (Plastique = bouteille froissée, Métal = canette/engrenage, Verre = flacon/bouteille en verre)
static void dessiner_dechet_sur_carte(float px, float py, float s, TypeDechet td, float temps) {
    float cx = px + s * 0.5f;
    float cy = py + s * 0.5f;
    float k = s / 44.0f;
    float flottement = sinf(temps * 4.2f + (px + py) * 0.05f) * 1.1f * k;

    // Halo de repérage doux au sol
    Color halo = (td == DECHET_PLASTIQUE) ? (Color){231, 76, 60, 55} :
                 (td == DECHET_METAL)     ? (Color){160, 178, 192, 55} :
                                            (Color){46, 204, 113, 55};
    DrawCircle((int)cx, (int)(cy + 2.0f * k), 14.5f * k, (Color){0, 0, 0, 50});
    DrawCircle((int)cx, (int)cy, 15.0f * k, halo);

    if (td == DECHET_PLASTIQUE) {
        // Bouteille en plastique bleu-rouge translucide avec bouchon rouge et étiquette blanche
        float by = cy + flottement;
        // Corps de la bouteille
        DrawRectangleRounded((Rectangle){cx - 6.5f * k, by - 5.0f * k, 13.0f * k, 16.0f * k}, 0.35f, 6, (Color){235, 87, 72, 255});
        DrawRectangleRoundedLines((Rectangle){cx - 6.5f * k, by - 5.0f * k, 13.0f * k, 16.0f * k}, 0.35f, 6, WHITE);
        // Étiquette centrale blanche
        DrawRectangle((int)(cx - 5.5f * k), (int)(by + 0.5f * k), (int)(11.0f * k), (int)(5.0f * k), (Color){250, 245, 245, 235});
        // Goulot
        DrawRectangleRounded((Rectangle){cx - 3.2f * k, by - 9.5f * k, 6.4f * k, 5.5f * k}, 0.25f, 4, (Color){245, 130, 118, 255});
        // Bouchon rouge vif
        DrawRectangleRounded((Rectangle){cx - 3.8f * k, by - 12.5f * k, 7.6f * k, 3.6f * k}, 0.3f, 4, (Color){192, 36, 28, 255});
        DrawRectangleLines((int)(cx - 3.8f * k), (int)(by - 12.5f * k), (int)(7.6f * k), (int)(3.6f * k), WHITE);
    } else if (td == DECHET_METAL) {
        // Canette métallique argentée écrasée avec reflets acier et anneau supérieur
        float my = cy + flottement;
        DrawRectangleRounded((Rectangle){cx - 7.0f * k, my - 8.5f * k, 14.0f * k, 18.0f * k}, 0.28f, 6, (Color){124, 138, 148, 255});
        // Bande brillante métallique
        DrawRectangle((int)(cx - 3.5f * k), (int)(my - 7.5f * k), (int)(4.0f * k), (int)(16.0f * k), (Color){205, 218, 226, 220});
        // Rebord supérieur et inférieur de la canette
        DrawEllipse((int)cx, (int)(my - 8.5f * k), 7.0f * k, 2.6f * k, (Color){225, 235, 240, 255});
        DrawEllipseLines((int)cx, (int)(my - 8.5f * k), 7.0f * k, 2.6f * k, (Color){62, 72, 80, 255});
        DrawRectangleRoundedLines((Rectangle){cx - 7.0f * k, my - 8.5f * k, 14.0f * k, 18.0f * k}, 0.28f, 6, WHITE);
        // Liseré bleu/orange façon boîte de conserve/canette
        DrawLineEx((Vector2){cx - 6.0f * k, my}, (Vector2){cx + 6.0f * k, my}, 2.2f * k, (Color){52, 73, 94, 255});
    } else if (td == DECHET_VERRE) {
        // Bouteille en verre vert émeraude à long col et reflet lumineux
        float vy = cy + flottement;
        // Base large de la bouteille en verre
        DrawRectangleRounded((Rectangle){cx - 7.0f * k, vy - 2.5f * k, 14.0f * k, 14.0f * k}, 0.35f, 6, (Color){26, 152, 78, 255});
        DrawRectangleRoundedLines((Rectangle){cx - 7.0f * k, vy - 2.5f * k, 14.0f * k, 14.0f * k}, 0.35f, 6, (Color){210, 255, 225, 255});
        // Long col en verre
        DrawRectangleRounded((Rectangle){cx - 2.8f * k, vy - 11.5f * k, 5.6f * k, 10.0f * k}, 0.25f, 4, (Color){34, 178, 94, 255});
        DrawRectangleLines((int)(cx - 2.8f * k), (int)(vy - 11.5f * k), (int)(5.6f * k), (int)(10.0f * k), (Color){210, 255, 225, 255});
        // Bague du goulot
        DrawRectangle((int)(cx - 3.4f * k), (int)(vy - 12.2f * k), (int)(6.8f * k), (int)(2.5f * k), (Color){180, 245, 200, 255});
        // Reflet blanc diagonal sur le verre
        DrawLineEx((Vector2){cx - 4.0f * k, vy + 1.0f * k}, (Vector2){cx - 4.0f * k, vy + 8.5f * k}, 1.8f * k, (Color){225, 255, 235, 230});
    }
}

static void dessiner_centre_tri(float px, float py, float s) {
    float cx = px + s * 0.5f;
    float cy = py + s * 0.5f;
    float k = s / 44.0f;

    DrawRectangleRounded((Rectangle){px + 3.0f * k, py + 4.0f * k, s - 6.0f * k, s - 6.0f * k}, 0.22f, 6, (Color){18, 42, 68, 170});
    DrawRectangleRounded((Rectangle){px + 3.0f * k, py + 2.0f * k, s - 6.0f * k, s - 6.0f * k}, 0.22f, 6, (Color){34, 112, 176, 255});
    DrawRectangleRoundedLines((Rectangle){px + 3.0f * k, py + 2.0f * k, s - 6.0f * k, s - 6.0f * k}, 0.22f, 6, (Color){185, 228, 255, 255});

    DrawCircle((int)cx, (int)cy, s * 0.30f, (Color){225, 245, 255, 240});

    Color vert_tri = (Color){28, 168, 86, 255};
    Vector2 p1 = {cx, cy - 8.5f * k};
    Vector2 p2 = {cx + 8.0f * k, cy + 5.5f * k};
    Vector2 p3 = {cx - 8.0f * k, cy + 5.5f * k};
    DrawLineEx(p1, p2, 2.2f * k, vert_tri);
    DrawLineEx(p2, p3, 2.2f * k, vert_tri);
    DrawLineEx(p3, p1, 2.2f * k, vert_tri);
    DrawCircle((int)p1.x, (int)p1.y, 2.1f * k, vert_tri);
    DrawCircle((int)p2.x, (int)p2.y, 2.1f * k, vert_tri);
    DrawCircle((int)p3.x, (int)p3.y, 2.1f * k, vert_tri);
}

static void dessiner_station_recharge(float px, float py, float s, float temps) {
    float cx = px + s * 0.5f;
    float cy = py + s * 0.5f;
    float k = s / 44.0f;

    DrawRectangleRounded((Rectangle){px + 4.0f * k, py + 4.0f * k, s - 8.0f * k, s - 8.0f * k}, 0.28f, 6, (Color){92, 42, 128, 255});
    DrawRectangleRoundedLines((Rectangle){px + 4.0f * k, py + 4.0f * k, s - 8.0f * k, s - 8.0f * k}, 0.28f, 6, (Color){224, 176, 255, 255});

    float r_anneau = s * 0.30f + sinf(temps * 3.5f) * 1.1f * k;
    DrawCircleLines((int)cx, (int)cy, r_anneau, (Color){255, 232, 102, 210});

    Vector2 t1[3] = {{cx + 2.0f * k, cy - 11.0f * k}, {cx - 6.0f * k, cy + 1.5f * k}, {cx + 1.0f * k, cy + 1.5f * k}};
    Vector2 t2[3] = {{cx - 2.0f * k, cy + 11.0f * k}, {cx + 6.0f * k, cy - 1.5f * k}, {cx - 1.0f * k, cy - 1.5f * k}};
    DrawTriangle(t1[0], t1[1], t1[2], (Color){255, 224, 72, 255});
    DrawTriangle(t2[0], t2[1], t2[2], (Color){255, 224, 72, 255});
}

static void dessiner_poste_technicien(float px, float py, float s) {
    float cx = px + s * 0.5f;
    float cy = py + s * 0.5f;
    float k = s / 44.0f;

    DrawRectangleRounded((Rectangle){px + 4.0f * k, py + 4.0f * k, s - 8.0f * k, s - 8.0f * k}, 0.24f, 6, (Color){204, 84, 16, 255});
    DrawRectangleRoundedLines((Rectangle){px + 4.0f * k, py + 4.0f * k, s - 8.0f * k, s - 8.0f * k}, 0.24f, 6, (Color){255, 224, 185, 255});

    DrawLineEx((Vector2){cx - 7.5f * k, cy + 7.5f * k}, (Vector2){cx + 6.5f * k, cy - 6.5f * k}, 4.0f * k, WHITE);
    DrawCircle((int)(cx - 8.0f * k), (int)(cy + 8.0f * k), 4.0f * k, WHITE);
    DrawCircle((int)(cx + 7.5f * k), (int)(cy - 7.5f * k), 5.0f * k, WHITE);
    DrawCircle((int)(cx + 9.2f * k), (int)(cy - 9.2f * k), 2.5f * k, (Color){204, 84, 16, 255});
}

static void dessiner_robot_dessus(float rx, float ry, float s, int charge, int batterie, int dir_x, int dir_y) {
    float cx = rx + s * 0.5f;
    float cy = ry + s * 0.5f;
    float k = s / 44.0f;

    DrawRectangleRounded((Rectangle){rx + 5.0f * k, ry + 8.0f * k, s - 10.0f * k, s - 12.0f * k}, 0.28f, 6, (Color){0, 0, 0, 65});

    bool vertical = (dir_y != 0 && dir_x == 0);
    if (!vertical) {
        DrawRectangleRounded((Rectangle){rx + 6.0f * k, ry + 5.0f * k, s - 12.0f * k, 6.0f * k}, 0.4f, 4, (Color){38, 46, 54, 255});
        DrawRectangleRounded((Rectangle){rx + 6.0f * k, ry + s - 11.0f * k, s - 12.0f * k, 6.0f * k}, 0.4f, 4, (Color){38, 46, 54, 255});
        DrawRectangleRounded((Rectangle){rx + 8.0f * k, ry + 9.0f * k, s - 16.0f * k, s - 18.0f * k}, 0.25f, 6, (Color){241, 196, 15, 255});
        DrawRectangleRoundedLines((Rectangle){rx + 8.0f * k, ry + 9.0f * k, s - 16.0f * k, s - 18.0f * k}, 0.25f, 6, (Color){52, 64, 74, 255});

        float avant_x = (dir_x >= 0) ? (rx + s - 16.0f * k) : (rx + 10.0f * k);
        float benne_x = (dir_x >= 0) ? (rx + 10.0f * k) : (rx + s - 22.0f * k);
        DrawRectangleRounded((Rectangle){avant_x, ry + 12.0f * k, 6.0f * k, s - 24.0f * k}, 0.3f, 4, (Color){44, 62, 80, 255});
        DrawRectangleRounded((Rectangle){benne_x, ry + 12.0f * k, 12.0f * k, s - 24.0f * k}, 0.2f, 4, (Color){185, 145, 12, 255});

        for (int i = 0; i < charge && i < 3; i++) {
            DrawCircle((int)(benne_x + 6.0f * k), (int)(ry + (15.5f + i * 6.5f) * k), 2.3f * k, (Color){46, 204, 113, 255});
        }
    } else {
        DrawRectangleRounded((Rectangle){rx + 5.0f * k, ry + 6.0f * k, 6.0f * k, s - 12.0f * k}, 0.4f, 4, (Color){38, 46, 54, 255});
        DrawRectangleRounded((Rectangle){rx + s - 11.0f * k, ry + 6.0f * k, 6.0f * k, s - 12.0f * k}, 0.4f, 4, (Color){38, 46, 54, 255});
        DrawRectangleRounded((Rectangle){rx + 9.0f * k, ry + 8.0f * k, s - 18.0f * k, s - 16.0f * k}, 0.25f, 6, (Color){241, 196, 15, 255});
        DrawRectangleRoundedLines((Rectangle){rx + 9.0f * k, ry + 8.0f * k, s - 18.0f * k, s - 16.0f * k}, 0.25f, 6, (Color){52, 64, 74, 255});

        float avant_y = (dir_y > 0) ? (ry + s - 16.0f * k) : (ry + 10.0f * k);
        float benne_y = (dir_y > 0) ? (ry + 10.0f * k) : (ry + s - 22.0f * k);
        DrawRectangleRounded((Rectangle){rx + 12.0f * k, avant_y, s - 24.0f * k, 6.0f * k}, 0.3f, 4, (Color){44, 62, 80, 255});
        DrawRectangleRounded((Rectangle){rx + 12.0f * k, benne_y, s - 24.0f * k, 12.0f * k}, 0.2f, 4, (Color){185, 145, 12, 255});

        for (int i = 0; i < charge && i < 3; i++) {
            DrawCircle((int)(rx + (15.5f + i * 6.5f) * k), (int)(benne_y + 6.0f * k), 2.3f * k, (Color){46, 204, 113, 255});
        }
    }

    Color col_gyro = (batterie <= 0) ? RED : (Color){255, 118, 26, 255};
    DrawCircle((int)cx, (int)cy, 3.2f * k, col_gyro);
    DrawCircleLines((int)cx, (int)cy, 3.2f * k, WHITE);
}

static void dessiner_technicien_dessus(float tcx, float tcy, float s) {
    float k = s / 44.0f;
    DrawCircle((int)tcx, (int)(tcy + 3.0f * k), 13.0f * k, (Color){0, 0, 0, 65});
    DrawEllipse((int)tcx, (int)tcy, 13.0f * k, 9.0f * k, (Color){235, 108, 22, 255});
    DrawEllipseLines((int)tcx, (int)tcy, 13.0f * k, 9.0f * k, WHITE);

    DrawLineEx((Vector2){tcx - 8.0f * k, tcy - 5.0f * k}, (Vector2){tcx - 8.0f * k, tcy + 5.0f * k}, 2.0f * k, (Color){220, 255, 120, 255});
    DrawLineEx((Vector2){tcx + 8.0f * k, tcy - 5.0f * k}, (Vector2){tcx + 8.0f * k, tcy + 5.0f * k}, 2.0f * k, (Color){220, 255, 120, 255});

    DrawCircle((int)tcx, (int)tcy, 6.8f * k, (Color){255, 214, 10, 255});
    DrawCircleLines((int)tcx, (int)tcy, 6.8f * k, (Color){60, 48, 12, 255});
    DrawLineEx((Vector2){tcx, tcy - 5.5f * k}, (Vector2){tcx, tcy + 5.5f * k}, 1.8f * k, (Color){212, 168, 0, 255});
}

void afficher_simulation(const Simulation *sim, float dt) {
    float temps = (float)GetTime();

    // Calcul dynamique de mise en page pour remplir tout l'écran en plein écran quelle que soit la résolution
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();
    float marge_x = 22.0f;
    float barre_haut = 58.0f;
    float marge_y = barre_haut + 14.0f;
    float marge_bas = 20.0f;
    float largeur_hud = 410.0f;

    float dispo_w = (float)sw - (marge_x * 3.0f) - largeur_hud;
    float dispo_h = (float)sh - marge_y - marge_bas;
    float taille_case_w = floorf(dispo_w / (float)COLONNES);
    float taille_case_h = floorf(dispo_h / (float)LIGNES);
    float taille_case = (taille_case_w < taille_case_h) ? taille_case_w : taille_case_h;
    if (taille_case < 16.0f) taille_case = 16.0f;

    float largeur_grille = taille_case * (float)COLONNES;
    float hauteur_grille = taille_case * (float)LIGNES;

    // Centrage de la grille et du HUD
    float grille_x = marge_x + (dispo_w - largeur_grille) * 0.5f;
    float grille_y = marge_y + (dispo_h - hauteur_grille) * 0.5f;
    float hud_x = grille_x + largeur_grille + marge_x;
    float hud_y = grille_y - 6.0f;
    float hud_h = hauteur_grille + 12.0f;

    float k = taille_case / 44.0f;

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

    // Bandeau supérieur épuré avec titre mis en valeur façon slide (sans "35x25" ni commandes en haut)
    DrawRectangle(0, 0, sw, (int)barre_haut, (Color){12, 16, 21, 255});
    DrawLine(0, (int)barre_haut, sw, (int)barre_haut, (Color){54, 138, 92, 255});

    // Badge accentué à gauche du titre
    DrawRectangleRounded((Rectangle){marge_x, 12.0f, 7.0f, 34.0f}, 0.5f, 4, (Color){94, 214, 133, 255});
    ecrire_titre_slide("ECOBOTS : RESERVE NATURELLE", marge_x + 18.0f, 10.0f, 36.0f, (Color){112, 236, 152, 255});

    // Cadre extérieur de la grille
    DrawRectangleRounded((Rectangle){grille_x - 6.0f, grille_y - 6.0f, largeur_grille + 12.0f, hauteur_grille + 12.0f},
                         0.012f, 8, (Color){44, 58, 48, 255});

    // Dessin des cases de la carte
    for (int y = 0; y < LIGNES; y++) {
        for (int x = 0; x < COLONNES; x++) {
            float px = grille_x + (float)x * taille_case;
            float py = grille_y + (float)y * taille_case;

            Color col_sol = ((x + y) % 2 == 0) ? (Color){164, 212, 138, 255} : (Color){155, 204, 129, 255};
            DrawRectangle((int)px, (int)py, (int)taille_case, (int)taille_case, col_sol);
            if ((x * 7 + y * 13) % 5 == 0) {
                DrawCircle((int)(px + 12.0f * k), (int)(py + 30.0f * k), 2.0f * k, (Color){138, 190, 112, 255});
                DrawCircle((int)(px + 31.0f * k), (int)(py + 14.0f * k), 2.0f * k, (Color){138, 190, 112, 255});
            }

            TypeCase tc = sim->grille[y][x];
            if (tc == CASE_OBSTACLE_FORET) {
                DrawRectangle((int)px, (int)py, (int)taille_case, (int)taille_case, (Color){76, 148, 72, 255});
                DrawEllipse((int)(px + 22.0f * k), (int)(py + 36.0f * k), 13.0f * k, 5.0f * k, (Color){45, 95, 45, 160});
                DrawRectangle((int)(px + 19.0f * k), (int)(py + 25.0f * k), (int)(6.0f * k), (int)(11.0f * k), (Color){110, 72, 38, 255});
                DrawCircle((int)(px + 22.0f * k), (int)(py + 19.0f * k), 13.0f * k, (Color){34, 108, 44, 255});
                DrawCircle((int)(px + 17.0f * k), (int)(py + 15.0f * k), 8.0f * k, (Color){56, 142, 66, 255});
                DrawCircle((int)(px + 26.0f * k), (int)(py + 17.0f * k), 7.0f * k, (Color){44, 124, 54, 255});
            } else if (tc == CASE_OBSTACLE_EAU) {
                DrawRectangle((int)px, (int)py, (int)taille_case, (int)taille_case, (Color){48, 146, 212, 255});
                float vague = sinf(temps * 2.8f + (float)(x + y) * 0.8f) * 2.2f * k;
                DrawLineEx((Vector2){px + 7.0f * k, py + 15.0f * k + vague},
                           (Vector2){px + 23.0f * k, py + 15.0f * k - vague}, 2.1f * k, (Color){185, 232, 255, 210});
                DrawLineEx((Vector2){px + 19.0f * k, py + 29.0f * k - vague},
                           (Vector2){px + 36.0f * k, py + 29.0f * k + vague}, 2.1f * k, (Color){185, 232, 255, 210});
            } else if (tc == CASE_OBSTACLE_FALAISE) {
                DrawRectangle((int)px, (int)py, (int)taille_case, (int)taille_case, (Color){108, 98, 92, 255});
                Vector2 roc1[3] = {{px + 4.0f * k, py + 38.0f * k}, {px + 16.0f * k, py + 10.0f * k}, {px + 28.0f * k, py + 38.0f * k}};
                Vector2 roc2[3] = {{px + 18.0f * k, py + 38.0f * k}, {px + 30.0f * k, py + 14.0f * k}, {px + 41.0f * k, py + 38.0f * k}};
                DrawTriangle(roc1[0], roc1[2], roc1[1], (Color){82, 74, 70, 255});
                DrawTriangle(roc2[0], roc2[2], roc2[1], (Color){132, 122, 114, 255});
                DrawLineEx((Vector2){px + 16.0f * k, py + 10.0f * k}, (Vector2){px + 21.0f * k, py + 24.0f * k}, 2.0f * k, (Color){175, 166, 158, 220});
                DrawLineEx((Vector2){px + 30.0f * k, py + 14.0f * k}, (Vector2){px + 34.0f * k, py + 27.0f * k}, 2.0f * k, (Color){190, 182, 174, 220});
            } else if (tc == CASE_CENTRE_COLLECTE) {
                dessiner_centre_tri(px, py, taille_case);
            } else if (tc == CASE_STATION_RECHARGE) {
                dessiner_station_recharge(px, py, taille_case, temps);
            } else if (tc == CASE_POSTE_TECHNICIEN) {
                dessiner_poste_technicien(px, py, taille_case);
            } else if (tc == CASE_DECHET_DETECTE) {
                dessiner_dechet_sur_carte(px, py, taille_case, sim->types_dechets[y][x], temps);
            }

            DrawRectangleLines((int)px, (int)py, (int)taille_case, (int)taille_case, (Color){0, 0, 0, 20});
        }
    }

    // Zone de scan radar 3x3 du drone : strictement découpée à l'intérieur de la grille
    BeginScissorMode((int)grille_x, (int)grille_y, (int)largeur_grille, (int)hauteur_grille);
    {
        float scan_cx = grille_x + (vis_drone_x + 0.5f) * taille_case;
        float scan_cy = grille_y + (vis_drone_y + 0.5f) * taille_case;
        float taille_scan = taille_case * 3.0f;

        float rect_x = scan_cx - taille_scan * 0.5f;
        float rect_y = scan_cy - taille_scan * 0.5f;
        float rect_w = taille_scan;
        float rect_h = taille_scan;

        if (rect_x < grille_x) {
            rect_w -= (grille_x - rect_x);
            rect_x = grille_x;
        }
        if (rect_y < grille_y) {
            rect_h -= (grille_y - rect_y);
            rect_y = grille_y;
        }
        if (rect_x + rect_w > grille_x + largeur_grille) {
            rect_w = (grille_x + largeur_grille) - rect_x;
        }
        if (rect_y + rect_h > grille_y + hauteur_grille) {
            rect_h = (grille_y + hauteur_grille) - rect_y;
        }

        if (rect_w > 0.0f && rect_h > 0.0f) {
            DrawRectangle((int)rect_x, (int)rect_y, (int)rect_w, (int)rect_h, (Color){52, 231, 228, 38});
            DrawRectangleLinesEx((Rectangle){rect_x, rect_y, rect_w, rect_h}, 2.0f, (Color){52, 231, 228, 135});
        }
    }
    EndScissorMode();

    // Dessin du robot de collecte
    {
        float rx = grille_x + vis_robot_x * taille_case;
        float ry = grille_y + vis_robot_y * taille_case;
        dessiner_robot_dessus(rx, ry, taille_case, sim->charge_robot, sim->batterie_robot,
                              sim->dir_robot_x, sim->dir_robot_y);
    }

    // Dessin du drone de reconnaissance
    {
        float dcx = grille_x + (vis_drone_x + 0.5f) * taille_case;
        float dcy = grille_y + (vis_drone_y + 0.5f) * taille_case;
        float flottement = sinf(temps * 5.0f) * 2.0f * k;

        DrawCircle((int)dcx, (int)(dcy + 7.0f * k), 11.0f * k, (Color){0, 0, 0, 50});
        DrawLineEx((Vector2){dcx - 11.0f * k, dcy - 11.0f * k + flottement}, (Vector2){dcx + 11.0f * k, dcy + 11.0f * k + flottement}, 2.5f * k, (Color){45, 55, 65, 255});
        DrawLineEx((Vector2){dcx + 11.0f * k, dcy - 11.0f * k + flottement}, (Vector2){dcx - 11.0f * k, dcy + 11.0f * k + flottement}, 2.5f * k, (Color){45, 55, 65, 255});

        float rayon_helice = (5.5f + sinf(temps * 25.0f) * 0.6f) * k;
        DrawCircle((int)(dcx - 11.0f * k), (int)(dcy - 11.0f * k + flottement), rayon_helice, (Color){225, 248, 255, 195});
        DrawCircle((int)(dcx + 11.0f * k), (int)(dcy - 11.0f * k + flottement), rayon_helice, (Color){225, 248, 255, 195});
        DrawCircle((int)(dcx - 11.0f * k), (int)(dcy + 11.0f * k + flottement), rayon_helice, (Color){225, 248, 255, 195});
        DrawCircle((int)(dcx + 11.0f * k), (int)(dcy + 11.0f * k + flottement), rayon_helice, (Color){225, 248, 255, 195});

        DrawCircle((int)dcx, (int)(dcy + flottement), 10.5f * k, (Color){0, 180, 216, 255});
        DrawCircleLines((int)dcx, (int)(dcy + flottement), 10.5f * k, WHITE);
        DrawCircle((int)dcx, (int)(dcy + flottement), 3.5f * k, (sim->batterie_drone <= 0) ? RED : (Color){220, 250, 255, 255});
    }

    // Dessin du technicien lorsqu'il est en intervention
    if (sim->etat_tech != TECH_INACTIF) {
        float tcx = grille_x + (vis_tech_x + 0.5f) * taille_case;
        float tcy = grille_y + (vis_tech_y + 0.5f) * taille_case;
        dessiner_technicien_dessus(tcx, tcy, taille_case);
    }

    // Panneau latéral droit (HUD)
    DrawRectangleRounded((Rectangle){hud_x, hud_y, largeur_hud, hud_h}, 0.025f, 8, (Color){26, 33, 41, 255});
    DrawRectangleRoundedLines((Rectangle){hud_x, hud_y, largeur_hud, hud_h}, 0.025f, 8, (Color){58, 72, 86, 255});

    float cur_y = hud_y + 16.0f;
    float pad_x = hud_x + 20.0f;
    float inner_w = largeur_hud - 40.0f;

    ecrire_texte(TextFormat("DECHETS RECYCLES : %d", sim->dechets_recycles), pad_x, cur_y, 24.0f, (Color){94, 214, 133, 255});
    cur_y += 28.0f;
    ecrire_texte(TextFormat("Tour actuel : %d   |   Carte : %dx%d", sim->tour, COLONNES, LIGNES), pad_x, cur_y, 16.0f, (Color){185, 198, 210, 255});
    cur_y += 30.0f;

    int pct_drone = (sim->batterie_drone * 100) / BATTERIE_MAX_DRONE;
    Color col_bat_d = (sim->batterie_drone > 18) ? (Color){0, 184, 212, 255} : (Color){231, 76, 60, 255};
    ecrire_texte(TextFormat("Batterie Drone : %d / %d (%d%%)", sim->batterie_drone, BATTERIE_MAX_DRONE, pct_drone),
                 pad_x, cur_y, 16.0f, WHITE);
    cur_y += 20.0f;
    dessiner_barre_progression(pad_x, cur_y, inner_w, 13.0f, sim->batterie_drone, BATTERIE_MAX_DRONE, col_bat_d);
    cur_y += 17.0f;
    ecrire_texte(TextFormat("Drone : %s", sim->statut_drone), pad_x, cur_y, 15.0f, (Color){135, 225, 240, 255});
    cur_y += 25.0f;

    int pct_robot = (sim->batterie_robot * 100) / BATTERIE_MAX_ROBOT;
    Color col_bat_r = (sim->batterie_robot > 16) ? (Color){241, 196, 15, 255} : (Color){231, 76, 60, 255};
    ecrire_texte(TextFormat("Batterie Robot : %d / %d (%d%%)", sim->batterie_robot, BATTERIE_MAX_ROBOT, pct_robot),
                 pad_x, cur_y, 16.0f, WHITE);
    cur_y += 20.0f;
    dessiner_barre_progression(pad_x, cur_y, inner_w, 13.0f, sim->batterie_robot, BATTERIE_MAX_ROBOT, col_bat_r);
    cur_y += 17.0f;
    ecrire_texte(TextFormat("Robot : %s", sim->statut_robot), pad_x, cur_y, 15.0f, (Color){250, 220, 115, 255});
    cur_y += 25.0f;

    ecrire_texte(TextFormat("Benne Robot : %d / %d dechets", sim->charge_robot, CAPACITE_ROBOT), pad_x, cur_y, 16.0f, WHITE);
    cur_y += 20.0f;
    dessiner_barre_progression(pad_x, cur_y, inner_w, 13.0f, sim->charge_robot, CAPACITE_ROBOT, (Color){52, 152, 219, 255});
    cur_y += 23.0f;

    DrawRectangleRounded((Rectangle){pad_x, cur_y, inner_w, 38.0f}, 0.2f, 6, (Color){40, 48, 58, 255});
    ecrire_texte(TextFormat("Technicien : %s", sim->statut_tech), pad_x + 12.0f, cur_y + 10.0f, 15.0f, (Color){245, 176, 65, 255});
    cur_y += 48.0f;

    DrawLine((int)pad_x, (int)cur_y, (int)(pad_x + inner_w), (int)cur_y, (Color){65, 80, 95, 255});
    cur_y += 11.0f;
    ecrire_texte("STATISTIQUES DECHETS (Detectes / Tries)", pad_x, cur_y, 15.0f, (Color){165, 180, 195, 255});
    cur_y += 22.0f;

    // Mini icône bouteille plastique + stats
    dessiner_dechet_sur_carte(pad_x - 3.0f, cur_y - 4.0f, 24.0f, DECHET_PLASTIQUE, 0.0f);
    ecrire_texte(TextFormat("Plastique :  %d  /  %d", sim->stats.detectes[DECHET_PLASTIQUE], sim->stats.recycles[DECHET_PLASTIQUE]),
                 pad_x + 26.0f, cur_y + 1.0f, 16.0f, WHITE);
    cur_y += 24.0f;

    // Mini icône canette métal + stats
    dessiner_dechet_sur_carte(pad_x - 3.0f, cur_y - 4.0f, 24.0f, DECHET_METAL, 0.0f);
    ecrire_texte(TextFormat("Metal     :  %d  /  %d", sim->stats.detectes[DECHET_METAL], sim->stats.recycles[DECHET_METAL]),
                 pad_x + 26.0f, cur_y + 1.0f, 16.0f, WHITE);
    cur_y += 24.0f;

    // Mini icône bouteille verre + stats
    dessiner_dechet_sur_carte(pad_x - 3.0f, cur_y - 4.0f, 24.0f, DECHET_VERRE, 0.0f);
    ecrire_texte(TextFormat("Verre     :  %d  /  %d", sim->stats.detectes[DECHET_VERRE], sim->stats.recycles[DECHET_VERRE]),
                 pad_x + 26.0f, cur_y + 1.0f, 16.0f, WHITE);
    cur_y += 28.0f;

    DrawLine((int)pad_x, (int)cur_y, (int)(pad_x + inner_w), (int)cur_y, (Color){65, 80, 95, 255});
    cur_y += 11.0f;
    ecrire_texte("LEGENDE CARTE", pad_x, cur_y, 15.0f, (Color){165, 180, 195, 255});
    cur_y += 22.0f;

    dessiner_centre_tri(pad_x, cur_y - 2.0f, 24.0f);
    ecrire_texte("Centre de tri", pad_x + 32.0f, cur_y + 2.0f, 15.0f, (Color){145, 205, 250, 255});

    dessiner_station_recharge(pad_x + 180.0f, cur_y - 2.0f, 24.0f, temps);
    ecrire_texte("Borne recharge", pad_x + 212.0f, cur_y + 2.0f, 15.0f, (Color){225, 185, 255, 255});
    cur_y += 29.0f;

    dessiner_poste_technicien(pad_x, cur_y - 2.0f, 24.0f);
    ecrire_texte("Atelier technicien", pad_x + 32.0f, cur_y + 2.0f, 15.0f, (Color){248, 175, 85, 255});

    DrawRectangleRounded((Rectangle){pad_x + 182.0f, cur_y, 20.0f, 20.0f}, 0.2f, 4, (Color){108, 98, 92, 255});
    ecrire_texte("Falaises", pad_x + 212.0f, cur_y + 2.0f, 15.0f, (Color){195, 188, 182, 255});
    cur_y += 27.0f;

    DrawRectangleRounded((Rectangle){pad_x + 2.0f, cur_y, 20.0f, 20.0f}, 0.2f, 4, (Color){56, 142, 66, 255});
    ecrire_texte("Foret", pad_x + 32.0f, cur_y + 2.0f, 15.0f, (Color){145, 215, 155, 255});

    DrawRectangleRounded((Rectangle){pad_x + 182.0f, cur_y, 20.0f, 20.0f}, 0.2f, 4, (Color){48, 146, 212, 255});
    ecrire_texte("Plan d'eau", pad_x + 212.0f, cur_y + 2.0f, 15.0f, (Color){135, 205, 245, 255});
    cur_y += 30.0f;

    // Section COMMANDES déplacée sous la légende de carte (flèche jaune)
    DrawLine((int)pad_x, (int)cur_y, (int)(pad_x + inner_w), (int)cur_y, (Color){65, 80, 95, 255});
    cur_y += 10.0f;
    ecrire_texte("COMMANDES", pad_x, cur_y, 15.0f, (Color){165, 180, 195, 255});
    cur_y += 22.0f;

    // Ligne 1 : Drone et Robot
    DrawRectangleRounded((Rectangle){pad_x, cur_y, 76.0f, 24.0f}, 0.25f, 4, (Color){34, 52, 66, 255});
    ecrire_texte("Z Q S D", pad_x + 12.0f, cur_y + 4.0f, 15.0f, (Color){115, 225, 245, 255});
    ecrire_texte("Drone", pad_x + 84.0f, cur_y + 4.0f, 15.0f, WHITE);

    DrawRectangleRounded((Rectangle){pad_x + 180.0f, cur_y, 72.0f, 24.0f}, 0.25f, 4, (Color){62, 54, 32, 255});
    ecrire_texte("I J K L", pad_x + 194.0f, cur_y + 4.0f, 15.0f, (Color){250, 215, 100, 255});
    ecrire_texte("Robot", pad_x + 260.0f, cur_y + 4.0f, 15.0f, WHITE);
    cur_y += 30.0f;

    // Ligne 2 : Nouvelle carte et Quitter
    DrawRectangleRounded((Rectangle){pad_x, cur_y, 34.0f, 24.0f}, 0.25f, 4, (Color){36, 62, 46, 255});
    ecrire_texte("N", pad_x + 11.0f, cur_y + 4.0f, 15.0f, (Color){110, 230, 145, 255});
    ecrire_texte("Nouvelle carte", pad_x + 42.0f, cur_y + 4.0f, 15.0f, WHITE);

    DrawRectangleRounded((Rectangle){pad_x + 180.0f, cur_y, 82.0f, 24.0f}, 0.25f, 4, (Color){68, 36, 40, 255});
    ecrire_texte("X / Echap", pad_x + 188.0f, cur_y + 4.0f, 15.0f, (Color){245, 130, 130, 255});
    ecrire_texte("Quitter", pad_x + 270.0f, cur_y + 4.0f, 15.0f, WHITE);

    EndDrawing();
}
