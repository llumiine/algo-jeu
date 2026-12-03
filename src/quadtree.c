#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "quadtree.h"
#include <limits.h>
#include <stdint.h>

#define MAX_OBJETS_FEUILLE 4
#define PROFONDEUR_MAX 16

Quadtree* creer_noeud(float min_x, float min_y, float max_x, float max_y){
    Quadtree* noeud = malloc(sizeof(Quadtree));
    if (noeud == NULL) return NULL;
    *noeud = (Quadtree){0};
    noeud->min_x = min_x;
    noeud->min_y = min_y;
    noeud->max_x = max_x;
    noeud->max_y = max_y;
    return noeud;
}

void liberer_quadtree(Quadtree* noeud) {
    if (noeud == NULL) {
        return;
    }

    for (int i = 0; i < 4; i++) {
        liberer_quadtree(noeud->enfants[i]);
    }

    free(noeud->indices);
    free(noeud);
}

static int choisir_enfant(const Quadtree* noeud, Point position) {
    if (noeud == NULL) {
        return -1;
    }

    if (!(position.x >= noeud->min_x && position.x <= noeud->max_x &&
          position.y >= noeud->min_y && position.y <= noeud->max_y)) {
        return -1;
    }

    float milieu_x = noeud->min_x + (noeud->max_x - noeud->min_x) / 2;
    float milieu_y = noeud->min_y + (noeud->max_y - noeud->min_y) / 2;

    int numero = 0;

    if (position.x >= milieu_x) {
        numero = numero + 1;
    }

    if (position.y >= milieu_y) {
        numero = numero + 2;
    }

    return numero;
}

static void* agrandir_tableau(void* tableau, int* capacite, int initiale, size_t taille) {
    if (*capacite > INT_MAX / 2) return NULL;
    int nouvelle_capacite = *capacite == 0 ? initiale : *capacite * 2;
    if ((size_t) nouvelle_capacite > SIZE_MAX / taille) return NULL;
    void* nouveau = realloc(tableau, (size_t) nouvelle_capacite * taille);
    if (nouveau != NULL) *capacite = nouvelle_capacite;
    return nouveau;
}

static int ajouter_indice(Quadtree* noeud, int indice) {
    if (noeud == NULL || noeud->enfants[0] != NULL || indice < 0) {
        return 0;
    }

    if (noeud->nb_objets == noeud->capacite) {
        int* nouveau = agrandir_tableau(noeud->indices, &noeud->capacite, 4, sizeof(int));
        if (nouveau == NULL) return 0;
        noeud->indices = nouveau;
    }

    noeud->indices[noeud->nb_objets] = indice;
    noeud->nb_objets++;

    return 1;
}

static int diviser_noeud(Quadtree* noeud, Monde* monde) {
    float milieu_x = noeud->min_x + (noeud->max_x - noeud->min_x) / 2;
    float milieu_y = noeud->min_y + (noeud->max_y - noeud->min_y) / 2;
    Quadtree* enfants[4];
    enfants[0] = creer_noeud(noeud->min_x, noeud->min_y, milieu_x, milieu_y);
    enfants[1] = creer_noeud(milieu_x, noeud->min_y, noeud->max_x, milieu_y);
    enfants[2] = creer_noeud(noeud->min_x, milieu_y, milieu_x, noeud->max_y);
    enfants[3] = creer_noeud(milieu_x, milieu_y, noeud->max_x, noeud->max_y);
    int succes = 1;
    for (int i = 0; i < 4; i++) {
        if (enfants[i] == NULL) succes = 0;
    }
    for (int i = 0; i < noeud->nb_objets && succes; i++) {
        int indice = noeud->indices[i];
        if (indice < 0 || indice >= monde->nb_objets) {
            succes = 0;
            break;
        }
        Point position = monde->objets[indice].position;
        int enfant = choisir_enfant(noeud, position);
        if (enfant == -1 || !ajouter_indice(enfants[enfant], indice)) {
            succes = 0;
        }
    }
    if (!succes) {
        for (int i = 0; i < 4; i++) {
            liberer_quadtree(enfants[i]);
        }
        return 0;
    }
    free(noeud->indices);
    noeud->indices = NULL;
    noeud->nb_objets = 0;
    noeud->capacite = 0;
    for (int i = 0; i < 4; i++) {
        noeud->enfants[i] = enfants[i];
    }
    return 1;
}

static int inserer_rec(Quadtree* noeud, Monde* monde, int indice, int profondeur) {
    Point position = monde->objets[indice].position;
    int enfant = choisir_enfant(noeud, position);

    if (enfant == -1) {
        return 0;
    }

    if (noeud->enfants[0] == NULL) {
        float milieu_x = noeud->min_x + (noeud->max_x - noeud->min_x) / 2;
        float milieu_y = noeud->min_y + (noeud->max_y - noeud->min_y) / 2;

        int division_possible =
            milieu_x > noeud->min_x && milieu_x < noeud->max_x &&
            milieu_y > noeud->min_y && milieu_y < noeud->max_y;

        if (noeud->nb_objets < MAX_OBJETS_FEUILLE ||
            profondeur >= PROFONDEUR_MAX || !division_possible) {
            return ajouter_indice(noeud, indice);
        }

        if (!diviser_noeud(noeud, monde)) {
            return 0;
        }
    }

    return inserer_rec(noeud->enfants[enfant], monde, indice, profondeur + 1);
}

int inserer_objet(Quadtree* racine, Monde* monde, int indice) {
    if (racine == NULL || monde == NULL || monde->objets == NULL ||
        indice < 0 || indice >= monde->nb_objets ||
        !(monde->objets[indice].rayon >= 0)) {
        return 0;
    }

    if (!inserer_rec(racine, monde, indice, 0)) return 0;
    if (monde->objets[indice].rayon > racine->rayon_max) {
        racine->rayon_max = monde->objets[indice].rayon;
    }
    return 1;
}

Quadtree* quadtree_construire(Monde* monde) {
    if (monde == NULL || monde->profondeur != 0 ||
        monde->largeur <= 0 || monde->hauteur <= 0 ||
        monde->nb_objets < 0 ||
        (monde->nb_objets > 0 && monde->objets == NULL)) {
        return NULL;
    }

    float min_x = 0;
    float min_y = 0;
    float max_x = monde->largeur;
    float max_y = monde->hauteur;

    for (int i = 0; i < monde->nb_objets; i++) {
        Point position = monde->objets[i].position;

        if (position.x < min_x) min_x = position.x;
        if (position.y < min_y) min_y = position.y;
        if (position.x > max_x) max_x = position.x;
        if (position.y > max_y) max_y = position.y;
    }

    Quadtree* racine = creer_noeud(min_x, min_y, max_x, max_y);
    if (racine == NULL) {
        return NULL;
    }

    for (int i = 0; i < monde->nb_objets; i++) {
        if (!inserer_objet(racine, monde, i)) {
            liberer_quadtree(racine);
            return NULL;
        }
    }

    return racine;
}

size_t quadtree_memoire(const Quadtree* noeud) {
    if (noeud == NULL) {
        return 0;
    }

    size_t total = sizeof(Quadtree);
    total += (size_t) noeud->capacite * sizeof(int);

    for (int i = 0; i < 4; i++) {
        total += quadtree_memoire(noeud->enfants[i]);
    }

    return total;
}

typedef struct {
    void* elements;
    int nombre;
    int capacite;
    size_t taille_element;
} Resultats;

static void ajouter_resultat(Resultats* resultats, const void* element) {
    if (resultats->nombre == resultats->capacite) {
        void* nouveau = agrandir_tableau(resultats->elements, &resultats->capacite,
                                         16, resultats->taille_element);
        if (nouveau == NULL) {
            fprintf(stderr, "Quadtree : tableau de resultats trop grand ou allocation impossible\n");
            exit(EXIT_FAILURE);
        }
        resultats->elements = nouveau;
    }
    memcpy((char*) resultats->elements + (size_t) resultats->nombre * resultats->taille_element,
           element, resultats->taille_element);
    resultats->nombre++;
}

static float bloquer(float valeur, float min, float max) {
    if (valeur < min) return min;
    if (valeur > max) return max;
    return valeur;
}

/* Distance minimale au carre entre un point et la zone 2D d'un noeud. */
static float distance_zone(const Quadtree* noeud, Point p) {
    float dx = p.x - bloquer(p.x, noeud->min_x, noeud->max_x);
    float dy = p.y - bloquer(p.y, noeud->min_y, noeud->max_y);
    return dx * dx + dy * dy;
}

static void chercher_boite(const Quadtree* noeud, Monde* monde, Point min, Point max,
                           float rayon_max, Resultats* resultats) {
    if (noeud->max_x + rayon_max < min.x || noeud->min_x - rayon_max > max.x ||
        noeud->max_y + rayon_max < min.y || noeud->min_y - rayon_max > max.y) return;

    if (noeud->enfants[0] != NULL) {
        for (int i = 0; i < 4; i++) chercher_boite(noeud->enfants[i], monde, min, max, rayon_max, resultats);
        return;
    }

    for (int i = 0; i < noeud->nb_objets; i++) {
        Objet* objet = &monde->objets[noeud->indices[i]];
        Point proche = {
            bloquer(objet->position.x, min.x, max.x),
            bloquer(objet->position.y, min.y, max.y),
            bloquer(objet->position.z, min.z, max.z)
        };
        if (distance_carre(objet->position, proche) <= objet->rayon * objet->rayon) {
            ajouter_resultat(resultats, &objet->id);
        }
    }
}

int* quadtree_objets_dans_boite(Quadtree* racine, Monde* monde, Point min, Point max, int* nb) {
    Resultats resultats = {NULL, 0, 0, sizeof(int)};
    chercher_boite(racine, monde, min, max, racine->rayon_max, &resultats);
    *nb = resultats.nombre;
    return resultats.elements;
}

/* reference == -1 : requete cercle ; sinon, paires de collisions pour cet indice. */
static void chercher_cercle(const Quadtree* noeud, Monde* monde, Point centre, float rayon,
                            float rayon_max, int reference, Resultats* resultats) {
    float portee = rayon + rayon_max;
    if (distance_zone(noeud, centre) > portee * portee) return;

    if (noeud->enfants[0] != NULL) {
        for (int i = 0; i < 4; i++) {
            chercher_cercle(noeud->enfants[i], monde, centre, rayon, rayon_max, reference, resultats);
        }
        return;
    }

    for (int i = 0; i < noeud->nb_objets; i++) {
        int indice = noeud->indices[i];
        if (reference >= 0 && indice <= reference) continue;
        Objet* objet = &monde->objets[indice];
        float somme = rayon + objet->rayon;
        if (distance_carre(objet->position, centre) <= somme * somme) {
            if (reference >= 0) {
                Paire paire = {reference, indice};
                ajouter_resultat(resultats, &paire);
            } else {
                ajouter_resultat(resultats, &objet->id);
            }
        }
    }
}

int* quadtree_objets_dans_cercle(Quadtree* racine, Monde* monde, Point centre, float rayon, int* nb) {
    Resultats resultats = {NULL, 0, 0, sizeof(int)};
    chercher_cercle(racine, monde, centre, rayon, racine->rayon_max, -1, &resultats);
    *nb = resultats.nombre;
    return resultats.elements;
}

Paire* quadtree_collisions(Quadtree* racine, Monde* monde, int* nb) {
    Resultats resultats = {NULL, 0, 0, sizeof(Paire)};
    for (int i = 0; i < monde->nb_objets; i++) {
        Objet* objet = &monde->objets[i];
        chercher_cercle(racine, monde, objet->position, objet->rayon, racine->rayon_max, i, &resultats);
    }
    *nb = resultats.nombre;
    return resultats.elements;
}

typedef struct {
    int indice;
    float distance;
} Voisin;

static void chercher_voisins(const Quadtree* noeud, Monde* monde, Point p, int k,
                             Voisin* voisins, int* nombre) {
    if (*nombre == k && distance_zone(noeud, p) > voisins[k - 1].distance) return;

    if (noeud->enfants[0] != NULL) {
        int premier = choisir_enfant(noeud, p);
        if (premier >= 0) chercher_voisins(noeud->enfants[premier], monde, p, k, voisins, nombre);
        for (int i = 0; i < 4; i++) {
            if (i != premier) chercher_voisins(noeud->enfants[i], monde, p, k, voisins, nombre);
        }
        return;
    }

    for (int i = 0; i < noeud->nb_objets; i++) {
        int indice = noeud->indices[i];
        float distance = distance_carre(monde->objets[indice].position, p);
        if (*nombre == k && distance >= voisins[k - 1].distance) continue;
        int place = *nombre < k ? (*nombre)++ : k - 1;
        while (place > 0 && distance < voisins[place - 1].distance) {
            voisins[place] = voisins[place - 1];
            place--;
        }
        voisins[place].indice = indice;
        voisins[place].distance = distance;
    }
}

int* quadtree_k_plus_proches(Quadtree* racine, Monde* monde, Point p, int k) {
    if (k > monde->nb_objets) k = monde->nb_objets;
    if (k <= 0) return NULL;
    if ((size_t) k > SIZE_MAX / sizeof(Voisin) || (size_t) k > SIZE_MAX / sizeof(int)) {
        fprintf(stderr, "Quadtree : tableau de voisins trop grand\n");
        exit(EXIT_FAILURE);
    }
    Voisin* voisins = malloc((size_t) k * sizeof(Voisin));
    int* resultat = malloc((size_t) k * sizeof(int));
    if (voisins == NULL || resultat == NULL) {
        free(voisins);
        free(resultat);
        fprintf(stderr, "Quadtree : allocation des voisins impossible\n");
        exit(EXIT_FAILURE);
    }
    int nombre = 0;
    chercher_voisins(racine, monde, p, k, voisins, &nombre);
    if (nombre != k) {
        free(voisins);
        free(resultat);
        fprintf(stderr, "Quadtree : arbre incomplet, reconstruire apres deplacement\n");
        exit(EXIT_FAILURE);
    }
    for (int i = 0; i < k; i++) resultat[i] = voisins[i].indice;
    free(voisins);
    return resultat;
}