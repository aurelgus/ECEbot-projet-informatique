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
static float vis_robots_x[NB_ROBOTS] = {-1.0f, -1.0f, -1.0f};
static float vis_robots_y[NB_ROBOTS] = {-1.0f, -1.0f, -1.0f};
static float vis_tech_x  = -1.0f;
static float vis_tech_y  = -1.0f;

static const Color COULEURS_ROBOTS[NB_ROBOTS] = {
    {245, 198, 22, 255},   // R1 : Or / Jaune industriel
    {48, 168, 240, 255},   // R2 : Bleu cyan haute visibilité
    {242, 118, 38, 255}    // R3 : Orange cuivré
};

static const Color COULEURS_ROBOTS_SOMBRES[NB_ROBOTS] = {
    {178, 136, 8, 255},
    {24, 108, 168, 255},
    {176, 74, 14, 255}
};

void init_affichage(void) {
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

    const char *chemins_polices_titre[] = {
        "C:/Windows/Fonts/impact.ttf",
        "C:/Windows/Fonts/arialbd.ttf",
        "C:/Windows/Fonts/segoeuib.ttf",
        "C:/Windows/Fonts/calibrib.ttf"
    };
    for (int i = 0; i < 4; i++) {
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
    DrawTextEx(police_ui, texte, (Vector2){x, y}, taille, 0.5f, couleur);
}

static void ecrire_titre_slide(const char *texte, float x, float y, float taille, Color couleur_principale) {
    DrawTextEx(police_titre, texte, (Vector2){x + 2.5f, y + 2.5f}, taille, 1.8f, (Color){6, 12, 16, 220});
    DrawTextEx(police_titre, texte, (Vector2){x, y}, taille, 1.8f, couleur_principale);
}

static void dessiner_barre_progression(float x, float y, float w, float h, int val, int max_val, Color couleur_pleine) {
    float ratio = (max_val > 0) ? (float)val / (float)max_val : 0.0f;
    if (ratio < 0.0f) ratio = 0.0f;
    if (ratio > 1.0f) ratio = 1.0f;

    DrawRectangleRounded((Rectangle){x, y, w, h}, 0.45f, 8, (Color){24, 30, 38, 255});
    if (ratio > 0.0f) {
        DrawRectangleRounded((Rectangle){x, y, w * ratio, h}, 0.45f, 8, couleur_pleine);
        // Reflet lumineux supérieur
        DrawRectangleRounded((Rectangle){x + 2.0f, y + 1.5f, fmaxf(0.0f, w * ratio - 4.0f), h * 0.35f},
                             0.45f, 6, (Color){255, 255, 255, 65});
    }
    DrawRectangleRoundedLines((Rectangle){x, y, w, h}, 0.45f, 8, (Color){82, 98, 114, 255});
}

// Déchets haute définition : bouteille plastique froissée, canette aluminium détaillée, bouteille verre translucide
static void dessiner_dechet_sur_carte(float px, float py, float s, TypeDechet td, float temps) {
    float cx = px + s * 0.5f;
    float cy = py + s * 0.5f;
    float k = s / 44.0f;
    float flottement = sinf(temps * 4.0f + (px + py) * 0.05f) * 1.15f * k;

    // Ombre au sol + halo coloré pulsant
    float pulse = 1.0f + sinf(temps * 5.0f) * 0.08f;
    Color halo = (td == DECHET_PLASTIQUE) ? (Color){235, 77, 75, 72} :
                 (td == DECHET_METAL)     ? (Color){185, 205, 222, 72} :
                                            (Color){46, 213, 115, 72};
    DrawEllipse((int)cx, (int)(cy + 9.5f * k), 11.0f * k, 4.2f * k, (Color){0, 0, 0, 75});
    DrawCircle((int)cx, (int)cy, 16.0f * k * pulse, halo);

    if (td == DECHET_PLASTIQUE) {
        // Bouteille plastique bleutée/corail avec nervures, étiquette blanche et bouchon rouge
        float by = cy + flottement;
        DrawRectangleRounded((Rectangle){cx - 7.0f * k, by - 5.0f * k, 14.0f * k, 16.5f * k}, 0.38f, 8, (Color){235, 82, 68, 255});
        // Reflet latéral brillant
        DrawRectangleRounded((Rectangle){cx - 4.8f * k, by - 3.5f * k, 3.0f * k, 13.5f * k}, 0.4f, 4, (Color){255, 165, 155, 190});
        // Étiquette centrale
        DrawRectangle((int)(cx - 6.2f * k), (int)(by + 0.5f * k), (int)(12.4f * k), (int)(5.2f * k), (Color){250, 248, 248, 245});
        DrawLineEx((Vector2){cx - 5.5f * k, by + 3.0f * k}, (Vector2){cx + 5.5f * k, by + 3.0f * k}, 1.3f * k, (Color){210, 60, 50, 220});
        // Goulot et bague
        DrawRectangleRounded((Rectangle){cx - 3.3f * k, by - 9.8f * k, 6.6f * k, 5.8f * k}, 0.25f, 4, (Color){245, 135, 125, 255});
        // Bouchon rouge vif
        DrawRectangleRounded((Rectangle){cx - 4.0f * k, by - 13.2f * k, 8.0f * k, 3.8f * k}, 0.35f, 4, (Color){190, 30, 24, 255});
        DrawRectangleRoundedLines((Rectangle){cx - 7.0f * k, by - 5.0f * k, 14.0f * k, 16.5f * k}, 0.38f, 8, WHITE);
    } else if (td == DECHET_METAL) {
        // Canette aluminium cylindrique avec dégradé métallique, couvercle et bande bleue
        float my = cy + flottement;
        DrawRectangleRounded((Rectangle){cx - 7.5f * k, my - 8.5f * k, 15.0f * k, 18.5f * k}, 0.26f, 8, (Color){115, 130, 142, 255});
        // Reflet spéculaire acier
        DrawRectangle((int)(cx - 4.5f * k), (int)(my - 7.5f * k), (int)(4.8f * k), (int)(16.5f * k), (Color){225, 236, 244, 240});
        // Bande décorative bleue
        DrawRectangle((int)(cx - 6.8f * k), (int)(my - 1.5f * k), (int)(13.6f * k), (int)(4.5f * k), (Color){41, 128, 185, 230});
        // Couvercle supérieur avec goupille
        DrawEllipse((int)cx, (int)(my - 8.5f * k), 7.5f * k, 2.8f * k, (Color){236, 244, 250, 255});
        DrawEllipseLines((int)cx, (int)(my - 8.5f * k), 7.5f * k, 2.8f * k, (Color){55, 65, 75, 255});
        DrawCircle((int)(cx + 1.5f * k), (int)(my - 8.5f * k), 1.4f * k, (Color){70, 80, 90, 255});
        DrawRectangleRoundedLines((Rectangle){cx - 7.5f * k, my - 8.5f * k, 15.0f * k, 18.5f * k}, 0.26f, 8, WHITE);
    } else if (td == DECHET_VERRE) {
        // Bouteille en verre vert émeraude translucide à long col et reflet brillant
        float vy = cy + flottement;
        DrawRectangleRounded((Rectangle){cx - 7.2f * k, vy - 2.5f * k, 14.4f * k, 14.5f * k}, 0.38f, 8, (Color){22, 148, 74, 255});
        DrawRectangleRounded((Rectangle){cx - 5.2f * k, vy - 1.0f * k, 10.4f * k, 11.5f * k}, 0.3f, 6, (Color){46, 198, 106, 210});
        // Long col
        DrawRectangleRounded((Rectangle){cx - 2.8f * k, vy - 12.0f * k, 5.6f * k, 10.5f * k}, 0.25f, 4, (Color){32, 175, 90, 255});
        // Bague supérieure
        DrawRectangleRounded((Rectangle){cx - 3.6f * k, vy - 13.0f * k, 7.2f * k, 2.6f * k}, 0.3f, 4, (Color){190, 250, 210, 255});
        // Reflet lumineux sur le verre
        DrawLineEx((Vector2){cx - 4.2f * k, vy + 0.5f * k}, (Vector2){cx - 4.2f * k, vy + 9.0f * k}, 2.0f * k, (Color){230, 255, 240, 245});
        DrawRectangleRoundedLines((Rectangle){cx - 7.2f * k, vy - 2.5f * k, 14.4f * k, 14.5f * k}, 0.38f, 8, (Color){205, 255, 222, 255});
    }
}

static void dessiner_centre_tri(float px, float py, float s, float temps) {
    float cx = px + s * 0.5f;
    float cy = py + s * 0.5f;
    float k = s / 44.0f;

    float pulse = 1.0f + sinf(temps * 3.2f) * 0.07f;
    DrawCircle((int)cx, (int)cy, s * 0.54f * pulse, (Color){52, 168, 235, 52});

    // Socle bâtiment industriel bleu acier
    DrawRectangleRounded((Rectangle){px + 2.5f * k, py + 4.5f * k, s - 5.0f * k, s - 6.0f * k}, 0.22f, 8, (Color){16, 38, 62, 200});
    DrawRectangleRounded((Rectangle){px + 2.5f * k, py + 2.0f * k, s - 5.0f * k, s - 6.0f * k}, 0.22f, 8, (Color){30, 108, 174, 255});
    // Toit métallique clair
    DrawRectangleRounded((Rectangle){px + 5.0f * k, py + 4.5f * k, s - 10.0f * k, s - 11.0f * k}, 0.2f, 6, (Color){44, 132, 204, 255});
    DrawRectangleRoundedLines((Rectangle){px + 2.5f * k, py + 2.0f * k, s - 5.0f * k, s - 6.0f * k}, 0.22f, 8, (Color){195, 234, 255, 255});

    // Emblème recyclage central
    DrawCircle((int)cx, (int)cy, s * 0.30f, (Color){236, 250, 255, 250});
    Color vert_tri = (Color){24, 164, 82, 255};
    Vector2 p1 = {cx, cy - 8.5f * k};
    Vector2 p2 = {cx + 8.0f * k, cy + 5.5f * k};
    Vector2 p3 = {cx - 8.0f * k, cy + 5.5f * k};
    DrawLineEx(p1, p2, 2.4f * k, vert_tri);
    DrawLineEx(p2, p3, 2.4f * k, vert_tri);
    DrawLineEx(p3, p1, 2.4f * k, vert_tri);
    DrawCircle((int)p1.x, (int)p1.y, 2.2f * k, vert_tri);
    DrawCircle((int)p2.x, (int)p2.y, 2.2f * k, vert_tri);
    DrawCircle((int)p3.x, (int)p3.y, 2.2f * k, vert_tri);
}

static void dessiner_station_recharge(float px, float py, float s, float temps) {
    float cx = px + s * 0.5f;
    float cy = py + s * 0.5f;
    float k = s / 44.0f;

    DrawCircle((int)cx, (int)cy, s * 0.54f, (Color){168, 85, 247, 55});
    DrawRectangleRounded((Rectangle){px + 3.5f * k, py + 4.5f * k, s - 7.0f * k, s - 7.0f * k}, 0.28f, 8, (Color){62, 24, 92, 210});
    DrawRectangleRounded((Rectangle){px + 3.5f * k, py + 2.5f * k, s - 7.0f * k, s - 7.0f * k}, 0.28f, 8, (Color){104, 46, 146, 255});
    DrawRectangleRoundedLines((Rectangle){px + 3.5f * k, py + 2.5f * k, s - 7.0f * k, s - 7.0f * k}, 0.28f, 8, (Color){230, 188, 255, 255});

    float r_anneau = s * 0.32f + sinf(temps * 4.5f) * 1.3f * k;
    DrawCircleLines((int)cx, (int)cy, r_anneau, (Color){255, 236, 110, 240});

    Vector2 t1[3] = {{cx + 2.0f * k, cy - 11.0f * k}, {cx - 6.0f * k, cy + 1.5f * k}, {cx + 1.0f * k, cy + 1.5f * k}};
    Vector2 t2[3] = {{cx - 2.0f * k, cy + 11.0f * k}, {cx + 6.0f * k, cy - 1.5f * k}, {cx - 1.0f * k, cy - 1.5f * k}};
    DrawTriangle(t1[0], t1[1], t1[2], (Color){255, 228, 78, 255});
    DrawTriangle(t2[0], t2[1], t2[2], (Color){255, 228, 78, 255});
}

static void dessiner_poste_technicien(float px, float py, float s) {
    float cx = px + s * 0.5f;
    float cy = py + s * 0.5f;
    float k = s / 44.0f;

    DrawRectangleRounded((Rectangle){px + 3.5f * k, py + 4.5f * k, s - 7.0f * k, s - 7.0f * k}, 0.24f, 8, (Color){145, 56, 8, 210});
    DrawRectangleRounded((Rectangle){px + 3.5f * k, py + 2.5f * k, s - 7.0f * k, s - 7.0f * k}, 0.24f, 8, (Color){214, 88, 18, 255});
    DrawRectangleRoundedLines((Rectangle){px + 3.5f * k, py + 2.5f * k, s - 7.0f * k, s - 7.0f * k}, 0.24f, 8, (Color){255, 228, 190, 255});

    DrawLineEx((Vector2){cx - 7.5f * k, cy + 7.5f * k}, (Vector2){cx + 6.5f * k, cy - 6.5f * k}, 4.2f * k, WHITE);
    DrawCircle((int)(cx - 8.0f * k), (int)(cy + 8.0f * k), 4.2f * k, WHITE);
    DrawCircle((int)(cx + 7.5f * k), (int)(cy - 7.5f * k), 5.2f * k, WHITE);
    DrawCircle((int)(cx + 9.2f * k), (int)(cy - 9.2f * k), 2.6f * k, (Color){214, 88, 18, 255});
}

// Robot haute définition : chenilles crantées, châssis bicouche, pare-chocs, benne articulée, phares LED + cône lumineux
static void dessiner_robot_dessus(float rx, float ry, float s, const RobotCollecte *rob,
                                  Color col_clair, Color col_sombre, bool est_selectionne_manuel, float temps) {
    float cx = rx + s * 0.5f;
    float cy = ry + s * 0.5f;
    float k = s / 44.0f;

    // Halo de sélection en mode manuel
    if (est_selectionne_manuel) {
        float r_sel = s * 0.56f + sinf(temps * 6.5f) * 1.6f * k;
        DrawCircleLines((int)cx, (int)cy, r_sel, (Color){112, 236, 152, 245});
        DrawCircleLines((int)cx, (int)cy, r_sel + 1.5f, (Color){112, 236, 152, 130});
    }

    // Aura de recharge bleutée/violette si le robot est en train de charger
    if (rob->en_recharge_auto && rob->accum_recharge > 0.0f) {
        float r_chg = s * 0.48f + sinf(temps * 8.0f) * 2.0f * k;
        DrawCircleLines((int)cx, (int)cy, r_chg, (Color){180, 120, 255, 220});
    }

    // Ombre portée réaliste
    DrawRectangleRounded((Rectangle){rx + 4.5f * k, ry + 8.5f * k, s - 9.0f * k, s - 11.0f * k}, 0.30f, 8, (Color){0, 0, 0, 85});

    bool vertical = (rob->dir_y != 0 && rob->dir_x == 0);
    if (!vertical) {
        // Chenilles crantées haut et bas
        DrawRectangleRounded((Rectangle){rx + 5.0f * k, ry + 4.5f * k, s - 10.0f * k, 6.5f * k}, 0.4f, 6, (Color){28, 34, 42, 255});
        DrawRectangleRounded((Rectangle){rx + 5.0f * k, ry + s - 11.0f * k, s - 10.0f * k, 6.5f * k}, 0.4f, 6, (Color){28, 34, 42, 255});
        for (int c = 0; c < 4; c++) {
            float tx = rx + (9.0f + c * 7.0f) * k;
            DrawLineEx((Vector2){tx, ry + 5.0f * k}, (Vector2){tx, ry + 10.5f * k}, 1.5f * k, (Color){75, 88, 102, 255});
            DrawLineEx((Vector2){tx, ry + s - 10.5f * k}, (Vector2){tx, ry + s - 5.0f * k}, 1.5f * k, (Color){75, 88, 102, 255});
        }

        // Châssis principal bicouche
        DrawRectangleRounded((Rectangle){rx + 7.5f * k, ry + 8.5f * k, s - 15.0f * k, s - 17.0f * k}, 0.28f, 8, col_sombre);
        DrawRectangleRounded((Rectangle){rx + 8.5f * k, ry + 9.5f * k, s - 17.0f * k, s - 19.0f * k}, 0.25f, 8, col_clair);
        DrawRectangleRoundedLines((Rectangle){rx + 7.5f * k, ry + 8.5f * k, s - 15.0f * k, s - 17.0f * k}, 0.28f, 8, WHITE);

        // Cabine avant et benne arrière
        float avant_x = (rob->dir_x >= 0) ? (rx + s - 15.5f * k) : (rx + 9.0f * k);
        float benne_x = (rob->dir_x >= 0) ? (rx + 10.0f * k) : (rx + s - 22.5f * k);
        DrawRectangleRounded((Rectangle){avant_x, ry + 11.5f * k, 6.5f * k, s - 23.0f * k}, 0.3f, 6, (Color){32, 44, 58, 255});
        DrawRectangleRounded((Rectangle){benne_x, ry + 11.5f * k, 12.5f * k, s - 23.0f * k}, 0.22f, 6, (Color){22, 28, 36, 200});

        // Phares LED + cône lumineux doux devant le robot
        float phare_x = (rob->dir_x >= 0) ? (rx + s - 6.5f * k) : (rx + 6.5f * k);
        float dir_sign = (rob->dir_x >= 0) ? 1.0f : -1.0f;
        DrawTriangle((Vector2){phare_x, ry + 14.0f * k},
                     (Vector2){phare_x + dir_sign * 13.0f * k, ry + 9.0f * k},
                     (Vector2){phare_x + dir_sign * 13.0f * k, ry + 19.0f * k},
                     (Color){255, 250, 195, 42});
        DrawTriangle((Vector2){phare_x, ry + s - 14.0f * k},
                     (Vector2){phare_x + dir_sign * 13.0f * k, ry + s - 19.0f * k},
                     (Vector2){phare_x + dir_sign * 13.0f * k, ry + s - 9.0f * k},
                     (Color){255, 250, 195, 42});
        DrawCircle((int)phare_x, (int)(ry + 14.0f * k), 2.1f * k, (Color){255, 252, 200, 250});
        DrawCircle((int)phare_x, (int)(ry + s - 14.0f * k), 2.1f * k, (Color){255, 252, 200, 250});

        for (int i = 0; i < rob->charge && i < 3; i++) {
            DrawCircle((int)(benne_x + 6.2f * k), (int)(ry + (15.5f + i * 6.5f) * k), 2.4f * k, (Color){46, 213, 115, 255});
        }
    } else {
        // Chenilles crantées gauche et droite
        DrawRectangleRounded((Rectangle){rx + 4.5f * k, ry + 5.0f * k, 6.5f * k, s - 10.0f * k}, 0.4f, 6, (Color){28, 34, 42, 255});
        DrawRectangleRounded((Rectangle){rx + s - 11.0f * k, ry + 5.0f * k, 6.5f * k, s - 10.0f * k}, 0.4f, 6, (Color){28, 34, 42, 255});
        for (int c = 0; c < 4; c++) {
            float ty = ry + (9.0f + c * 7.0f) * k;
            DrawLineEx((Vector2){rx + 5.0f * k, ty}, (Vector2){rx + 10.5f * k, ty}, 1.5f * k, (Color){75, 88, 102, 255});
            DrawLineEx((Vector2){rx + s - 10.5f * k, ty}, (Vector2){rx + s - 5.0f * k, ty}, 1.5f * k, (Color){75, 88, 102, 255});
        }

        DrawRectangleRounded((Rectangle){rx + 8.5f * k, ry + 7.5f * k, s - 17.0f * k, s - 15.0f * k}, 0.28f, 8, col_sombre);
        DrawRectangleRounded((Rectangle){rx + 9.5f * k, ry + 8.5f * k, s - 19.0f * k, s - 17.0f * k}, 0.25f, 8, col_clair);
        DrawRectangleRoundedLines((Rectangle){rx + 8.5f * k, ry + 7.5f * k, s - 17.0f * k, s - 15.0f * k}, 0.28f, 8, WHITE);

        float avant_y = (rob->dir_y > 0) ? (ry + s - 15.5f * k) : (ry + 9.0f * k);
        float benne_y = (rob->dir_y > 0) ? (ry + 10.0f * k) : (ry + s - 22.5f * k);
        DrawRectangleRounded((Rectangle){rx + 11.5f * k, avant_y, s - 23.0f * k, 6.5f * k}, 0.3f, 6, (Color){32, 44, 58, 255});
        DrawRectangleRounded((Rectangle){rx + 11.5f * k, benne_y, s - 23.0f * k, 12.5f * k}, 0.22f, 6, (Color){22, 28, 36, 200});

        float phare_y = (rob->dir_y > 0) ? (ry + s - 6.5f * k) : (ry + 6.5f * k);
        DrawCircle((int)(rx + 14.0f * k), (int)phare_y, 2.1f * k, (Color){255, 252, 200, 250});
        DrawCircle((int)(rx + s - 14.0f * k), (int)phare_y, 2.1f * k, (Color){255, 252, 200, 250});

        for (int i = 0; i < rob->charge && i < 3; i++) {
            DrawCircle((int)(rx + (15.5f + i * 6.5f) * k), (int)(benne_y + 6.2f * k), 2.4f * k, (Color){46, 213, 115, 255});
        }
    }

    // Badge central numéroté (1, 2, 3)
    Color col_badge = (rob->batterie <= 0) ? RED : (Color){18, 24, 32, 245};
    DrawCircle((int)cx, (int)cy, 6.6f * k, col_badge);
    DrawCircleLines((int)cx, (int)cy, 6.6f * k, WHITE);
    ecrire_texte(TextFormat("%d", rob->id), cx - 3.3f * k, cy - 5.8f * k, 12.0f * k, WHITE);
}

// Drone quadricoptère haute définition avec bras carbone, rotors animés et capteur optique bleu cyan
static void dessiner_drone_dessus(float dcx, float dcy, float s, int batterie, float temps) {
    float k = s / 44.0f;
    float flottement = sinf(temps * 5.2f) * 2.1f * k;
    float dy = dcy + flottement;

    // Ombre portée au sol
    DrawEllipse((int)dcx, (int)(dcy + 9.0f * k), 13.0f * k, 6.5f * k, (Color){0, 0, 0, 65});

    // Bras en X en fibre de carbone
    DrawLineEx((Vector2){dcx - 12.5f * k, dy - 12.5f * k}, (Vector2){dcx + 12.5f * k, dy + 12.5f * k}, 3.2f * k, (Color){36, 44, 54, 255});
    DrawLineEx((Vector2){dcx + 12.5f * k, dy - 12.5f * k}, (Vector2){dcx - 12.5f * k, dy + 12.5f * k}, 3.2f * k, (Color){36, 44, 54, 255});

    // 4 rotors avec disque de rotation translucide et pales tournantes
    float offsets[4][2] = {{-12.5f, -12.5f}, {12.5f, -12.5f}, {-12.5f, 12.5f}, {12.5f, 12.5f}};
    for (int i = 0; i < 4; i++) {
        float rx = dcx + offsets[i][0] * k;
        float ry = dy + offsets[i][1] * k;
        float rayon_helice = (6.2f + sinf(temps * 28.0f + i) * 0.5f) * k;
        DrawCircle((int)rx, (int)ry, rayon_helice, (Color){210, 245, 255, 130});
        DrawCircleLines((int)rx, (int)ry, rayon_helice, (Color){240, 252, 255, 220});

        // Pale en rotation rapide
        float ang = temps * 26.0f + i * 1.57f;
        float px = cosf(ang) * rayon_helice * 0.9f;
        float py = sinf(ang) * rayon_helice * 0.9f;
        DrawLineEx((Vector2){rx - px, ry - py}, (Vector2){rx + px, ry + py}, 1.6f * k, WHITE);
        DrawCircle((int)rx, (int)ry, 2.2f * k, (Color){44, 58, 72, 255});
    }

    // Fuselage aérodynamique central
    DrawCircle((int)dcx, (int)dy, 10.5f * k, (Color){0, 145, 195, 255});
    DrawCircle((int)dcx, (int)dy, 8.2f * k, (Color){0, 195, 235, 255});
    DrawCircleLines((int)dcx, (int)dy, 10.5f * k, WHITE);

    // Lentille caméra / LED statut
    Color col_led = (batterie <= 0) ? RED : (Color){230, 255, 255, 255};
    DrawCircle((int)dcx, (int)dy, 3.8f * k, (Color){18, 32, 44, 255});
    DrawCircle((int)dcx, (int)dy, 2.3f * k, col_led);
}

static void dessiner_technicien_dessus(float tcx, float tcy, float s) {
    float k = s / 44.0f;
    DrawCircle((int)tcx, (int)(tcy + 3.0f * k), 13.0f * k, (Color){0, 0, 0, 75});
    DrawEllipse((int)tcx, (int)tcy, 13.5f * k, 9.5f * k, (Color){235, 108, 22, 255});
    DrawEllipseLines((int)tcx, (int)tcy, 13.5f * k, 9.5f * k, WHITE);

    DrawLineEx((Vector2){tcx - 8.0f * k, tcy - 5.0f * k}, (Vector2){tcx - 8.0f * k, tcy + 5.0f * k}, 2.2f * k, (Color){220, 255, 120, 255});
    DrawLineEx((Vector2){tcx + 8.0f * k, tcy - 5.0f * k}, (Vector2){tcx + 8.0f * k, tcy + 5.0f * k}, 2.2f * k, (Color){220, 255, 120, 255});

    DrawCircle((int)tcx, (int)tcy, 7.0f * k, (Color){255, 214, 10, 255});
    DrawCircleLines((int)tcx, (int)tcy, 7.0f * k, (Color){60, 48, 12, 255});
    DrawLineEx((Vector2){tcx, tcy - 5.5f * k}, (Vector2){tcx, tcy + 5.5f * k}, 1.8f * k, (Color){212, 168, 0, 255});
}

void afficher_simulation(Simulation *sim, float dt) {
    float temps = (float)GetTime();

    int sw = GetScreenWidth();
    int sh = GetScreenHeight();
    float marge_x = 20.0f;
    float barre_haut = 62.0f;
    float marge_y = barre_haut + 12.0f;
    float marge_bas = 18.0f;
    float largeur_hud = 440.0f;

    float dispo_w = (float)sw - (marge_x * 3.0f) - largeur_hud;
    float dispo_h = (float)sh - marge_y - marge_bas;
    float taille_case_w = floorf(dispo_w / (float)COLONNES);
    float taille_case_h = floorf(dispo_h / (float)LIGNES);
    float taille_case = (taille_case_w < taille_case_h) ? taille_case_w : taille_case_h;
    if (taille_case < 16.0f) taille_case = 16.0f;

    float largeur_grille = taille_case * (float)COLONNES;
    float hauteur_grille = taille_case * (float)LIGNES;

    float grille_x = marge_x + (dispo_w - largeur_grille) * 0.5f;
    float grille_y = marge_y + (dispo_h - hauteur_grille) * 0.5f;
    float hud_x = grille_x + largeur_grille + marge_x;
    float hud_y = grille_y - 6.0f;
    float hud_h = hauteur_grille + 12.0f;

    float k = taille_case / 44.0f;

    float vitesse_lissage = 16.0f * dt;
    if (vitesse_lissage > 1.0f) vitesse_lissage = 1.0f;

    if (vis_drone_x < 0.0f || fabsf((float)sim->drone.x - vis_drone_x) > 3.5f || fabsf((float)sim->drone.y - vis_drone_y) > 3.5f) {
        vis_drone_x = (float)sim->drone.x;
        vis_drone_y = (float)sim->drone.y;
    }
    vis_drone_x += ((float)sim->drone.x - vis_drone_x) * vitesse_lissage;
    vis_drone_y += ((float)sim->drone.y - vis_drone_y) * vitesse_lissage;

    for (int i = 0; i < NB_ROBOTS; i++) {
        if (vis_robots_x[i] < 0.0f ||
            fabsf((float)sim->robots[i].pos.x - vis_robots_x[i]) > 3.5f ||
            fabsf((float)sim->robots[i].pos.y - vis_robots_y[i]) > 3.5f) {
            vis_robots_x[i] = (float)sim->robots[i].pos.x;
            vis_robots_y[i] = (float)sim->robots[i].pos.y;
        }
        vis_robots_x[i] += ((float)sim->robots[i].pos.x - vis_robots_x[i]) * vitesse_lissage;
        vis_robots_y[i] += ((float)sim->robots[i].pos.y - vis_robots_y[i]) * vitesse_lissage;
    }

    if (vis_tech_x < 0.0f || fabsf((float)sim->technicien.x - vis_tech_x) > 3.5f || fabsf((float)sim->technicien.y - vis_tech_y) > 3.5f) {
        vis_tech_x = (float)sim->technicien.x;
        vis_tech_y = (float)sim->technicien.y;
    }
    vis_tech_x += ((float)sim->technicien.x - vis_tech_x) * vitesse_lissage;
    vis_tech_y += ((float)sim->technicien.y - vis_tech_y) * vitesse_lissage;

    BeginDrawing();
    ClearBackground((Color){14, 19, 25, 255});

    // Bandeau supérieur avec titre façon slide et boutons de mode
    DrawRectangle(0, 0, sw, (int)barre_haut, (Color){9, 13, 18, 255});
    DrawLine(0, (int)barre_haut, sw, (int)barre_haut, (Color){54, 138, 92, 255});

    DrawRectangleRounded((Rectangle){marge_x, 14.0f, 7.0f, 34.0f}, 0.5f, 4, (Color){94, 214, 133, 255});
    ecrire_titre_slide("ECOBOTS : RESERVE NATURELLE", marge_x + 18.0f, 12.0f, 36.0f, (Color){112, 236, 152, 255});

    Rectangle btn_auto = {(float)sw - 430.0f, 12.0f, 195.0f, 38.0f};
    Rectangle btn_manu = {(float)sw - 222.0f, 12.0f, 195.0f, 38.0f};

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        Vector2 souris = GetMousePosition();
        if (CheckCollisionPointRec(souris, btn_auto) && sim->mode != MODE_AUTOMATIQUE) {
            basculer_mode_simulation(sim);
        } else if (CheckCollisionPointRec(souris, btn_manu) && sim->mode != MODE_MANUEL) {
            basculer_mode_simulation(sim);
        }
    }

    bool est_auto = (sim->mode == MODE_AUTOMATIQUE);
    DrawRectangleRounded(btn_auto, 0.3f, 6, est_auto ? (Color){36, 142, 82, 255} : (Color){28, 36, 46, 255});
    DrawRectangleRoundedLines(btn_auto, 0.3f, 6, est_auto ? (Color){130, 250, 175, 255} : (Color){72, 86, 102, 255});
    ecrire_texte("MODE AUTOMATIQUE [M]", btn_auto.x + 16.0f, btn_auto.y + 10.0f, 16.0f, WHITE);

    DrawRectangleRounded(btn_manu, 0.3f, 6, !est_auto ? (Color){41, 128, 185, 255} : (Color){28, 36, 46, 255});
    DrawRectangleRoundedLines(btn_manu, 0.3f, 6, !est_auto ? (Color){145, 215, 255, 255} : (Color){72, 86, 102, 255});
    ecrire_texte("MODE MANUEL [M]", btn_manu.x + 28.0f, btn_manu.y + 10.0f, 16.0f, WHITE);

    // Cadre extérieur et relief de la grille
    DrawRectangleRounded((Rectangle){grille_x - 8.0f, grille_y - 6.0f, largeur_grille + 16.0f, hauteur_grille + 16.0f},
                         0.015f, 8, (Color){6, 10, 14, 200});
    DrawRectangleRounded((Rectangle){grille_x - 6.0f, grille_y - 6.0f, largeur_grille + 12.0f, hauteur_grille + 12.0f},
                         0.012f, 8, (Color){46, 66, 52, 255});

    // Dessin de la carte haute qualité (prairie texturée, forêts multi-houppiers, eau ondulante, falaises stratifiées)
    for (int y = 0; y < LIGNES; y++) {
        for (int x = 0; x < COLONNES; x++) {
            float px = grille_x + (float)x * taille_case;
            float py = grille_y + (float)y * taille_case;

            Color col_sol = ((x + y) % 2 == 0) ? (Color){160, 212, 134, 255} : (Color){150, 202, 124, 255};
            DrawRectangle((int)px, (int)py, (int)taille_case, (int)taille_case, col_sol);

            // Brins d'herbe et fleurs sauvages déterministes
            int hash = (x * 19 + y * 37) % 13;
            if (hash == 0 || hash == 5) {
                DrawLineEx((Vector2){px + 11.0f * k, py + 31.0f * k}, (Vector2){px + 9.0f * k, py + 26.0f * k}, 1.4f * k, (Color){118, 174, 92, 255});
                DrawLineEx((Vector2){px + 13.0f * k, py + 31.0f * k}, (Vector2){px + 15.0f * k, py + 27.0f * k}, 1.4f * k, (Color){118, 174, 92, 255});
            } else if (hash == 8) {
                DrawCircle((int)(px + 28.0f * k), (int)(py + 15.0f * k), 2.1f * k, (Color){255, 240, 135, 225});
                DrawCircle((int)(px + 28.0f * k), (int)(py + 15.0f * k), 0.9f * k, (Color){230, 140, 40, 255});
            }

            TypeCase tc = sim->grille[y][x];
            if (tc == CASE_OBSTACLE_FORET) {
                DrawRectangle((int)px, (int)py, (int)taille_case, (int)taille_case, (Color){72, 144, 68, 255});
                // Ombre sous le feuillage
                DrawEllipse((int)(px + 22.0f * k), (int)(py + 36.5f * k), 14.0f * k, 5.5f * k, (Color){34, 80, 34, 185});
                // Tronc texturé
                DrawRectangle((int)(px + 19.0f * k), (int)(py + 25.0f * k), (int)(6.0f * k), (int)(11.5f * k), (Color){98, 60, 28, 255});
                // Houppier multi-couches avec lumière zénithale
                DrawCircle((int)(px + 22.0f * k), (int)(py + 19.5f * k), 14.0f * k, (Color){28, 98, 38, 255});
                DrawCircle((int)(px + 16.5f * k), (int)(py + 15.5f * k), 8.6f * k, (Color){52, 142, 62, 255});
                DrawCircle((int)(px + 26.5f * k), (int)(py + 17.5f * k), 7.6f * k, (Color){40, 120, 50, 255});
                DrawCircle((int)(px + 15.0f * k), (int)(py + 12.5f * k), 3.6f * k, (Color){96, 184, 98, 195});
            } else if (tc == CASE_OBSTACLE_EAU) {
                DrawRectangle((int)px, (int)py, (int)taille_case, (int)taille_case, (Color){38, 138, 206, 255});
                // Bordure de berge supérieure ombrée
                DrawRectangle((int)px, (int)py, (int)taille_case, (int)(4.5f * k), (Color){24, 104, 168, 190});
                float vague = sinf(temps * 2.8f + (float)(x + y) * 0.8f) * 2.3f * k;
                DrawLineEx((Vector2){px + 6.0f * k, py + 15.0f * k + vague},
                           (Vector2){px + 23.0f * k, py + 15.0f * k - vague}, 2.2f * k, (Color){195, 240, 255, 230});
                DrawLineEx((Vector2){px + 19.0f * k, py + 29.0f * k - vague},
                           (Vector2){px + 37.0f * k, py + 29.0f * k + vague}, 2.2f * k, (Color){195, 240, 255, 230});
            } else if (tc == CASE_OBSTACLE_FALAISE) {
                DrawRectangle((int)px, (int)py, (int)taille_case, (int)taille_case, (Color){98, 88, 82, 255});
                Vector2 roc1[3] = {{px + 3.5f * k, py + 38.5f * k}, {px + 16.0f * k, py + 9.5f * k}, {px + 28.5f * k, py + 38.5f * k}};
                Vector2 roc2[3] = {{px + 17.5f * k, py + 38.5f * k}, {px + 30.0f * k, py + 13.5f * k}, {px + 41.5f * k, py + 38.5f * k}};
                DrawTriangle(roc1[0], roc1[2], roc1[1], (Color){74, 66, 62, 255});
                DrawTriangle(roc2[0], roc2[2], roc2[1], (Color){132, 122, 114, 255});
                // Arêtes rocheuses éclairées
                DrawLineEx((Vector2){px + 16.0f * k, py + 9.5f * k}, (Vector2){px + 21.0f * k, py + 24.0f * k}, 2.1f * k, (Color){192, 184, 176, 235});
                DrawLineEx((Vector2){px + 30.0f * k, py + 13.5f * k}, (Vector2){px + 34.5f * k, py + 27.0f * k}, 2.1f * k, (Color){206, 198, 190, 235});
            } else if (tc == CASE_CENTRE_COLLECTE) {
                dessiner_centre_tri(px, py, taille_case, temps);
            } else if (tc == CASE_STATION_RECHARGE) {
                dessiner_station_recharge(px, py, taille_case, temps);
            } else if (tc == CASE_POSTE_TECHNICIEN) {
                dessiner_poste_technicien(px, py, taille_case);
            } else if (tc == CASE_DECHET_DETECTE) {
                dessiner_dechet_sur_carte(px, py, taille_case, sim->types_dechets[y][x], temps);
            }

            DrawRectangleLines((int)px, (int)py, (int)taille_case, (int)taille_case, (Color){0, 0, 0, 16});
        }
    }

    // Lignes de liaison coopérative en mode automatique
    if (sim->mode == MODE_AUTOMATIQUE) {
        for (int i = 0; i < NB_ROBOTS; i++) {
            if (sim->robots[i].a_cible && sim->robots[i].batterie > 0) {
                float sx = grille_x + (vis_robots_x[i] + 0.5f) * taille_case;
                float sy = grille_y + (vis_robots_y[i] + 0.5f) * taille_case;
                float tx = grille_x + ((float)sim->robots[i].cible_actuelle.x + 0.5f) * taille_case;
                float ty = grille_y + ((float)sim->robots[i].cible_actuelle.y + 0.5f) * taille_case;
                Color col_lien = COULEURS_ROBOTS[i];
                col_lien.a = 120;
                DrawLineEx((Vector2){sx, sy}, (Vector2){tx, ty}, 1.9f, col_lien);
                DrawCircleLines((int)tx, (int)ty, 5.8f * k, col_lien);
            }
        }
    }

    // Zone radar 3x3 du drone strictement découpée dans la grille
    BeginScissorMode((int)grille_x, (int)grille_y, (int)largeur_grille, (int)hauteur_grille);
    {
        float scan_cx = grille_x + (vis_drone_x + 0.5f) * taille_case;
        float scan_cy = grille_y + (vis_drone_y + 0.5f) * taille_case;
        float taille_scan = taille_case * 3.0f;

        float rect_x = scan_cx - taille_scan * 0.5f;
        float rect_y = scan_cy - taille_scan * 0.5f;
        float rect_w = taille_scan;
        float rect_h = taille_scan;

        if (rect_x < grille_x) { rect_w -= (grille_x - rect_x); rect_x = grille_x; }
        if (rect_y < grille_y) { rect_h -= (grille_y - rect_y); rect_y = grille_y; }
        if (rect_x + rect_w > grille_x + largeur_grille) rect_w = (grille_x + largeur_grille) - rect_x;
        if (rect_y + rect_h > grille_y + hauteur_grille) rect_h = (grille_y + hauteur_grille) - rect_y;

        if (rect_w > 0.0f && rect_h > 0.0f) {
            DrawRectangle((int)rect_x, (int)rect_y, (int)rect_w, (int)rect_h, (Color){52, 231, 228, 36});
            DrawRectangleLinesEx((Rectangle){rect_x, rect_y, rect_w, rect_h}, 2.0f, (Color){52, 231, 228, 155});
        }
    }
    EndScissorMode();

    // Dessin de la flotte des 3 robots coopératifs
    for (int i = 0; i < NB_ROBOTS; i++) {
        float rx = grille_x + vis_robots_x[i] * taille_case;
        float ry = grille_y + vis_robots_y[i] * taille_case;
        bool sel_manuel = (sim->mode == MODE_MANUEL && sim->robot_actif_manuel == i);
        dessiner_robot_dessus(rx, ry, taille_case, &sim->robots[i],
                              COULEURS_ROBOTS[i], COULEURS_ROBOTS_SOMBRES[i], sel_manuel, temps);
    }

    // Dessin du drone haute définition
    {
        float dcx = grille_x + (vis_drone_x + 0.5f) * taille_case;
        float dcy = grille_y + (vis_drone_y + 0.5f) * taille_case;
        dessiner_drone_dessus(dcx, dcy, taille_case, sim->batterie_drone, temps);
    }

    // Dessin du technicien
    if (sim->etat_tech != TECH_INACTIF) {
        float tcx = grille_x + (vis_tech_x + 0.5f) * taille_case;
        float tcy = grille_y + (vis_tech_y + 0.5f) * taille_case;
        dessiner_technicien_dessus(tcx, tcy, taille_case);
    }

    // Panneau latéral droit (HUD)
    DrawRectangleRounded((Rectangle){hud_x, hud_y, largeur_hud, hud_h}, 0.025f, 8, (Color){22, 29, 37, 255});
    DrawRectangleRoundedLines((Rectangle){hud_x, hud_y, largeur_hud, hud_h}, 0.025f, 8, (Color){58, 72, 86, 255});

    float cur_y = hud_y + 14.0f;
    float pad_x = hud_x + 18.0f;
    float inner_w = largeur_hud - 36.0f;

    ecrire_texte(TextFormat("DECHETS RECYCLES : %d", sim->dechets_recycles), pad_x, cur_y, 23.0f, (Color){94, 214, 133, 255});
    cur_y += 26.0f;
    ecrire_texte(TextFormat("Tour : %d  |  Mode : %s", sim->tour,
                            sim->mode == MODE_AUTOMATIQUE ? "AUTOMATIQUE" : "MANUEL"),
                 pad_x, cur_y, 15.0f, sim->mode == MODE_AUTOMATIQUE ? (Color){112, 236, 152, 255} : (Color){135, 215, 255, 255});
    cur_y += 24.0f;

    int pct_drone = (sim->batterie_drone * 100) / BATTERIE_MAX_DRONE;
    Color col_bat_d = (sim->batterie_drone > 22) ? (Color){0, 184, 212, 255} : (Color){231, 76, 60, 255};
    ecrire_texte(TextFormat("Drone : %d%%  (%s)", pct_drone, sim->statut_drone), pad_x, cur_y, 14.5f, (Color){145, 230, 245, 255});
    cur_y += 18.0f;
    dessiner_barre_progression(pad_x, cur_y, inner_w, 10.0f, sim->batterie_drone, BATTERIE_MAX_DRONE, col_bat_d);
    cur_y += 16.0f;

    // Cartes des 3 robots coopératifs (R1, R2, R3)
    for (int i = 0; i < NB_ROBOTS; i++) {
        const RobotCollecte *rob = &sim->robots[i];
        bool est_sel = (sim->mode == MODE_MANUEL && sim->robot_actif_manuel == i);

        DrawRectangleRounded((Rectangle){pad_x, cur_y, inner_w, 42.0f}, 0.18f, 6,
                             est_sel ? (Color){38, 52, 66, 255} : (Color){30, 38, 47, 255});
        if (est_sel) {
            DrawRectangleRoundedLines((Rectangle){pad_x, cur_y, inner_w, 42.0f}, 0.18f, 6, COULEURS_ROBOTS[i]);
        }

        DrawCircle((int)(pad_x + 12.0f), (int)(cur_y + 13.0f), 6.0f, COULEURS_ROBOTS[i]);
        int pct_r = (rob->batterie * 100) / BATTERIE_MAX_ROBOT;
        ecrire_texte(TextFormat("%s  |  Benne: %d/3", rob->statut, rob->charge), pad_x + 24.0f, cur_y + 5.0f, 14.0f, WHITE);

        Color col_b = (rob->batterie > 22) ? COULEURS_ROBOTS[i] : (Color){231, 76, 60, 255};
        dessiner_barre_progression(pad_x + 24.0f, cur_y + 24.0f, inner_w - 75.0f, 9.0f, rob->batterie, BATTERIE_MAX_ROBOT, col_b);
        ecrire_texte(TextFormat("%d%%", pct_r), pad_x + inner_w - 42.0f, cur_y + 21.0f, 13.5f, (Color){200, 210, 220, 255});

        cur_y += 47.0f;
    }

    DrawRectangleRounded((Rectangle){pad_x, cur_y, inner_w, 30.0f}, 0.2f, 6, (Color){40, 48, 58, 255});
    ecrire_texte(TextFormat("Technicien : %s", sim->statut_tech), pad_x + 10.0f, cur_y + 7.0f, 14.5f, (Color){245, 176, 65, 255});
    cur_y += 37.0f;

    DrawLine((int)pad_x, (int)cur_y, (int)(pad_x + inner_w), (int)cur_y, (Color){65, 80, 95, 255});
    cur_y += 8.0f;
    ecrire_texte("STATISTIQUES DECHETS (Detectes / Tries)", pad_x, cur_y, 14.0f, (Color){165, 180, 195, 255});
    cur_y += 19.0f;

    dessiner_dechet_sur_carte(pad_x - 3.0f, cur_y - 4.0f, 22.0f, DECHET_PLASTIQUE, 0.0f);
    ecrire_texte(TextFormat("Plastique : %d / %d", sim->stats.detectes[DECHET_PLASTIQUE], sim->stats.recycles[DECHET_PLASTIQUE]),
                 pad_x + 24.0f, cur_y, 15.0f, WHITE);
    cur_y += 21.0f;

    dessiner_dechet_sur_carte(pad_x - 3.0f, cur_y - 4.0f, 22.0f, DECHET_METAL, 0.0f);
    ecrire_texte(TextFormat("Metal     : %d / %d", sim->stats.detectes[DECHET_METAL], sim->stats.recycles[DECHET_METAL]),
                 pad_x + 24.0f, cur_y, 15.0f, WHITE);
    cur_y += 21.0f;

    dessiner_dechet_sur_carte(pad_x - 3.0f, cur_y - 4.0f, 22.0f, DECHET_VERRE, 0.0f);
    ecrire_texte(TextFormat("Verre     : %d / %d", sim->stats.detectes[DECHET_VERRE], sim->stats.recycles[DECHET_VERRE]),
                 pad_x + 24.0f, cur_y, 15.0f, WHITE);
    cur_y += 24.0f;

    DrawLine((int)pad_x, (int)cur_y, (int)(pad_x + inner_w), (int)cur_y, (Color){65, 80, 95, 255});
    cur_y += 8.0f;
    ecrire_texte("LEGENDE CARTE", pad_x, cur_y, 14.0f, (Color){165, 180, 195, 255});
    cur_y += 19.0f;

    dessiner_centre_tri(pad_x, cur_y - 2.0f, 22.0f, temps);
    ecrire_texte("Centre de tri", pad_x + 28.0f, cur_y + 1.0f, 14.5f, (Color){145, 205, 250, 255});

    dessiner_station_recharge(pad_x + 190.0f, cur_y - 2.0f, 22.0f, temps);
    ecrire_texte("Borne recharge", pad_x + 218.0f, cur_y + 1.0f, 14.5f, (Color){225, 185, 255, 255});
    cur_y += 25.0f;

    dessiner_poste_technicien(pad_x, cur_y - 2.0f, 22.0f);
    ecrire_texte("Atelier technicien", pad_x + 28.0f, cur_y + 1.0f, 14.5f, (Color){248, 175, 85, 255});

    DrawRectangleRounded((Rectangle){pad_x + 192.0f, cur_y, 18.0f, 18.0f}, 0.2f, 4, (Color){108, 98, 92, 255});
    ecrire_texte("Falaises", pad_x + 218.0f, cur_y + 1.0f, 14.5f, (Color){195, 188, 182, 255});
    cur_y += 24.0f;

    DrawRectangleRounded((Rectangle){pad_x + 2.0f, cur_y, 18.0f, 18.0f}, 0.2f, 4, (Color){56, 142, 66, 255});
    ecrire_texte("Foret", pad_x + 28.0f, cur_y + 1.0f, 14.5f, (Color){145, 215, 155, 255});

    DrawRectangleRounded((Rectangle){pad_x + 192.0f, cur_y, 18.0f, 18.0f}, 0.2f, 4, (Color){48, 146, 212, 255});
    ecrire_texte("Plan d'eau", pad_x + 218.0f, cur_y + 1.0f, 14.5f, (Color){135, 205, 245, 255});
    cur_y += 25.0f;

    DrawLine((int)pad_x, (int)cur_y, (int)(pad_x + inner_w), (int)cur_y, (Color){65, 80, 95, 255});
    cur_y += 8.0f;
    ecrire_texte("COMMANDES", pad_x, cur_y, 14.0f, (Color){165, 180, 195, 255});
    cur_y += 19.0f;

    DrawRectangleRounded((Rectangle){pad_x, cur_y, 44.0f, 22.0f}, 0.25f, 4, (Color){36, 72, 52, 255});
    ecrire_texte("M", pad_x + 15.0f, cur_y + 3.0f, 14.5f, (Color){115, 240, 160, 255});
    ecrire_texte("Auto / Manuel", pad_x + 52.0f, cur_y + 3.0f, 14.5f, WHITE);

    DrawRectangleRounded((Rectangle){pad_x + 190.0f, cur_y, 52.0f, 22.0f}, 0.25f, 4, (Color){58, 52, 34, 255});
    ecrire_texte("TAB", pad_x + 199.0f, cur_y + 3.0f, 14.5f, (Color){250, 215, 100, 255});
    ecrire_texte("Changer robot", pad_x + 250.0f, cur_y + 3.0f, 14.5f, WHITE);
    cur_y += 26.0f;

    DrawRectangleRounded((Rectangle){pad_x, cur_y, 72.0f, 22.0f}, 0.25f, 4, (Color){34, 52, 66, 255});
    ecrire_texte("Z Q S D", pad_x + 10.0f, cur_y + 3.0f, 14.5f, (Color){115, 225, 245, 255});
    ecrire_texte("Drone", pad_x + 80.0f, cur_y + 3.0f, 14.5f, WHITE);

    DrawRectangleRounded((Rectangle){pad_x + 190.0f, cur_y, 68.0f, 22.0f}, 0.25f, 4, (Color){62, 54, 32, 255});
    ecrire_texte("I J K L", pad_x + 201.0f, cur_y + 3.0f, 14.5f, (Color){250, 215, 100, 255});
    ecrire_texte("Robot actif", pad_x + 266.0f, cur_y + 3.0f, 14.5f, WHITE);
    cur_y += 26.0f;

    DrawRectangleRounded((Rectangle){pad_x, cur_y, 34.0f, 22.0f}, 0.25f, 4, (Color){36, 62, 46, 255});
    ecrire_texte("N", pad_x + 11.0f, cur_y + 3.0f, 14.5f, (Color){110, 230, 145, 255});
    ecrire_texte("Nouvelle carte", pad_x + 42.0f, cur_y + 3.0f, 14.5f, WHITE);

    DrawRectangleRounded((Rectangle){pad_x + 190.0f, cur_y, 78.0f, 22.0f}, 0.25f, 4, (Color){68, 36, 40, 255});
    ecrire_texte("X / Echap", pad_x + 196.0f, cur_y + 3.0f, 14.5f, (Color){245, 130, 130, 255});
    ecrire_texte("Quitter", pad_x + 276.0f, cur_y + 3.0f, 14.5f, WHITE);

    EndDrawing();
}
