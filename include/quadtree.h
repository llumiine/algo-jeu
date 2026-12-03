#ifndef QUADTREE_H
#define QUADTREE_H

#include "monde.h"
#include <stddef.h>

typedef struct Quadtree {
    float min_x;
    float min_y;
    float max_x;
    float max_y;

    int* indices;
    int nb_objets;
    int capacite;
    float rayon_max; /* plus grand rayon insere dans la racine */

    struct Quadtree* enfants[4];
} Quadtree;

Quadtree* creer_noeud(float min_x, float min_y, float max_x, float max_y); //reçoit quatres limites, renvoie un Quadtree* (pointeur vers le noeud créé)

void liberer_quadtree(Quadtree* noeud);

int inserer_objet(Quadtree* noeud, Monde* monde, int indice);

Quadtree* quadtree_construire(Monde* monde);

size_t quadtree_memoire(const Quadtree* noeud);

Paire* quadtree_collisions(Quadtree* racine, Monde* monde, int* nb);
int* quadtree_objets_dans_boite(Quadtree* racine, Monde* monde, Point min, Point max, int* nb);
int* quadtree_objets_dans_cercle(Quadtree* racine, Monde* monde, Point centre, float rayon, int* nb);
int* quadtree_k_plus_proches(Quadtree* racine, Monde* monde, Point p, int k);

#endif