/*
 * Test du quadtree : il doit trouver exactement les memes resultats que
 * la force brute (qui regarde tous les objets, donc ne peut pas se tromper).
 */
#include <stdio.h>
#include <stdlib.h>
#include "monde.h"
#include "force_brute.h"
#include "quadtree.h"

static int nb_erreurs = 0;

static int comparer_entiers(const void* a, const void* b) {
    return *(const int*) a - *(const int*) b;
}

/* Verifie que deux listes contiennent les memes objets (dans n'importe quel ordre) */
static void verifier_listes(const char* nom, int* attendu, int nb_attendu, int* obtenu, int nb_obtenu) {
    int pareil = (nb_attendu == nb_obtenu);
    if (pareil && nb_attendu > 0) {
        qsort(attendu, nb_attendu, sizeof(int), comparer_entiers);
        qsort(obtenu, nb_obtenu, sizeof(int), comparer_entiers);
        for (int i = 0; i < nb_attendu; i++) {
            if (*(attendu + i) != *(obtenu + i)) pareil = 0;
        }
    }
    if (!pareil) {
        printf("  ERREUR %s : %d trouves au lieu de %d\n", nom, nb_obtenu, nb_attendu);
        nb_erreurs++;
    }
}

static void tester(Monde* monde) {
    Quadtree* qt = quadtree_construire(monde);
    if (qt == NULL) {
        printf("  ERREUR construction du quadtree impossible\n");
        nb_erreurs++;
        return;
    }
    int nb1 = 0, nb2 = 0;

    /* collisions : on compare juste le nombre de paires */
    Paire* p1 = fb_collisions(monde, &nb1);
    Paire* p2 = quadtree_collisions(qt, monde, &nb2);
    if (nb1 != nb2) {
        printf("  ERREUR collisions : %d trouvees au lieu de %d\n", nb2, nb1);
        nb_erreurs++;
    }
    free(p1);
    free(p2);

    for (int q = 0; q < 20; q++) {
        /* requetes centrees sur un objet au hasard */
        Point c = (monde->objets + rand() % monde->nb_objets)->position;
        float t = (float) (rand() % 30);

        Point min = { c.x - t, c.y - t, c.z - t };
        Point max = { c.x + t, c.y + t, c.z + t };
        int* r1 = fb_objets_dans_boite(monde, min, max, &nb1);
        int* r2 = quadtree_objets_dans_boite(qt, monde, min, max, &nb2);
        verifier_listes("boite", r1, nb1, r2, nb2);
        free(r1);
        free(r2);

        r1 = fb_objets_dans_cercle(monde, c, t, &nb1);
        r2 = quadtree_objets_dans_cercle(qt, monde, c, t, &nb2);
        verifier_listes("cercle", r1, nb1, r2, nb2);
        free(r1);
        free(r2);

        /* k plus proches : a distance egale l'ordre peut changer, on compare les distances */
        int k = 1 + rand() % 10;
        r1 = fb_k_plus_proches(monde, c, k);
        r2 = quadtree_k_plus_proches(qt, monde, c, k);
        for (int i = 0; i < k; i++) {
            float d1 = distance_carre((monde->objets + *(r1 + i))->position, c);
            float d2 = distance_carre((monde->objets + *(r2 + i))->position, c);
            if (d1 != d2) {
                printf("  ERREUR k plus proches (k = %d)\n", k);
                nb_erreurs++;
                break;
            }
        }
        free(r1);
        free(r2);
    }

    liberer_quadtree(qt);
}

/* Rayons au hasard entre 0.5 et 10 */
static void tailles_variables(Monde* monde) {
    for (int i = 0; i < monde->nb_objets; i++) {
        (monde->objets + i)->rayon = 0.5f + (float) (rand() % 95) / 10;
    }
}

int main(void) {
    srand(1);

    printf("2D uniforme, 2000 objets\n");
    Monde monde = creer_monde_uniforme(2000, 250, 1, 0);
    tester(&monde);

    printf("2D uniforme, objets bouges 5 fois\n");
    for (int f = 0; f < 5; f++) {
        deplacer_objets(&monde, 1);
        tester(&monde);
    }
    liberer_monde(&monde);

    printf("2D amas, 2000 objets\n");
    monde = creer_monde_amas(2000, 250, 1, 10, 0);
    tester(&monde);
    liberer_monde(&monde);

    printf("2D tailles variables, 2000 objets\n");
    monde = creer_monde_uniforme(2000, 250, 1, 0);
    tailles_variables(&monde);
    tester(&monde);
    liberer_monde(&monde);

    printf("2D amas, tailles variables, 2000 objets\n");
    monde = creer_monde_amas(2000, 250, 1, 10, 0);
    tailles_variables(&monde);
    tester(&monde);
    liberer_monde(&monde);

    printf("100 objets au meme endroit\n");
    monde = creer_monde_uniforme(100, 100, 1, 0);
    for (int i = 0; i < monde.nb_objets; i++) {
        (monde.objets + i)->position.x = 50;
        (monde.objets + i)->position.y = 50;
    }
    tester(&monde);
    liberer_monde(&monde);

    if (nb_erreurs == 0) {
        printf("\nOK : le quadtree trouve les memes resultats que la force brute\n");
    } else {
        printf("\n%d erreurs\n", nb_erreurs);
    }
    return nb_erreurs == 0 ? 0 : 1;
}
