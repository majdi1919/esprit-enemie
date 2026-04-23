#include "header.h"
int main()
{
    Jeu jeu;
    memset(&jeu, 0, sizeof(Jeu));

    if (!initialiserSDL(&jeu, "Jeu SDL2 1 Joueur")) {
        fprintf(stderr, "Echec initialisation SDL. Arret.\n");
        return EXIT_FAILURE;
    }
    initialiserJoueur1(&jeu);

    afficherStats(&jeu.joueur1);
    Uint32 temps_debut;

    while (jeu.en_cours)
    {
        temps_debut = SDL_GetTicks();

        gererEvenements(&jeu);
        const Uint8 *clavier = SDL_GetKeyboardState(NULL);
        gererEntreesJoueur1(&jeu, clavier);
        appliquerPhysique(&jeu.joueur1);
        Uint32 maintenant = SDL_GetTicks();
        animerJoueur(&jeu.joueur1, maintenant);
        if (!estVivant(&jeu.joueur1))
        {
            afficherTout(&jeu);
            printf("\n=== Game Over ===\n");
            afficherStats(&jeu.joueur1);
            jeu.en_cours = 0;
            continue;
        }
        afficherTout(&jeu);
        Uint32 duree = SDL_GetTicks() - temps_debut;
        if (duree < (1000 / 60))
            SDL_Delay((1000 / 60) - duree);
    }
    detruireSDL(&jeu);

    return EXIT_SUCCESS;
}
