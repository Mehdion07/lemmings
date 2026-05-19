#pragma once
#include <string>
#include <array>

struct plat{
    std::string* ligne;
    int nb_etages;
    int largeur_max;
    int objectif;
    int max_lemmings;
    int chrono;
};
struct Lemmings{
    int x, y, dir;
    char role;
    int bomb_timer;
    bool peut_grimper;
    bool a_parachute; // rôles réutilisables
    int timer; // pour les rôles à durée limitée ou dépendant du temps
    int distance_chute;
    Lemmings* suiv;
};
using squad = Lemmings*;

extern int nb_lemmings;
extern int sauves;


struct type_lemmings{
    char role;
    int effectif;
};
extern std::array<type_lemmings, 9> capacites;
// L = Lemming normal, B = Bloqueur, C = Creuseur (creuse en-dessous), 
// P = Parachute, E = Escalier, F = Foreur (creuse devant lui), 
// G = Grimpant (peut grimper les murs verticaux), M = Mineur (creuse en diagonale), 
// O = Bombeur (explose après un certain temps)

// Prototypes des primitives de base
bool est_dans_plateau(int x, int y, const plat &p);
bool est_air(int x, int y, const plat &p);
bool est_lemmings(int x, int y, const plat &p);
bool est_destructible(char c);
bool est_indestructible(char c);
bool est_liquide(char c);

void lecture_fichier(std::string chem, plat &niv);
void affiche(plat niv);

void local_spawn(plat niv, int &x, int &y);
void faire_spawn(plat &niv, squad &S);
void faire_despawn(squad &S);

bool sortie_autour(const Lemmings &lem, const plat &niv);
bool eau_autour(const Lemmings &lem, const plat &niv);

void attribuer_role(Lemmings &lem, plat &niv);
void select_lemming(squad &S, plat &niv);
void utiliser_capacite(squad &S, plat &niv);

// Prototypes des primitives de déplacement
void deplace_lemm(plat &plateau, squad &liste);
void bloque_lemm(squad &S, plat &niv);
void creuse_lemm(squad &S, plat &niv);
void parachute_lemm(squad &S, plat &niv);
void escalier_lemm(squad &S, plat &niv);
void foreur_lemm(squad &S, plat &niv);
void grimpant_lemm(squad &S, plat &niv);
void mineur_lemm(squad &S, plat &niv);



int runManualGame(const std::string& levelFile);