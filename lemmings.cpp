#include "../include/structures.h"
 
// procédures lemmings ici
 
void mineur_lemm(squad &S, plat &niv) {
    if (S == nullptr) return;
    if (S->role != 'M') return;
    if (eau_autour(*S,niv)) {
        niv.ligne[S->y][S->x] = ' ';
        faire_despawn(S);
        deplace_lemm(niv, S);
        return;
    }
 
    char esc;
    if (S->dir > 0) esc = '>';
    else esc = '<';
 
    int nx, ny;
    if (S->timer % 2 == 0) {
        // Tick pair : creuse verticalement
        nx = S->x;
        ny = S->y + 1;
        niv.ligne[ny][S->x - S->dir] = esc;
    } else {
        // Tick impair : avance à l'horizontale
        nx = S->x + S->dir;
        ny = S->y;
    }
 
    // [BORD] Chute hors plateau vers le bas → mort
    if (!est_dans_plateau(S->x, S->y + 1, niv)) {
        niv.ligne[S->y][S->x] = ' ';
        faire_despawn(S);
        return;
    }
 
    // Si rien à creuser sous lui (air ou bord), il redevient normal
    if (!est_dans_plateau(nx, ny, niv)
        || !est_dans_plateau(S->x, S->y + 1, niv)
        || est_air(S->x, S->y + 1, niv)
        || est_indestructible(niv.ligne[ny][nx])) {
        niv.ligne[S->y][S->x] = 'L';
        S->dir *= -1;
        S->role = 'L';
        S->timer = 0;
        return;
    }
 
    // Creuse la cible si c'est du mur, et avance
    if (est_destructible(niv.ligne[ny][nx])) {
        niv.ligne[ny][nx] = ' ';          // on perce le mur cible
        niv.ligne[S->y][S->x] = ' ';      // on quitte la case actuelle
        S->x = nx;
        S->y = ny;
        niv.ligne[S->y][S->x] = 'M';      // on marque la nouvelle position
    } else {
        // Case cible non creusable : redevenir normal
        niv.ligne[S->y][S->x] = 'L';
        S->role = 'L';
        S->timer = 0;
        return;
    }
    S->timer++;
}
 
void grimpant_lemm(squad &S, plat &niv) {
    if (S == nullptr) return;
    if (S->role != 'G') return;
    if (eau_autour(*S,niv)) {
        niv.ligne[S->y][S->x] = ' ';
        faire_despawn(S);
        deplace_lemm(niv, S);
        return;
    }
    if (!S->peut_grimper) S->peut_grimper = true;


    int nx = S->x + S->dir;
    int ny = S->y - 1;


    // Hors limites, plafond ou bloqueur
    if (!est_dans_plateau(nx, S->y, niv)
        || !est_dans_plateau(nx, ny, niv)
        || !est_dans_plateau(S->x, ny, niv)
        || niv.ligne[S->y][nx] == 'B'
        || !est_air(S->x, ny, niv))
    {
        S->dir *= -1;
        niv.ligne[S->y][S->x] = ' ';
        S->x += S->dir;
        niv.ligne[S->y][S->x] = 'L';
        S->role = 'L';
        S->timer = 0;
        return;
    }


    // Mort
    if (est_liquide(niv.ligne[S->y][nx])) {
        niv.ligne[S->y][S->x] = ' ';
        faire_despawn(S);
        return;
    }


    // Grimper si mur devant
    if (!est_air(S->x + S->dir, S->y, niv)) {
        niv.ligne[S->y][S->x] = ' ';
        S->y -= 1;
        niv.ligne[S->y][S->x] = 'G';


        if (est_air(nx, ny, niv)){
            // on grimpe comme si c'était un escalier
            niv.ligne[S->y][S->x] = ' ';
            S->y = ny; S->x = nx;
            S->role = 'L';
            S->timer = 0;
            niv.ligne[S->y][S->x] = 'L';
        }


        return;
    }


    // Sommet atteint : se poser sur le dessus du mur
    niv.ligne[S->y][S->x] = ' ';
    S->role = 'L';
    S->timer = 0;
    niv.ligne[S->y][S->x] = 'L';
}
 
void creuse_lemm(squad &S, plat &niv) {
    if (S == nullptr) return;
    if (S->role != 'C') return;
    if (eau_autour(*S,niv)) {
        niv.ligne[S->y][S->x] = ' ';
        faire_despawn(S);
        deplace_lemm(niv, S);
        return;
    }
 
    // Cas 1 : vide total sous le lemming → hors plateau → il tombe et meurt
    if (!est_dans_plateau(S->x, S->y + 1, niv)) {
        niv.ligne[S->y][S->x] = ' ';
        faire_despawn(S);
        return;
    }
 
    char dessous = niv.ligne[S->y + 1][S->x];
 
    // Cas 2 : air sous les pieds → chute libre, il redevient normal
    if (dessous == ' ') {
        niv.ligne[S->y][S->x] = 'L';
        S->role = 'L';
        S->timer = 0;
        S->distance_chute = 0;
        return;
    }
 
    // Cas 3 : mur creusable sous les pieds → on creuse et on descend
    if (est_destructible(niv.ligne[S->y + 1][S->x])) {
        niv.ligne[S->y + 1][S->x] = ' '; // on perce le mur
        niv.ligne[S->y][S->x] = ' ';     // on quitte la case actuelle
        S->y += 1;
        niv.ligne[S->y][S->x] = 'C';
        S->distance_chute = 0;
        return;
    }
 
    // Cas 4 : sol non creusable → redevenir normal
    niv.ligne[S->y][S->x] = 'L';
    S->role = 'L';
    S->timer = 0;
    S->distance_chute = 0;
    if (est_destructible(niv.ligne[S->y][S->x+S->dir]))
        niv.ligne[S->y][S->x+S->dir] = ' ';
    if (est_destructible(niv.ligne[S->y][S->x-S->dir]))
            niv.ligne[S->y][S->x-S->dir] = ' ';
}
 
void escalier_lemm(squad &S, plat &niv) {
    if (S == nullptr) return;
    if (S->role != 'E') return;
    if (eau_autour(*S,niv)) {
        niv.ligne[S->y][S->x] = ' ';
        faire_despawn(S);
        deplace_lemm(niv, S);
        return;
    }
 
    const int MAX_ESCALIER = 5;
 
    if (S->timer >= MAX_ESCALIER * 2) {
        niv.ligne[S->y][S->x] = 'L';
        S->role = 'L';
        S->timer = 0;
        return;
    }


    char esc;
    if (S->dir > 0) esc = '<';
    else esc = '>';
 
    int nx = S->x + S->dir;
    int ny = S->y;
 
    if (!est_dans_plateau(nx, ny, niv)) {
        niv.ligne[S->y][S->x] = 'L';
        S->role = 'L';
        S->timer = 0;
        return;
    }
 
    if (S->timer % 2 == 0) {
        // Tick pair : poser une marche au sol devant lui (même hauteur)
        if (niv.ligne[ny][nx] == ' ') {
            niv.ligne[ny][nx] = esc; // la marche est posée devant, au sol
        } else {
            niv.ligne[S->y][S->x] = 'L';
            S->role = 'L';
            S->timer = 0;
            return;
        }
    } else {
        // Tick impair : avancer sur la marche et monter d'un cran
        if (!est_dans_plateau(nx, ny - 1, niv)) {
            niv.ligne[S->y][S->x] = 'L';
            S->role = 'L';
            S->timer = 0;
            return;
        }
        if (!est_air(S->x,S->y - 1,niv)){
            niv.ligne[S->y][S->x] = 'L';
            S->role = 'L';
            S->timer = 0;
            return;
        }
        // [BORD] Après la montée, si le dessous de la nouvelle position est hors plateau → mort
        if (!est_dans_plateau(nx, ny, niv)) {
            niv.ligne[S->y][S->x] = ' ';
            faire_despawn(S);
            return;
        }
        niv.ligne[S->y][S->x] = ' ';
        S->x = nx;
        S->y = ny - 1;
        niv.ligne[S->y][S->x] = 'E';
    }
 
    S->timer++;
}
 
void parachute_lemm(squad &S, plat &niv) {
    if (S == nullptr) return;
    if (S->role != 'P') return;
    if (eau_autour(*S,niv)) {
        niv.ligne[S->y][S->x] = ' ';
        faire_despawn(S);
        deplace_lemm(niv, S);
        return;
    }
    if (!S->a_parachute) S->a_parachute = true;
 
    if (!est_dans_plateau(S->x, S->y + 1, niv)) {
        niv.ligne[S->y][S->x] = ' ';
        faire_despawn(S);
        return;
    }
 
    if (est_air(S->x, S->y + 1, niv)) {
        S->timer++;
        if (S->timer % 2 == 0) {
            niv.ligne[S->y][S->x] = ' ';
            S->y += 1;
            niv.ligne[S->y][S->x] = 'P';
        }
        return;
    }
 
    // Touche le sol → redevenir normal
    niv.ligne[S->y][S->x] = 'L';
    S->role = 'L';
    S->timer = 0;
    S->distance_chute = 0;
}
 
void foreur_lemm(squad &S, plat &niv) {
    if (S == nullptr) return;
    if (S->role != 'F') return;
    if (eau_autour(*S,niv)) {
        niv.ligne[S->y][S->x] = ' ';
        faire_despawn(S);
        deplace_lemm(niv, S);
        return;
    }
 
    int nx = S->x + S->dir;
    int ny = S->y;
 
    if (!est_dans_plateau(nx, ny, niv)) {
        niv.ligne[S->y][S->x] = 'L';
        S->role = 'L';
        S->timer = 0;
        return;
    }
 
    // [BORD] Chute hors plateau : le foreur avance et tombe dans le vide hors niveau → mort
    if (!est_dans_plateau(nx, ny + 1, niv) && est_air(nx, ny, niv)) {
        niv.ligne[S->y][S->x] = ' ';
        faire_despawn(S);
        return;
    }
 
    if (est_destructible(niv.ligne[ny][nx])) {
        niv.ligne[S->y][S->x] = ' ';
        S->x += S->dir;
        niv.ligne[S->y][S->x] = 'F';
        return;
    }
 
    // Pas de mur devant → redevenir normal
    niv.ligne[S->y][S->x] = 'L';
    S->role = 'L';
    S->timer = 0;
}
 
void bloque_lemm(squad &S, plat &niv) {
    if (S == nullptr) return;
    if (S->role != 'B') return;
    if (eau_autour(*S,niv)) {
        niv.ligne[S->y][S->x] = ' ';
        faire_despawn(S);
        deplace_lemm(niv, S);
        return;
    }
 
    S->timer++;
    if (S->timer >= 300) {
        for (int dy = -1; dy <= 1; dy++) {
            for (int dx = -1; dx <= 1; dx++) {
                if (dx == 0 && dy == 0) continue;
                int ny = S->y + dy;
                int nx = S->x + dx;
                if (!est_dans_plateau(nx, ny, niv)) continue;
                if (est_destructible(niv.ligne[ny][nx])) niv.ligne[ny][nx] = ' ';
            }
        }
        niv.ligne[S->y][S->x] = ' ';
        faire_despawn(S);
        return;
    }
}
 
void deplace_lemm(plat &plateau, squad &liste) {
    if (liste == nullptr) return;
    if (eau_autour(*liste,plateau)) {
        plateau.ligne[liste->y][liste->x] = ' ';
        faire_despawn(liste);
        deplace_lemm(plateau, liste);
        return;
    }


    if (liste->bomb_timer == 0) {
        // Explosion
        for (int dy = -1; dy <= 1; dy++) {
            for (int dx = -1; dx <= 1; dx++) {
                if (dx == 0 && dy == 0) continue;
                int ny = liste->y + dy;
                int nx = liste->x + dx;
                if (!est_dans_plateau(nx, ny, plateau)) continue;
                if (est_destructible(plateau.ligne[ny][nx])) plateau.ligne[ny][nx] = ' ';
            }
        }
        plateau.ligne[liste->y][liste->x] = ' ';
        faire_despawn(liste);
        deplace_lemm(plateau, liste);
        return;
    }
    if (liste->bomb_timer > 0) liste->bomb_timer--;


   
    // --- Parachute automatique ---
    if (liste->a_parachute && (liste->role == 'P' || liste->distance_chute > 2)
       && est_air(liste->x, liste->y + 1, plateau)) {
        liste->role = 'P';
        Lemmings* courant = liste;
        parachute_lemm(liste, plateau);
        if (liste == nullptr) return;
        if (liste == courant) deplace_lemm(plateau, liste->suiv);
        else deplace_lemm(plateau, liste);
        return;
    }
 
    // --- Capacités spéciales ---
    if (liste->role != 'L') {
    // Vérifier si le lemming est en l'air : si oui, il redevient normal et chute
        if (est_air(liste->x, liste->y + 1, plateau)) {
            // Sol sous les pieds disparu → redevient normal et chute
            plateau.ligne[liste->y][liste->x] = 'L';
            liste->role = 'L';
            liste->timer = 0;
            // Ne pas return, continuer pour gérer la chute
        } else {
            Lemmings* courant = liste;
            utiliser_capacite(liste, plateau);
            if (liste == nullptr) return;
            if (liste == courant) deplace_lemm(plateau, liste->suiv);
            else deplace_lemm(plateau, liste);
            return;
        }
    }

    // --- Grimpant automatique ---
    if (liste->peut_grimper && liste->role != 'G' &&
      !est_air(liste->x + liste->dir, liste->y, plateau) &&
      !est_air(liste->x + liste->dir, liste->y + 1, plateau)) {
        liste->role = 'G';
        Lemmings* courant = liste;
        grimpant_lemm(liste, plateau);
        if (liste == nullptr) return;
        if (liste == courant) deplace_lemm(plateau, liste->suiv);
        else deplace_lemm(plateau, liste);
        return;
    }

 
    // --- Lemming normal ---
 
    // 1) Sortie
    if (sortie_autour(*liste, plateau)) {
        int x = liste->x;
        int y = liste->y;
        plateau.ligne[y][x] = ' ';
        faire_despawn(liste);
        ++sauves;
        deplace_lemm(plateau, liste);
        return;
    }
    if (!est_dans_plateau(liste->x, liste->y + 1, plateau)) {
        plateau.ligne[liste->y][liste->x] = ' ';
        faire_despawn(liste);
        deplace_lemm(plateau, liste);
        return;
    }
 
    // 2) Sol sous le lemming
    if (!est_air(liste->x, liste->y + 1, plateau) && liste->role != 'G') {
        if (liste->distance_chute > 6) {
            // Mort à l'impact
            plateau.ligne[liste->y][liste->x] = ' ';
            faire_despawn(liste);
            deplace_lemm(plateau, liste);
            return;
        }
        liste->distance_chute = 0;

        if (!est_dans_plateau(liste->x + liste->dir,liste->y,plateau)
            || plateau.ligne[liste->y][liste->x + liste->dir] == 'B'){
            liste->dir *= -1;
            deplace_lemm(plateau, liste->suiv);
            return;
        } else if (est_air(liste->x + liste->dir, liste->y, plateau)) {
            plateau.ligne[liste->y][liste->x] = ' ';
            liste->x += liste->dir;
            plateau.ligne[liste->y][liste->x] = liste->role;
        } else if (est_air(liste->x + liste->dir, liste->y - 1, plateau)
                   && ((liste->dir > 0 && (plateau.ligne[liste->y][liste->x + liste->dir] == '<' || plateau.ligne[liste->y][liste->x + liste->dir] == '+'))
                   ||  (liste->dir < 0 && (plateau.ligne[liste->y][liste->x + liste->dir] == '>' || plateau.ligne[liste->y][liste->x + liste->dir] == '-')))) {
            // Escalier ascendant
            plateau.ligne[liste->y][liste->x] = ' ';
            liste->x += liste->dir;
            liste->y -= 1;
            plateau.ligne[liste->y][liste->x] = liste->role;
        } else {
            liste->dir *= -1;
        }
    }
 
    // 3) Pas de sol → chute
    if (est_air(liste->x, liste->y + 1, plateau)) {
        plateau.ligne[liste->y][liste->x] = ' ';
        liste->y += 1;
        liste->distance_chute += 1;
        plateau.ligne[liste->y][liste->x] = liste->role;
    }
 
    deplace_lemm(plateau, liste->suiv);
}