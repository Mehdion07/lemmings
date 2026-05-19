#include "../include/structures.h"
#include <iostream>
#include <fstream>
 
int nb_lemmings = 0;
int sauves = 0;
std::array<type_lemmings, 9> 
    capacites = {
        { {'L', 0}, {'B', 0}, {'C', 0}, {'P', 0}, {'E', 0}, {'F', 0}, {'G', 0}, {'M', 0}, {'O', 0} }
    };
 
// fonctions plateau ici
bool est_dans_plateau(int x, int y, const plat &p){
    if (y < 0 || y >= p.nb_etages) return false;
    if (x < 0 || x >= (int)p.ligne[y].length()) return false;
    return true;
}
bool est_destructible(char c) {
    return ('a' <= c && c <= 'i')||(c == '<')||(c == '>');
}
bool est_indestructible(char c) {
    return ('j' <= c && c <= 'q')||(c == '+')||(c == '-');
}
 
bool est_liquide(char c) {
    return ('r' <= c && c <= 'z');
}
bool est_lemmings(int x, int y, const plat &p){
    if (!est_dans_plateau(x, y, p)) return false;
    char c = p.ligne[y][x];
    return c == 'L' || c == 'C' || c == 'P' || c == 'E' || c == 'F' || c == 'G' || c == 'M';
}
 
bool est_air(int x, int y, const plat &p){
    if (!est_dans_plateau(x, y, p)) return false;
    return p.ligne[y][x] == ' ' || est_lemmings(x, y, p);
}
 
void lecture_fichier(std::string chem, plat &niv){
    std::ifstream fic;
    fic.open(chem);
 
    if(fic.is_open()){
        // Format ligne 1 : {Hauteur} {Largeur} {nbLemMax} {obSauvetage} {Chrono}
        fic >> niv.nb_etages >> niv.largeur_max >> niv.max_lemmings >> niv.objectif >> niv.chrono;
 
        // Format ligne 2 : {nbLem_norm} {nbBlocker} {nbCreuseur} {nbParachute}
        //                  {nbEscal} {nbForeur} {nbGrimpeur} {nbMineur} {nbBombes}
        fic >> capacites[0].effectif >> capacites[1].effectif >> capacites[2].effectif 
            >> capacites[3].effectif >> capacites[4].effectif >> capacites[5].effectif
            >> capacites[6].effectif >> capacites[7].effectif >> capacites[8].effectif;
 
        // Format ligne 3 : matrice du niveau
        std::string skip; std::getline(fic, skip);
        niv.ligne = new std::string[niv.nb_etages];
        int i = 0;
        while (i < niv.nb_etages && std::getline(fic, niv.ligne[i])) { ++i; }
    }
    else std::cout << "Fichier impossible à ouvrir\n";
}
 
void affiche(plat niv){
    for(int i = 0; i < niv.nb_etages; i++)
        std::cout << niv.ligne[i] << "\n";
}
 
void local_spawn(plat niv, int &x, int &y){
    for(int i = 0; i < niv.nb_etages; i++)
        for(int j = 0; j < (int)niv.ligne[i].length(); j++)
            if(niv.ligne[i][j] == '1') { y = i; x = j; }
}
 
void faire_spawn(plat &niv, squad &S){
    Lemmings* nouv = new Lemmings;
    nb_lemmings++;
    int x_sp, y_sp;
    local_spawn(niv, x_sp, y_sp);
 
    nouv->dir = 1;
    nouv->x = x_sp;
    nouv->y = y_sp + 1;
    nouv->role = 'L';
    nouv->a_parachute = false;
    nouv->peut_grimper = false;
    nouv->timer = 0;
    nouv->bomb_timer = -1;
    nouv->distance_chute = 0;
    nouv->suiv = S;
    S = nouv;
    niv.ligne[nouv->y][nouv->x] = nouv->role;
}
 
void faire_despawn(squad &S){
    if(S != nullptr){
        nb_lemmings--;
        squad premier = S;
        S = S->suiv;
        delete premier;
    }
}

bool eau_autour(const Lemmings &lem, const plat &niv){
    if (est_dans_plateau(lem.x,lem.y+1,niv))
        return(est_liquide(niv.ligne[lem.y+1][lem.x]));
    if (est_dans_plateau(lem.x,lem.y-1,niv))
        return(est_liquide(niv.ligne[lem.y-1][lem.x]));
    if (est_dans_plateau(lem.x,lem.y,niv))
        return(est_liquide(niv.ligne[lem.y][lem.x+1]));
    if (est_dans_plateau(lem.x,lem.y,niv))
        return(est_liquide(niv.ligne[lem.y][lem.x-1]));
    return false;
}
 
bool sortie_autour(const Lemmings &lem, const plat &niv){
    for(int dy = -1; dy <= 1; dy++){
        for(int dx = -1; dx <= 1; dx++){
            if(dx == 0 && dy == 0) continue;
            int ny = lem.y + dy;
            int nx = lem.x + dx;
            if(!est_dans_plateau(nx, ny, niv)) continue;
            if(niv.ligne[ny][nx] == '2') return true;
        }
    }
    return false;
}
 
void attribuer_role(Lemmings &lem, plat &niv) {
    std::cout<<"\n Indice des rôles : \n 0 : Lemming normal, 1 : Bloqueur, 2 : Creuseur (creuse en-dessous), 3 : Parachute,  \n4 : Escalier, 5 : Foreur (creuse devant lui), 6 : Grimpant (peut grimper les murs verticaux), 7 : Mineur (creuse en diagonal), 8 : Bombe\n";
    std::cout << "Entrez l'indice du rôle à attribuer (hors indice pour quitter): ";
    int choix; std::cin >> choix;
    if(choix < 0 || choix >= 9) {
        std::cout << "Abandon de l'attribution de rôle.\n";
        return;
    } else if(capacites[choix].effectif == 0) {
        std::cout << "Pas de " << capacites[choix].role << " disponible.\n";
    } else if (choix == 8) {
        capacites[choix].effectif--;
        lem.bomb_timer = 5;
    } else {
        lem.role = capacites[choix].role;
        capacites[choix].effectif--;
        niv.ligne[lem.y][lem.x] = lem.role;
        std::cout << "Rôle " << lem.role << " attribué au Lemming.\n";
    }
}
 
void select_lemming(squad &S, plat &niv){
    squad courant = S; // ← navigation locale, ne touche pas la vraie tête
    while (true) {
        char choix;
        niv.ligne[courant->y][courant->x] = 'x';
        std::system("cls");
        affiche(niv);
        std::cout << "P = prochain | L = attribuer rôle | Q = quitter : ";
        std::cin >> choix;
        std::cin.ignore(1000, '\n');
 
        if (choix == 'Q' || choix == 'q') {
            niv.ligne[courant->y][courant->x] = courant->role;
            return;
        } else if ((choix == 'P' || choix == 'p') && courant->suiv != nullptr) {
            niv.ligne[courant->y][courant->x] = courant->role;
            courant = courant->suiv; // ← local seulement
        } else if ((choix == 'P' || choix == 'p') && courant->suiv == nullptr) {
            niv.ligne[courant->y][courant->x] = courant->role;
            std::cout << "Plus de Lemmings à sélectionner.\n";
            return;
        } else if (choix == 'L' || choix == 'l') {
            if (courant->role == 'L') attribuer_role(*courant, niv);
            else std::cout << "Ce Lemming a déjà un rôle spécial.\n";
        }
    }
}
 
// implémente l'utilisation de la capacité d'un seul lemming pointé par S
// pas une boucle, un seul appel pour un seul lemming, 
// à appeler dans deplace_lemm si 'L' != S->role
void utiliser_capacite(squad &S, plat &niv) {
    switch (S->role) {
        case 'L':
            break; // lemming normal, pas de capacité à utiliser
        case 'B':
            bloque_lemm(S, niv);
            break;
        case 'C':
            creuse_lemm(S, niv);
            break;
        case 'P':
            parachute_lemm(S, niv);
            break;
        case 'E':
            escalier_lemm(S, niv);
            break;
        case 'F':
            foreur_lemm(S, niv);
            break;
        case 'G':
            grimpant_lemm(S, niv);
            break;
        case 'M':
            mineur_lemm(S, niv);
            break;
        default:
            break;
    }
}