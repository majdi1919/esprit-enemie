#include "header.h"

#define ETAT_IDLE    0
#define ETAT_MARCHE  1
#define ETAT_COURSE  2
#define ETAT_SAUT    3
#define ETAT_TIR     4
#define ETAT_ATTAQUE 5
#define ETAT_MORT    6


#define SCREEN_WIDTH     800
#define SCREEN_HEIGHT    600
#define FPS              60
#define FRAME_DELAY      (1000 / FPS)

#define JOUEUR_LARGEUR   96
#define JOUEUR_HAUTEUR   96
#define VITESSE_MARCHE   3
#define VITESSE_COURSE   6
#define FORCE_SAUT      -15
#define GRAVITE          0.5f
#define SOL_Y           (SCREEN_HEIGHT - JOUEUR_HAUTEUR - 50)

#define SPRITE_TOTAL_W      1536
#define SPRITE_TOTAL_H      1536
#define SPRITE_COLS         6
#define SPRITE_ROWS         6
#define SPRITE_FRAME_W      256
#define SPRITE_FRAME_H      256
#define SPRITE_ROW_SAUT       (0 * SPRITE_FRAME_H)
#define SPRITE_ROW_IDLE       (1 * SPRITE_FRAME_H)
#define SPRITE_ROW_MORT       (1 * SPRITE_FRAME_H)
#define SPRITE_ROW_MARCHE     (2 * SPRITE_FRAME_H)
#define SPRITE_ROW_COURSE     (3 * SPRITE_FRAME_H)
#define SPRITE_ROW_TIR        (4 * SPRITE_FRAME_H)
#define SPRITE_ROW_ATTAQUE    (5 * SPRITE_FRAME_H)

#define SPRITE_COL_IDLE_START  0
#define SPRITE_COL_COUP_RECUS  2
#define SPRITE_COL_MORT_START  3

#define VIES_MAX         3
#define SCORE_ATTAQUE    10




int initialiserSDL(Jeu *jeu, const char *titre)
{
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "SDL_Init : %s\n", SDL_GetError());
        return 0;
    }
    if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) {
        fprintf(stderr, "IMG_Init : %s\n", IMG_GetError());
        return 0;
    }
    if (TTF_Init() != 0) {
        fprintf(stderr, "TTF_Init : %s\n", TTF_GetError());
        return 0;
    }

    jeu->fenetre = SDL_CreateWindow(titre,
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_SHOWN);
    if (!jeu->fenetre) {
        fprintf(stderr, "SDL_CreateWindow : %s\n", SDL_GetError());
        return 0;
    }

    jeu->renderer = SDL_CreateRenderer(jeu->fenetre, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!jeu->renderer) {
        fprintf(stderr, "SDL_CreateRenderer : %s\n", SDL_GetError());
        return 0;
    }

    jeu->police = TTF_OpenFont(
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", 20);
    if (!jeu->police)
        fprintf(stderr, "TTF_OpenFont : %s\n", TTF_GetError());

    jeu->fond_texture = NULL;
    SDL_Surface *fond = IMG_Load("assets/fond.png");
    if (fond) {
        jeu->fond_texture = SDL_CreateTextureFromSurface(jeu->renderer, fond);
        SDL_FreeSurface(fond);
        printf("[SDL] Fond chargé.\n");
    } else {
        printf("[SDL] Fond de secours activé.\n");
    }

    jeu->en_cours = 1;
    printf("[SDL] Fenêtre %dx%d créée.\n", SCREEN_WIDTH, SCREEN_HEIGHT);
    return 1;
}

void detruireSDL(Jeu *jeu)
{
    if (jeu->joueur1.texture)          SDL_DestroyTexture(jeu->joueur1.texture);
    if (jeu->joueur1.texture_immobile) SDL_DestroyTexture(jeu->joueur1.texture_immobile);
    if (jeu->fond_texture)            SDL_DestroyTexture(jeu->fond_texture);
    if (jeu->police)                  TTF_CloseFont(jeu->police);
    if (jeu->renderer)                SDL_DestroyRenderer(jeu->renderer);
    if (jeu->fenetre)                 SDL_DestroyWindow(jeu->fenetre);
    TTF_Quit(); IMG_Quit(); SDL_Quit();
    printf("[SDL] Ressources libérées.\n");
}

void initJoueurBase(Joueur *j, int id, float x,
                             const char *nom,
                             const char *chemin_sprite,
                             const char *chemin_immobile,
                             SDL_Renderer *renderer)
{
    memset(j, 0, sizeof(Joueur));

    j->id           = id;
    j->vies         = VIES_MAX;
    j->score        = 0;
    j->est_vivant   = 1;
    j->x            = x;
    j->y            = (float)SOL_Y;
    j->sur_sol      = 1;
    j->etat         = ETAT_IDLE;
    j->direction    = (id == 1) ? 1 : -1;
    j->duree_action = 500;
    j->en_touche    = 0;
    j->temps_touche = 0;
    j->duree_touche = 400;

    strncpy(j->nom, nom, 31);

    j->dst_rect.x = (int)x;
    j->dst_rect.y = SOL_Y;
    j->dst_rect.w = JOUEUR_LARGEUR;
    j->dst_rect.h = JOUEUR_HAUTEUR;

    j->frame_col_start    = SPRITE_COL_IDLE_START;
    j->frame_courant      = 0;
    j->frame_max          = 3;
    j->delai_anim         = 400;
    j->dernier_temps_anim = 0;

    j->src_rect.x = 0;
    j->src_rect.y = SPRITE_ROW_IDLE;
    j->src_rect.w = SPRITE_FRAME_W;
    j->src_rect.h = SPRITE_FRAME_H;

    SDL_Surface *surf = IMG_Load(chemin_sprite);
    if (surf) {
        if (surf->w != SPRITE_TOTAL_W || surf->h != SPRITE_TOTAL_H)
            fprintf(stderr, "[J%d] Taille %dx%d (attendu %dx%d)\n",
                    id, surf->w, surf->h, SPRITE_TOTAL_W, SPRITE_TOTAL_H);
        j->texture = SDL_CreateTextureFromSurface(renderer, surf);
        SDL_FreeSurface(surf);
        printf("[J%d] Spritesheet '%s' chargé.\n", id, chemin_sprite);
    } else {
        j->texture = NULL;
        fprintf(stderr, "[J%d] '%s' introuvable : %s\n",
                id, chemin_sprite, IMG_GetError());
    }

    SDL_Surface *imm = IMG_Load(chemin_immobile);
    if (imm) {
        j->texture_immobile = SDL_CreateTextureFromSurface(renderer, imm);
        SDL_FreeSurface(imm);
        printf("[J%d] Immobile '%s' chargé.\n", id, chemin_immobile);
    } else {
        j->texture_immobile = NULL;
        fprintf(stderr, "[J%d] '%s' introuvable : %s\n",
                id, chemin_immobile, IMG_GetError());
    }

    printf("[J%d] %s — vies=%d score=%d\n", id, nom, j->vies, j->score);
}

int initialiserJoueur1(Jeu *jeu)
{
    initJoueurBase(&jeu->joueur1, 1, 100.0f,
                    "Joueur1",
                    "assets/joueur1.png",
                    "assets/immobile.png",
                    jeu->renderer);
    return 1;
}


void afficherFond(Jeu *jeu)
{
    if (jeu->fond_texture) {
        SDL_RenderCopy(jeu->renderer, jeu->fond_texture, NULL, NULL);
    } else {
        SDL_SetRenderDrawColor(jeu->renderer, 20, 20, 40, 255);
        SDL_RenderClear(jeu->renderer);
        SDL_SetRenderDrawColor(jeu->renderer, 45, 60, 35, 255);
        SDL_Rect sol = {0, SOL_Y + JOUEUR_HAUTEUR, SCREEN_WIDTH, 60};
        SDL_RenderFillRect(jeu->renderer, &sol);
        SDL_SetRenderDrawColor(jeu->renderer, 70, 100, 50, 255);
        SDL_Rect bord = {0, SOL_Y + JOUEUR_HAUTEUR, SCREEN_WIDTH, 4};
        SDL_RenderFillRect(jeu->renderer, &bord);
    }
}

void afficherJoueur(Jeu *jeu, Joueur *j)
{
    j->dst_rect.x = (int)j->x;
    j->dst_rect.y = (int)j->y;

    SDL_RendererFlip flip = (j->direction == -1)
                            ? SDL_FLIP_HORIZONTAL
                            : SDL_FLIP_NONE;

    if (j->etat == ETAT_MORT) {
        if (j->texture) {
            SDL_RenderCopyEx(jeu->renderer, j->texture,
                             &j->src_rect, &j->dst_rect, 0.0, NULL, flip);
        }
        return;
    }

    if (!j->est_vivant) return;

    if (j->en_touche && j->texture) {
        SDL_Rect touche_src = {
            SPRITE_COL_COUP_RECUS * SPRITE_FRAME_W,
            1 * SPRITE_FRAME_H,
            SPRITE_FRAME_W, SPRITE_FRAME_H
        };
        SDL_RenderCopyEx(jeu->renderer, j->texture,
                         &touche_src, &j->dst_rect, 0.0, NULL, flip);
        return;
    }


    if (j->etat == ETAT_IDLE) {
        if (j->texture_immobile) {
            SDL_RenderCopyEx(jeu->renderer, j->texture_immobile,
                             NULL, &j->dst_rect, 0.0, NULL, flip);
        } else if (j->texture) {
            SDL_Rect idle_src = {
                SPRITE_COL_IDLE_START * SPRITE_FRAME_W,
                SPRITE_ROW_IDLE,
                SPRITE_FRAME_W, SPRITE_FRAME_H
            };
            SDL_RenderCopyEx(jeu->renderer, j->texture,
                             &idle_src, &j->dst_rect, 0.0, NULL, flip);
        }
        return;
    }


    if (j->texture) {
        SDL_RenderCopyEx(jeu->renderer, j->texture,
                         &j->src_rect, &j->dst_rect, 0.0, NULL, flip);
    } else {
        SDL_SetRenderDrawColor(jeu->renderer,
            (j->id == 1) ? 60 : 200,
            (j->id == 1) ? 120 : 60,
            (j->id == 1) ? 220 : 60, 255);
        SDL_RenderFillRect(jeu->renderer, &j->dst_rect);
    }
}

void afficherHUD(Jeu *jeu, Joueur *j, int x_hud, int y_hud)
{
    SDL_Color blanc = {255, 255, 255, 255};

    if (jeu->police) {
        char buf[64];

        snprintf(buf, sizeof(buf), "%s", j->nom);
        SDL_Surface *s = TTF_RenderText_Solid(jeu->police, buf, blanc);
        if (s) {
            SDL_Texture *t = SDL_CreateTextureFromSurface(jeu->renderer, s);
            SDL_Rect r = {x_hud, y_hud, s->w, s->h};
            SDL_RenderCopy(jeu->renderer, t, NULL, &r);
            SDL_DestroyTexture(t); SDL_FreeSurface(s);
        }

        snprintf(buf, sizeof(buf), "Score: %d", j->score);
        s = TTF_RenderText_Solid(jeu->police, buf, blanc);
        if (s) {
            SDL_Texture *t = SDL_CreateTextureFromSurface(jeu->renderer, s);
            SDL_Rect r = {x_hud, y_hud + 28, s->w, s->h};
            SDL_RenderCopy(jeu->renderer, t, NULL, &r);
            SDL_DestroyTexture(t); SDL_FreeSurface(s);
        }
    }

    for (int i = 0; i < VIES_MAX; i++) {
        SDL_Rect c = {x_hud + i * 26, y_hud + 58, 20, 20};
        if (i < j->vies) {
            SDL_SetRenderDrawColor(jeu->renderer, 220, 50, 50, 255);
            SDL_RenderFillRect(jeu->renderer, &c);
        } else {
            SDL_SetRenderDrawColor(jeu->renderer, 80, 80, 80, 255);
            SDL_RenderDrawRect(jeu->renderer, &c);
        }
    }
}

void afficherTout(Jeu *jeu)
{
    SDL_RenderClear(jeu->renderer);
    afficherFond(jeu);
    afficherJoueur(jeu, &jeu->joueur1);
    afficherHUD(jeu, &jeu->joueur1, 10, 10);
    SDL_RenderPresent(jeu->renderer);
}


void ajouterScore(Joueur *j, int points)
{
    if (!j->est_vivant) return;
    j->score += points;
    printf("[%s] +%d → total : %d\n", j->nom, points, j->score);
}

void perdreVie(Joueur *j)
{
    if (!j->est_vivant) return;

    j->en_touche    = 1;
    j->temps_touche = SDL_GetTicks();

    j->vies--;
    printf("[%s] Vie perdue — reste %d vie(s)\n", j->nom, j->vies);

    if (j->vies <= 0) {
        j->vies       = 0;
        j->est_vivant = 0;
        j->en_touche  = 0;
        j->temps_mort = SDL_GetTicks();
        j->anim_mort_finie = 0;
        changerEtat(j, ETAT_MORT);
        printf("[%s] GAME OVER !\n", j->nom);
    }
}

void reinitialiserStats(Joueur *j)
{
    j->vies       = VIES_MAX;
    j->score      = 0;
    j->est_vivant = 1;
    j->en_touche  = 0;
    changerEtat(j, ETAT_IDLE);
    printf("[%s] Stats réinitialisées.\n", j->nom);
}

int estVivant(Joueur *j)
{
    if (!j->est_vivant && !j->anim_mort_finie) return 1;
    return j->est_vivant;
}

void afficherStats(Joueur *j)
{
    printf("[%s] vies=%d  score=%d  vivant=%d  etat=%d\n",
           j->nom, j->vies, j->score, j->est_vivant, j->etat);
}



void changerEtat(Joueur *j, int nouvel_etat)
{
    if (j->etat == nouvel_etat) return;

    j->etat          = nouvel_etat;
    j->frame_courant = 0;

    switch (nouvel_etat) {

        case ETAT_IDLE:
            j->src_rect.y      = SPRITE_ROW_IDLE;
            j->frame_col_start = SPRITE_COL_IDLE_START;
            j->frame_max       = 3;
            j->delai_anim      = 400;
            break;

        case ETAT_MARCHE:
            j->src_rect.y      = SPRITE_ROW_MARCHE;
            j->frame_col_start = 0;
            j->frame_max       = 6;
            j->delai_anim      = 130;
            break;

        case ETAT_COURSE:
            j->src_rect.y      = SPRITE_ROW_COURSE;
            j->frame_col_start = 0;
            j->frame_max       = 6;
            j->delai_anim      = 80;
            break;

        case ETAT_SAUT:
            j->src_rect.y      = SPRITE_ROW_SAUT;
            j->frame_col_start = 0;
            j->frame_max       = 6;
            j->delai_anim      = 110;
            break;

        case ETAT_TIR:

            j->src_rect.y      = SPRITE_ROW_TIR;
            j->frame_col_start = 0;
            j->frame_max       = 6;
            j->delai_anim      = 80;
            break;

        case ETAT_ATTAQUE:

            j->src_rect.y      = SPRITE_ROW_ATTAQUE;
            j->frame_col_start = 0;
            j->frame_max       = 6;
            j->delai_anim      = 80;
            break;

        case ETAT_MORT:
            j->src_rect.y         = SPRITE_ROW_MORT;
            j->frame_col_start    = SPRITE_COL_MORT_START;
            j->frame_courant      = 0;
            j->frame_max          = 3;
            j->delai_anim         = 350;
            j->dernier_temps_anim = 0;
            j->src_rect.x         = SPRITE_COL_MORT_START * SPRITE_FRAME_W;
            break;
    }


    if (nouvel_etat != ETAT_MORT) {
        j->src_rect.x = j->frame_col_start * SPRITE_FRAME_W;
    }
    j->src_rect.w = SPRITE_FRAME_W;
    j->src_rect.h = SPRITE_FRAME_H;
}

void animerJoueur(Joueur *j, Uint32 temps)
{

    if (j->en_touche &&
        temps - j->temps_touche >= (Uint32)j->duree_touche)
    {
        j->en_touche = 0;
    }


    if (j->etat == ETAT_MORT) {

        if (j->dernier_temps_anim == 0) {
            j->frame_courant      = 0;
            j->src_rect.x         = SPRITE_COL_MORT_START * SPRITE_FRAME_W;
            j->dernier_temps_anim = temps;
        }

        if (!j->anim_mort_finie &&
            temps - j->dernier_temps_anim >= (Uint32)j->delai_anim)
        {
            if (j->frame_courant < j->frame_max - 1) {
                j->frame_courant++;
                j->src_rect.x = (j->frame_col_start + j->frame_courant)
                                 * SPRITE_FRAME_W;
                j->dernier_temps_anim = temps;
            } else {

                j->dernier_temps_anim = temps;
                j->delai_anim = 1500;
                j->anim_mort_finie = 1;
            }
        }
        return;
    }
    if (j->etat == ETAT_IDLE) return;

    if (temps - j->dernier_temps_anim >= (Uint32)j->delai_anim) {
        j->frame_courant = (j->frame_courant + 1) % j->frame_max;
        j->src_rect.x    = (j->frame_col_start + j->frame_courant)
                           * SPRITE_FRAME_W;
        j->dernier_temps_anim = temps;
    }

    if (j->en_action &&
        temps - j->temps_action >= (Uint32)j->duree_action)
    {
        j->en_action = 0;
        changerEtat(j, j->sur_sol ? ETAT_IDLE : ETAT_SAUT);
    }
}


void marcherJoueur(Joueur *j, int direction)
{
    if (!j->est_vivant || j->en_action || j->en_touche) return;
    j->direction = direction;
    j->vitesse_x = direction * VITESSE_MARCHE;
    if (j->sur_sol) changerEtat(j, ETAT_MARCHE);
}

void courirJoueur(Joueur *j, int direction)
{
    if (!j->est_vivant || j->en_action || j->en_touche) return;
    j->direction = direction;
    j->vitesse_x = direction * VITESSE_COURSE;
    if (j->sur_sol) changerEtat(j, ETAT_COURSE);
}

void sauterJoueur(Joueur *j)
{
    if (!j->est_vivant || !j->sur_sol || j->en_action || j->en_touche) return;
    j->vitesse_y = FORCE_SAUT;
    j->sur_sol   = 0;
    changerEtat(j, ETAT_SAUT);
}

void tirerJoueur(Joueur *j, Joueur *cible)
{
    if (!j->est_vivant || j->en_action) return;
    j->en_action    = 1;
    j->temps_action = SDL_GetTicks();
    changerEtat(j, ETAT_TIR);
    (void)cible;
}

void attaquerJoueur(Joueur *j, Joueur *cible)
{
    if (!j->est_vivant || j->en_action) return;
    j->en_action    = 1;
    j->temps_action = SDL_GetTicks();
    changerEtat(j, ETAT_ATTAQUE);
    (void)cible;
}

void appliquerPhysique(Joueur *j)
{
    if (!j->est_vivant) return;

    j->vitesse_y += GRAVITE;
    j->x += j->vitesse_x;
    j->y += j->vitesse_y;

    if (j->sur_sol) {
        j->vitesse_x *= 0.75f;
        if (j->vitesse_x > -0.5f && j->vitesse_x < 0.5f) {
            j->vitesse_x = 0.0f;
            if (j->etat == ETAT_MARCHE || j->etat == ETAT_COURSE)
                changerEtat(j, ETAT_IDLE);
        }
    }

    gererCollisionSol(j);

    if (j->x < 0.0f) { j->x = 0.0f; j->vitesse_x = 0.0f; }
    if (j->x > (float)(SCREEN_WIDTH - JOUEUR_LARGEUR)) {
        j->x = (float)(SCREEN_WIDTH - JOUEUR_LARGEUR);
        j->vitesse_x = 0.0f;
    }
}

void gererCollisionSol(Joueur *j)
{
    if (j->y >= (float)SOL_Y) {
        j->y         = (float)SOL_Y;
        j->vitesse_y = 0.0f;
        if (!j->sur_sol) {
            j->sur_sol = 1;

            if (!j->en_action && !j->en_touche && j->etat != ETAT_MORT)
                changerEtat(j, ETAT_IDLE);
        }
    }
}


void gererEvenements(Jeu *jeu)
{
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) jeu->en_cours = 0;
        if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE)
            jeu->en_cours = 0;
    }
}

void gererEntreesJoueur1(Jeu *jeu, const Uint8 *k)
{
    Joueur *j = &jeu->joueur1;
    if (!j->est_vivant) return;

    int shift = k[SDL_SCANCODE_LSHIFT] || k[SDL_SCANCODE_RSHIFT];


    if (k[SDL_SCANCODE_D] || k[SDL_SCANCODE_RIGHT])
        shift ? courirJoueur(j, 1) : marcherJoueur(j, 1);

    else if (k[SDL_SCANCODE_A] || k[SDL_SCANCODE_LEFT])
        shift ? courirJoueur(j, -1) : marcherJoueur(j, -1);

    if (k[SDL_SCANCODE_W] || k[SDL_SCANCODE_UP]) sauterJoueur(j);
    if (k[SDL_SCANCODE_F]) tirerJoueur(j, NULL);
    if (k[SDL_SCANCODE_G]) attaquerJoueur(j, NULL);
}
