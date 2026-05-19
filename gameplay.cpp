#include <SFML/Graphics.hpp>
#include <iostream>
#include "structures.h"
#include "renderer.h"

int runManualGame(const std::string& levelFile) {
    squad equipe = nullptr;
    plat P;
    lecture_fichier(levelFile, P);

    std::cout << "Etages: " << P.nb_etages << "\n";
    std::cout << "Objectif: " << P.objectif << "\n";
    std::cout << "Max lemmings: " << P.max_lemmings << "\n";
    if (P.nb_etages == 0) {
        std::cout << "ERREUR : plateau vide\n";
        system("pause");
        return 1;
    }
    system("pause");

    Renderer renderer = rendererCreate(P);

    int pas       = 0;
    int nb_spawns = 0;
    bool en_pause = false;

    sf::Clock clock;
    float elapsed      = 0.f;
    float tickInterval = 0.5f;

    while (renderer.window.isOpen()) {

        // --- ÉVÉNEMENTS ---
        while (auto event = renderer.window.pollEvent()) {
        // c'est quoi le problème avec event? ils ont tous une erreur, laquelle?
        // "error: 'event' was not declared in this scope" - c'est parce que la variable 'event' n'est pas déclarée dans le scope de la boucle. Il faut déclarer 'event' avant de l'utiliser dans la boucle while.
            if (event->is<sf::Event::Closed>())
                renderer.window.close();

            if (auto* key = event->getIf<sf::Event::KeyPressed>()) {
                if (key->code == sf::Keyboard::Key::Num1) renderer.selectedRole = 0;
                if (key->code == sf::Keyboard::Key::Num2) renderer.selectedRole = 1;
                if (key->code == sf::Keyboard::Key::Num3) renderer.selectedRole = 2;
                if (key->code == sf::Keyboard::Key::Num4) renderer.selectedRole = 3;
                if (key->code == sf::Keyboard::Key::Num5) renderer.selectedRole = 4;
                if (key->code == sf::Keyboard::Key::Num6) renderer.selectedRole = 5;
                if (key->code == sf::Keyboard::Key::Num7) renderer.selectedRole = 6;
                if (key->code == sf::Keyboard::Key::Num8) renderer.selectedRole = 7;
                if (key->code == sf::Keyboard::Key::Num9) renderer.selectedRole = 8;

                if (key->code == sf::Keyboard::Key::Space)
                    en_pause = !en_pause;
            }

            if (auto* click = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (click->button == sf::Mouse::Button::Left) {
                    int idx = rendererGetClickedLemming(*click, equipe);
                    if (idx >= 0) {
                        Lemmings* lem = getLemmingAt(equipe, idx);
                        int roleIdx   = renderer.selectedRole;

                        if (lem && capacites[roleIdx].effectif > 0) {
                            if (roleIdx == 8) {
                                // Bombe : on met juste le timer, pas de changement de rôle
                                lem->bomb_timer = 5;
                                capacites[roleIdx].effectif--;
                            } else if (lem->role == 'L') {
                                lem->role = capacites[roleIdx].role;
                                capacites[roleIdx].effectif--;
                                P.ligne[lem->y][lem->x] = lem->role;
                            }
                        }
                    }
                }
            }
        }

        // --- UPDATE LOGIQUE ---
        if (!en_pause) {
            elapsed += clock.restart().asSeconds();
            while (elapsed >= tickInterval) {
                if (pas % 10 == 0 && nb_spawns < P.max_lemmings) {
                    faire_spawn(P, equipe);
                    nb_spawns++;
                }

                deplace_lemm(P, equipe);
                pas++;
                elapsed -= tickInterval;

                if (sauves >= P.objectif ||
                   (nb_lemmings == 0 && nb_spawns >= P.max_lemmings)) {
                    renderer.window.close();
                }
            }
        } else {
            clock.restart();
        }

        // --- RENDU ---
        rendererDraw(renderer, P, equipe, pas, P.objectif);
    }

    if (sauves >= P.objectif)
        std::cout << "VICTOIRE ! " << sauves << "/" << P.objectif << "\n";
    else
        std::cout << "DEFAITE... " << sauves << "/" << P.objectif << "\n";

    while (equipe != nullptr) faire_despawn(equipe);
    delete[] P.ligne;
    return 0;
}