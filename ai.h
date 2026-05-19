#pragma once
#include "structures.h"

// ─── Structures ──────────────────────────────────────────────────────────────

struct Decision {
    int tick;
    int idx_lemming;
    char role;
    Decision* suiv;
};
using Solution = Decision*;

struct EtatJeu {
    plat plateau;
    squad lemmings;
    int pas;
    int x_sortie, y_sortie;
    int nb_spawns;
    int nb_lemmings_local;
    int sauves_local;
    std::array<type_lemmings, 9> stocks;
    Solution decisions;
    int score;
};

// ─── primitives.cpp ──────────────────────────────────────────────────────────

squad    copier_lemmings(squad src);
Decision* copier_decisions(Decision* src);
void      liberer_decisions(Decision* d);
EtatJeu   copier_etat(const EtatJeu& src);
void      liberer_etat(EtatJeu& e);

void localiser_sortie(const plat& p, int& sx, int& sy);
int  index_role(char role);
int  compter_decisions(Decision* d);
int  compter_morts(const EtatJeu& e);
Lemmings* lemming_a_index(squad s, int idx);

int  profondeur_chute(const plat& P, int x, int y, int limite);
bool trou_devant(const plat& P, const Lemmings* l);
int  profondeur_trou_devant(const plat& P, const Lemmings* l);
bool danger_devant(const plat& P, const Lemmings* l);
bool obstacle_devant(const plat& P, int x, int y, int dir, int max_steps);

void ajouter_role(char roles[], int& n, char role);
void proposer_roles(const EtatJeu& e, const Lemmings* l, char roles[], int& n);

int  heuristique(const EtatJeu& e, const std::array<type_lemmings, 9>& stocks_initiaux);
bool appliquer_decision(squad& lemmings, plat& plateau, const Decision& d);
void simuler_tick(EtatJeu& e, Decision* actions);

void trier_candidats(EtatJeu* candidats, int nb);
bool decisions_identiques(Decision* a, Decision* b);
void dedupliquer_candidats(EtatJeu* candidats, int nb);

// ─── ai.cpp ──────────────────────────────────────────────────────────────────

Decision* beam_search(const plat& P, int k);
int runAIGame(const std::string& levelFile);
int runAIPlanningOnly(const std::string& levelFile);
