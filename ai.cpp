#include "../include/ai.h"
#include <iostream>
#include <string>
#include "renderer.h"

// ─── Beam Search ─────────────────────────────────────────────────────────────
 
Decision* beam_search(const plat& P, int k) {
    if (k < 1) k = 1;
 
    int sauvegarde_nb = nb_lemmings;
    int sauvegarde_sauves = sauves;
    nb_lemmings = 0;
    sauves = 0;
 
    std::array<type_lemmings, 9> stocks_initiaux = capacites;
 
    EtatJeu* beam = new EtatJeu[k];
    int beam_size = 1;
 
    // État initial
    beam[0].plateau = P;
    beam[0].plateau.ligne = new std::string[P.nb_etages];
    for (int i = 0; i < P.nb_etages; i++)
        beam[0].plateau.ligne[i] = P.ligne[i];
    beam[0].lemmings          = nullptr;
    beam[0].pas               = 0;
    beam[0].nb_spawns         = 0;
    beam[0].nb_lemmings_local = 0;
    beam[0].sauves_local      = 0;
    beam[0].stocks            = capacites;
    beam[0].decisions         = nullptr;
    beam[0].score             = 0;
    localiser_sortie(beam[0].plateau, beam[0].x_sortie, beam[0].y_sortie);
 
    int TICKS_MAX = (P.chrono > 80) ? P.chrono : 80;
    std::cout << "IA : simulation de " << TICKS_MAX << " ticks, beam=" << k << std::endl;
 
    Decision* meilleure_solution = nullptr;
    bool solution_trouvee = false;
    int meilleur_sauves = -1;
    int meilleur_morts = 1000000;
    int meilleur_actions = 1000000;
    int meilleur_ticks = 1000000;

    auto est_mieux = [&](int sauves_utiles, int morts, int actions, int ticks) {
        return !solution_trouvee
            || sauves_utiles > meilleur_sauves
            || (sauves_utiles == meilleur_sauves && morts < meilleur_morts)
            || (sauves_utiles == meilleur_sauves && morts == meilleur_morts && actions < meilleur_actions)
            || (sauves_utiles == meilleur_sauves && morts == meilleur_morts && actions == meilleur_actions && ticks < meilleur_ticks);
    };

 
    for (int t = 0; t < TICKS_MAX; t++) {
        int max_candidates = beam_size * 170;
        EtatJeu* candidats = new EtatJeu[max_candidates];
        int nb_candidats   = 0;
 
        for (int b = 0; b < beam_size; b++) {
 
            // Option : ne rien faire ce tick
            if (nb_candidats < max_candidates) {
                candidats[nb_candidats] = copier_etat(beam[b]);
                simuler_tick(candidats[nb_candidats], nullptr);
                candidats[nb_candidats].score = heuristique(candidats[nb_candidats], stocks_initiaux);
                nb_candidats++;
            }
 
            // Compter les décisions déjà prévues à ce tick
            int decisions_ce_tick = 0;
            Decision* dd = beam[b].decisions;
            while (dd != nullptr) {
                if (dd->tick == t) decisions_ce_tick++;
                dd = dd->suiv;
            }
 
            // Explorer les attributions de rôle possibles (max 2 par tick)
            Lemmings* l = beam[b].lemmings;
            int idx = 0;
            while (l != nullptr && nb_candidats < max_candidates - 10) {
                if (l->role == 'L' && decisions_ce_tick <= 2) {
                    char roles[9];
                    int nroles;
                    proposer_roles(beam[b], l, roles, nroles);
                    for (int r = 0; r < nroles && nb_candidats < max_candidates; r++) {
                        int ri = index_role(roles[r]);
                        if (ri < 0 || beam[b].stocks[ri].effectif <= 0)
                            continue;
 
                        EtatJeu cand = copier_etat(beam[b]);
                        Decision* d  = new Decision();
                        d->tick = t;
                        d->idx_lemming = idx;
                        d->role = roles[r];
                        d->suiv = cand.decisions;
                        cand.decisions = d;
                        cand.stocks[ri].effectif--;
 
                        simuler_tick(cand, cand.decisions);
                        cand.score = heuristique(cand, stocks_initiaux);
                        candidats[nb_candidats++] = cand;
                    }
                }
                l = l->suiv;
                idx++;
            }
        }
 
        trier_candidats(candidats, nb_candidats);
        dedupliquer_candidats(candidats, nb_candidats);
 
        // Vérifier si une solution est atteinte
        for (int i = 0; i < nb_candidats; i++) {
            if (candidats[i].sauves_local >= P.objectif) {
                int sauves_utiles = candidats[i].sauves_local;
                if (sauves_utiles > P.objectif) sauves_utiles = P.objectif;
                int morts   = compter_morts(candidats[i]);
                int actions = compter_decisions(candidats[i].decisions);
                int ticks   = candidats[i].pas;
 
                if (est_mieux(sauves_utiles, morts, actions, ticks)) {
                    liberer_decisions(meilleure_solution);
                    meilleure_solution = copier_decisions(candidats[i].decisions);
                    solution_trouvee   = true;
                    meilleur_sauves    = sauves_utiles;
                    meilleur_morts     = morts;
                    meilleur_actions   = actions;
                    meilleur_ticks     = ticks;
                    std::cout << "\nIA : solution au tick " << meilleur_ticks
                              << " : " << meilleur_sauves << "/" << P.objectif
                              << " sauves, " << meilleur_morts << " morts, "
                              << meilleur_actions << " actions." << std::endl;
                }
            }
        }
 
        // Mise à jour du beam
        for (int b = 0; b < beam_size; b++)
            liberer_etat(beam[b]);
 
        beam_size = (nb_candidats < k) ? nb_candidats : k;
        for (int b = 0; b < beam_size; b++)
            beam[b] = copier_etat(candidats[b]);
 
        for (int b = 0; b < nb_candidats; b++)
            liberer_etat(candidats[b]);
        delete[] candidats;
 
        if (t % 10 == 0 && beam_size > 0)
            std::cout << "IA tick " << t
                      << " : meilleur " << beam[0].sauves_local << "/" << P.objectif
                      << ", vivants=" << beam[0].nb_lemmings_local
                      << ", score=" << beam[0].score << std::endl;
    }
    std::cout << std::endl;
 
    if (solution_trouvee) {
        std::cout << "IA : solution retenue : " << meilleur_sauves << "/" << P.objectif
                  << " sauves, " << meilleur_morts << " morts, "
                  << meilleur_ticks << " ticks, " << meilleur_actions << " actions." << std::endl;
        for (int b = 0; b < beam_size; b++) liberer_etat(beam[b]);
        delete[] beam;
        nb_lemmings = sauvegarde_nb;
        sauves      = sauvegarde_sauves;
        return meilleure_solution;
    }
 
    if (beam_size > 0) {
        std::cout << "IA : pas de solution. Meilleur essai : "
                  << beam[0].sauves_local << "/" << P.objectif
                  << " sauves, " << compter_morts(beam[0]) << " morts, "
                  << beam[0].pas << " ticks, "
                  << compter_decisions(beam[0].decisions) << " actions." << std::endl;
    }
 
    Decision* meilleures = (beam_size > 0) ? copier_decisions(beam[0].decisions) : nullptr;
    liberer_decisions(meilleure_solution);
    for (int b = 0; b < beam_size; b++) liberer_etat(beam[b]);
    delete[] beam;
    nb_lemmings = sauvegarde_nb;
    sauves      = sauvegarde_sauves;
    return meilleures;
}
 
// ─── runAIGame ───────────────────────────────────────────────────────────────
 
int runAIGame(const std::string& levelFile) {
    plat P;
    lecture_fichier(levelFile, P);
 
    std::cout << "L'IA reflechit..." << std::endl;
    Decision* decisions = beam_search(P, 60);
    std::cout << "Strategie calculee !" << std::endl;
    delete[] P.ligne;
 
    plat plateau_jeu;
    lecture_fichier(levelFile, plateau_jeu);
    nb_lemmings = 0;
    sauves      = 0;
 
    Renderer renderer = rendererCreate(plateau_jeu);
    int pas       = 0;
    int nb_spawns = 0;
    bool en_pause = false;
    squad equipe  = nullptr;
 
    sf::Clock clock;
    float elapsed      = 0.f;
    float tickInterval = 0.5f;
 
    while (renderer.window.isOpen()) {
        while (auto event = renderer.window.pollEvent()) {
            if (event->is<sf::Event::Closed>())
                renderer.window.close();
            if (auto* key = event->getIf<sf::Event::KeyPressed>())
                if (key->code == sf::Keyboard::Key::Space)
                    en_pause = !en_pause;
        }
 
        if (!en_pause) {
            elapsed += clock.restart().asSeconds();
            while (elapsed >= tickInterval) {
                if (pas % 10 == 0 && nb_spawns < plateau_jeu.max_lemmings) {
                    faire_spawn(plateau_jeu, equipe);
                    nb_spawns++;
                }
 
                Decision* d = decisions;
                while (d != nullptr) {
                    if (d->tick == pas) {
                        Lemmings* lem = lemming_a_index(equipe, d->idx_lemming);
                        int role_idx  = index_role(d->role);
                        if (lem != nullptr && role_idx >= 0 && capacites[role_idx].effectif > 0) {
                            if (d->role == 'O') {
                                if (lem->bomb_timer < 0) {
                                    lem->bomb_timer = 5;
                                    capacites[role_idx].effectif--;
                                }
                            } else if (lem->role == 'L') {
                                lem->role = d->role;
                                capacites[role_idx].effectif--;
                                plateau_jeu.ligne[lem->y][lem->x] = d->role;
                            }
                        }
                    }
                    d = d->suiv;
                }
 
                deplace_lemm(plateau_jeu, equipe);
                pas++;
                elapsed -= tickInterval;
 
                if (sauves >= plateau_jeu.objectif ||
                   (nb_lemmings == 0 && nb_spawns >= plateau_jeu.max_lemmings))
                    renderer.window.close();
            }
        } else {
            clock.restart();
        }
 
        rendererDraw(renderer, plateau_jeu, equipe, pas, plateau_jeu.objectif);
    }
 
    if (sauves >= plateau_jeu.objectif)
        std::cout << "VICTOIRE ! " << sauves << "/" << plateau_jeu.objectif << "\n";
    else
        std::cout << "DEFAITE... " << sauves << "/" << plateau_jeu.objectif << "\n";
 
    while (equipe != nullptr) faire_despawn(equipe);
    liberer_decisions(decisions);
    delete[] plateau_jeu.ligne;
    return 0;
}
 
// ─── runAIPlanningOnly ───────────────────────────────────────────────────────
 
int runAIPlanningOnly(const std::string& levelFile) {
    plat P;
    lecture_fichier(levelFile, P);
    nb_lemmings = 0;
    sauves      = 0;
 
    std::cout << "L'IA calcule un plan pour " << levelFile << "..." << std::endl;
    Decision* decisions = beam_search(P, 60);
 
    if (decisions == nullptr) {
        std::cout << "Plan vide : aucune action utile trouvee." << std::endl;
    } else {
        std::cout << "Actions prevues :" << std::endl;
        Decision* d = decisions;
        while (d != nullptr) {
            std::cout << "  tick " << d->tick
                      << " : lemming #" << d->idx_lemming
                      << " -> " << d->role << std::endl;
            d = d->suiv;
        }
    }
 
    liberer_decisions(decisions);
    delete[] P.ligne;
    return 0;
}