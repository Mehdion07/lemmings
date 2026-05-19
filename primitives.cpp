#include "../include/ai.h"
#include <iostream>
#include <string>
 
squad copier_lemmings(squad src) {
    if (src == nullptr) return nullptr;
    Lemmings* nouv = new Lemmings;
    *nouv = *src;
    nouv->suiv = copier_lemmings(src->suiv);
    return nouv;
}
 
Decision* copier_decisions(Decision* src) {
    if (src == nullptr) return nullptr;
    Decision* nouv = new Decision;
    *nouv = *src;
    nouv->suiv = copier_decisions(src->suiv);
    return nouv;
}
 
void liberer_decisions(Decision* d) {
    while (d != nullptr) {
        Decision* tmp = d->suiv;
        delete d;
        d = tmp;
    }
}
 
EtatJeu copier_etat(const EtatJeu& src) {
    EtatJeu dst;

    dst.plateau.nb_etages    = src.plateau.nb_etages;
    dst.plateau.largeur_max  = src.plateau.largeur_max;
    dst.plateau.objectif     = src.plateau.objectif;
    dst.plateau.max_lemmings = src.plateau.max_lemmings;
    dst.plateau.chrono       = src.plateau.chrono;

    dst.plateau.ligne = new std::string[dst.plateau.nb_etages];
    for (int i = 0; i < dst.plateau.nb_etages; i++)
        dst.plateau.ligne[i] = src.plateau.ligne[i];

    dst.lemmings = copier_lemmings(src.lemmings);

    dst.pas               = src.pas;
    dst.x_sortie          = src.x_sortie;
    dst.y_sortie          = src.y_sortie;
    dst.nb_spawns         = src.nb_spawns;
    dst.nb_lemmings_local = src.nb_lemmings_local;
    dst.sauves_local      = src.sauves_local;
    dst.stocks            = src.stocks;

    dst.decisions = copier_decisions(src.decisions);
    dst.score     = src.score;

    return dst;
}

void liberer_etat(EtatJeu& e) {
    delete[] e.plateau.ligne;

    while (e.lemmings != nullptr) {
        Lemmings* tmp = e.lemmings->suiv;
        delete e.lemmings;
        e.lemmings = tmp;
    }

    liberer_decisions(e.decisions);
}
 
// ─── Utilitaires internes ────────────────────────────────────────────────────
 
void localiser_sortie(const plat& p, int& sx, int& sy) {
    for (int y = 0; y < p.nb_etages; y++)
        for (int x = 0; x < (int)p.ligne[y].length(); x++)
            if (p.ligne[y][x] == '2') { sx = x; sy = y; return; }
    sx = -1; sy = -1;
}
 
int index_role(char role) {
    switch (role) {
        case 'L': return 0; case 'B': return 1; case 'C': return 2;
        case 'P': return 3; case 'E': return 4; case 'F': return 5;
        case 'G': return 6; case 'M': return 7; case 'O': return 8;
        default:  return -1;
    }
}
 
int compter_decisions(Decision* d) {
    int n = 0;
    while (d != nullptr) { n++; d = d->suiv; }
    return n;
}
 
int compter_morts(const EtatJeu& e) {
    int morts = e.nb_spawns - e.nb_lemmings_local - e.sauves_local;
    return (morts < 0) ? 0 : morts;
}
 
Lemmings* lemming_a_index(squad s, int idx) {
    int i = 0;
    while (s != nullptr && i < idx) { s = s->suiv; i++; }
    return s;
}
 
// ─── Analyse locale du plateau ───────────────────────────────────────────────
 
int profondeur_chute(const plat& P, int x, int y, int limite) {
    int distance = 0;
    while (distance <= limite) {
        int ny = y + distance + 1;
        if (!est_dans_plateau(x, ny, P)) return limite + 1;
        if (!est_air(x, ny, P))          return distance;
        distance++;
    }
    return distance;
}
 
bool trou_devant(const plat& P, const Lemmings* l) {
    if (l == nullptr) return false;
    for (int step = 1; step <= 3; step++) {
        int nx = l->x + l->dir * step;
        if (!est_dans_plateau(nx, l->y, P)) return true;
        if (!est_air(nx, l->y, P))          return false;
        if (profondeur_chute(P, nx, l->y, 8) > 2) return true;
    }
    return false;
}
 
int profondeur_trou_devant(const plat& P, const Lemmings* l) {
    if (l == nullptr) return 0;
    for (int step = 1; step <= 3; step++) {
        int nx = l->x + l->dir * step;
        if (!est_dans_plateau(nx, l->y, P)) return 9;
        if (!est_air(nx, l->y, P))          return 0;
        int profondeur = profondeur_chute(P, nx, l->y, 8);
        if (profondeur > 0) return profondeur;
    }
    return 0;
}
 
bool danger_devant(const plat& P, const Lemmings* l) {
    if (l == nullptr) return false;
    for (int step = 1; step <= 5; step++) {
        int nx = l->x + l->dir * step;
        if (!est_dans_plateau(nx, l->y, P)) return true;
        if (!est_air(nx, l->y, P))          return false;
        int dessous = l->y + 1;
        if (!est_dans_plateau(nx, dessous, P))    return true;
        if (est_liquide(P.ligne[dessous][nx]))     return true;
        if (profondeur_chute(P, nx, l->y, 8) > 6) return true;
    }
    int nx = l->x + l->dir;
    int ny = l->y;
    while (est_dans_plateau(nx,ny,P) && est_air(nx,ny,P)) {
        if (est_liquide(P.ligne[ny+1][nx])) return true;
        ny++;
    }
    return false;
}
 
bool obstacle_devant(const plat& P, int x, int y, int dir, int max_steps) {
    for (int step = 1; step <= max_steps; step++) {
        int nx = x + dir * step;
        if (!est_dans_plateau(nx, y, P)) return true;
        if (!est_air(nx, y, P))          return true;
    }
    return false;
}
 
// ─── Proposition de rôles (ordre de priorité : E > M > P > C > F > G > B) ──
 
void ajouter_role(char roles[], int& n, char role) {
    for (int i = 0; i < n; i++)
        if (roles[i] == role) return;
    if (n < 9) roles[n++] = role;
}

void proposer_roles(const EtatJeu& e, const Lemmings* l, char roles[], int& n) {
    n = 0;
    if (l == nullptr || l->role != 'L') return;
 
    const plat& P = e.plateau;
    int x = l->x;
    int y = l->y;
    int dir = l->dir;

    int vers_sortie = (e.x_sortie >= x) ? 1 : -1;
    bool mauvais_sens = (dir != vers_sortie);
    bool sortie_en_dessous = (y < e.y_sortie);
    bool bord_devant = !est_dans_plateau(x + dir, y + 1, P) || profondeur_chute(P, x + dir, y, 8) > 0;
    int dist_x = (x - e.x_sortie < 0) ? e.x_sortie - x : x - e.x_sortie;
    bool assez_loin = (dist_x >= 3);

    bool au_dessus_eau = false;
    for(int i = l->y+2; i < e.plateau.nb_etages - 1; i++)
        if (est_dans_plateau(x,i,P))
            if(est_liquide(P.ligne[i][x])) au_dessus_eau = true;

    bool au_dessus_sortie = false;
    for(int i = l->y+2;i < e.plateau.nb_etages;i++) {
        if (est_dans_plateau(x,i,P)) {
            if(P.ligne[i][x] == '2') { au_dessus_sortie = true; break; }
            if(!est_air(x, i, P)) { break; }
        }
    }

    // Vérifier qu'aucun bloqueur n'est déjà sur cette ligne

    bool bloqueur_sur_ligne = false;

    Lemmings* scan = e.lemmings;
    while (scan != nullptr) {
        if (scan->role == 'B' && (scan->y == y || scan->y == y - 1 || scan->y == y + 1))
            bloqueur_sur_ligne = true;
        scan = scan->suiv;
    }

    // Priorité 1 : Parachute — chute fatale imminente
    if (!est_air(x, y + 1, P) && profondeur_trou_devant(P, l) > 5)
        ajouter_role(roles, n, 'P');
    if (l->distance_chute > 3 && !l->a_parachute)
        ajouter_role(roles, n, 'P');
 
    // Priorité 2 : Escalier — trou ou danger devant, ou mur franchissable par escalier
    if (trou_devant(P, l) || danger_devant(P, l))
        ajouter_role(roles, n, 'E');
    if (obstacle_devant(P, x, y, dir, 5))
        if (est_dans_plateau(x + dir, y - 1, P) && est_air(x + dir, y - 1, P))
            ajouter_role(roles, n, 'E');
 
    // Priorité 3 : Mineur — bloc destructible en diagonale avant-bas
    if (est_dans_plateau(x + dir, y + 1, P) && est_destructible(P.ligne[y + 1][x + dir]) && !au_dessus_eau)
        ajouter_role(roles, n, 'M');
 
    // Priorité 4 : Foreur — mur destructible devant
    if (obstacle_devant(P, x, y, dir, 5))
        if (est_dans_plateau(x + dir, y, P) && est_destructible(P.ligne[y][x + dir]))
            ajouter_role(roles, n, 'F');

    // Priorité 5 : Creuseur — bloc destructible juste en dessous
    if (est_dans_plateau(x, y + 1, P)
      && est_destructible(P.ligne[y + 1][x])
      && est_dans_plateau(x,y+2,P)
      && !est_indestructible(P.ligne[y + 2][x])
      && P.ligne[y + 1][x] != '>'
      && P.ligne[y + 1][x] != '<'
      && est_dans_plateau(x, y + 2, P)
      && e.y_sortie > y && !au_dessus_eau || au_dessus_sortie) {
        ajouter_role(roles, n, 'C');
    }
    // Priorité 6 : Grimpant — mur infranchissable devant mais escaladable
    if (est_dans_plateau(x + dir, y, P) && !est_air(x + dir, y, P))
        if (est_dans_plateau(x, y - 1, P) && est_air(x, y - 1, P))
                ajouter_role(roles, n, 'G');
 
    // Priorité 7 : Bloqueur — sur une plateforme au-dessus de la sortie,
    // danger devant, marche dans le mauvais sens, et suffisamment loin de x_sortie
    if (e.x_sortie >= 0 && e.y_sortie >= 0) {
        if (mauvais_sens && sortie_en_dessous && assez_loin && !bloqueur_sur_ligne
          && (danger_devant(P, l) || bord_devant))
            ajouter_role(roles, n, 'B');
    }
}
 
// ─── Heuristique ─────────────────────────────────────────────────────────────

int heuristique(const EtatJeu& e, const std::array<type_lemmings, 9>& stocks_initiaux) {
    int score = 0;
 
    int morts = compter_morts(e);
 
    // Critère principal : lemmings sauvés
    score += e.sauves_local * 100000;
    if (e.sauves_local >= e.plateau.objectif)
        score += 10000000 - e.pas * 100 - morts * 5000;
 
    // Lemmings encore vivants
    score += e.nb_lemmings_local * 500;
    score -= morts * 3000;
 
    // Proximité à la sortie
    if (e.x_sortie >= 0) {
        Lemmings* l = e.lemmings;
        int total = 0, nb = 0, meilleur = 1000000;
        while (l != nullptr) {
            int dx = l->x - e.x_sortie;
            int dy = l->y - e.y_sortie;
            if (dx < 0) dx = -dx;
            if (dy < 0) dy = -dy;
            int dist = dx + dy;
            total += dist;
            if (dist < meilleur) meilleur = dist;
            if ((e.x_sortie - l->x) * l->dir > 0) score += 50;
            nb++;
            l = l->suiv;
        }
        if (nb > 0) {
            score -= meilleur * 20;
            score -= (total / nb) * 15;
        }
    }
 
    // Pénalité pour capacités gaspillées
    for (int r = 1; r < 9; r++) {
        int utilisees = stocks_initiaux[r].effectif - e.stocks[r].effectif;
        if (utilisees > 0) score -= utilisees * 60;
    }
 
    // Pénalité pour chaque bloqueur utilisé (role rare et coûteux)
    int idx_bloqueur = 1; // 'B' = index 1
    int bloqueurs_utilises = stocks_initiaux[idx_bloqueur].effectif - e.stocks[idx_bloqueur].effectif;
    if (bloqueurs_utilises > 0) score -= bloqueurs_utilises * 150;
 
    // Pénalité défaite certaine
    if (e.nb_lemmings_local == 0 && e.sauves_local < e.plateau.objectif)
        score -= 200000;
 
    return score;
}
 
// ─── Application d'une décision ──────────────────────────────────────────────

bool appliquer_decision(squad& lemmings, plat& plateau, const Decision& d) {
    Lemmings* l = lemming_a_index(lemmings, d.idx_lemming);
    if (l == nullptr) return false;
 
    if (d.role == 'O') {
        if (l->bomb_timer < 0) { l->bomb_timer = 5; return true; }
        return false;
    }
 
    if (l->role != 'L') return false;
    l->role = d.role;
    if (est_dans_plateau(l->x, l->y, plateau))
        plateau.ligne[l->y][l->x] = d.role;
    return true;
}
 
// ─── Simulation d'un tick ────────────────────────────────────────────────────
 
void simuler_tick(EtatJeu& e, Decision* actions) {
    int sauvegarde_nb     = nb_lemmings;
    int sauvegarde_sauves = sauves;
    nb_lemmings = e.nb_lemmings_local;
    sauves      = e.sauves_local;
 
    if (e.pas % 10 == 0 && e.nb_spawns < e.plateau.max_lemmings) {
        faire_spawn(e.plateau, e.lemmings);
        e.nb_spawns++;
    }
 
    // Max 2 décisions par tick
    int decisions_ce_tick = 0;
    Decision* d = actions;
    while (d != nullptr) {
        if (d->tick == e.pas && decisions_ce_tick < 2) {
            if (appliquer_decision(e.lemmings, e.plateau, *d))
                decisions_ce_tick++;
        }
        d = d->suiv;
    }
 
    deplace_lemm(e.plateau, e.lemmings);
    e.nb_lemmings_local = nb_lemmings;
    e.sauves_local      = sauves;
    e.pas++;
 
    nb_lemmings = sauvegarde_nb;
    sauves      = sauvegarde_sauves;
}
 
// ─── Tri simple par score décroissant (sans <algorithm>) ─────────────────────
 
void trier_candidats(EtatJeu* candidats, int nb) {
    for (int i = 0; i < nb - 1; i++) {
        for (int j = i + 1; j < nb; j++) {
            if (candidats[j].score > candidats[i].score) {
                EtatJeu tmp    = candidats[i];
                candidats[i]   = candidats[j];
                candidats[j]   = tmp;
            }
        }
    }
}
 
 
// ─── Dédoublonnage du beam ───────────────────────────────────────────────────
 
// Retourne true si deux listes de décisions sont identiques
bool decisions_identiques(Decision* a, Decision* b) {
    while (a != nullptr && b != nullptr) {
        if (a->tick != b->tick) return false;
        if (a->idx_lemming != b->idx_lemming) return false;
        if (a->role != b->role) return false;
        a = a->suiv;
        b = b->suiv;
    }
    return (a == nullptr && b == nullptr);
}
 
// Met score=-10 sur les doublons (même séquence de décisions), garde le premier
void dedupliquer_candidats(EtatJeu* candidats, int nb) {
    for (int i = 0; i < nb; i++) {
        if (candidats[i].score < 0) continue;
        for (int j = i + 1; j < nb; j++) {
            if (candidats[j].score < 0) continue;
            if (decisions_identiques(candidats[i].decisions, candidats[j].decisions))
                candidats[j].score = -10;
        }
    }
}