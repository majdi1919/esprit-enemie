#ifndef HEADER_H
#define HEADER_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>




typedef struct {

    float x, y;
    float vitesse_x, vitesse_y;
    int   sur_sol;


    int  vies;
    int  score;
    int  est_vivant;


    int etat;
    int        direction;


    SDL_Texture *texture;
    SDL_Texture *texture_immobile;


    SDL_Rect src_rect;
    SDL_Rect dst_rect;
    int      frame_courant;
    int      frame_max;
    int      frame_col_start;
    Uint32   dernier_temps_anim;
    int      delai_anim;


    int    en_action;
    Uint32 temps_action;
    int    duree_action;


    int    en_touche;
    Uint32 temps_touche;
    int    duree_touche;


    Uint32 temps_mort;
    int    anim_mort_finie;


    int  id;
    char nom[32];
} Joueur;


typedef struct {
    SDL_Window   *fenetre;
    SDL_Renderer *renderer;
    TTF_Font     *police;
    SDL_Texture  *fond_texture;
    Joueur        joueur1;
    int           en_cours;
} Jeu;

int  initialiserSDL(Jeu *jeu, const char *titre);
void detruireSDL(Jeu *jeu);
int  initialiserJoueur1(Jeu *jeu);


void afficherFond(Jeu *jeu);
void afficherJoueur(Jeu *jeu, Joueur *j);
void afficherHUD(Jeu *jeu, Joueur *j, int x_hud, int y_hud);
void afficherTout(Jeu *jeu);

void ajouterScore(Joueur *j, int points);
void perdreVie(Joueur *j);
void reinitialiserStats(Joueur *j);
int  estVivant(Joueur *j);
void afficherStats(Joueur *j);
void changerEtat(Joueur *j, int nouvel_etat);
void animerJoueur(Joueur *j, Uint32 temps);


void marcherJoueur(Joueur *j, int direction);
void courirJoueur(Joueur *j, int direction);
void sauterJoueur(Joueur *j);
void tirerJoueur(Joueur *j, Joueur *cible);
void attaquerJoueur(Joueur *j, Joueur *cible);
void appliquerPhysique(Joueur *j);
void gererCollisionSol(Joueur *j);

void gererEvenements(Jeu *jeu);
void gererEntreesJoueur1(Jeu *jeu, const Uint8 *clavier);

#endif
