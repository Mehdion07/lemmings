#pragma once
#include <SFML/Graphics.hpp>
#include "structures.h"

const int CELL_SIZE = 20;

struct Renderer {
    sf::RenderWindow window;
    sf::Font         font;
    int selectedRole;
};

Renderer rendererCreate(const plat& p);
void rendererDraw(Renderer& r, const plat& p, const squad& equipe, int pas, int objectif);
int  rendererGetClickedLemming(const sf::Event::MouseButtonPressed& click, const squad& equipe);

// Sans static — fonction libre normale
Lemmings* getLemmingAt(squad& equipe, int index);