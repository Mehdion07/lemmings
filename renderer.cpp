#include "renderer.h"
#include <string>

Renderer rendererCreate(const plat& p) {
    Renderer r;

    int winW = 0;
    for (int i = 0; i < p.nb_etages; i++)
        if ((int)p.ligne[i].size() > winW)
            winW = (int)p.ligne[i].size();

    int winH = p.nb_etages * CELL_SIZE + 70;

    r.window.create(
        sf::VideoMode({(unsigned int)(winW * CELL_SIZE), (unsigned int)winH}),
        "Lemmings"
    );
    r.window.setFramerateLimit(60);

    if (!r.font.openFromFile("../assets/arial.ttf")) {}

    r.selectedRole = 0;
    return r;
}

static sf::Color getColorForChar(char c) {
    // 'a'-'i' : destructible → marron chaud bien visible
    if (c >= 'a' && c <= 'i') {
        int shade = 100 + (c - 'a') * 12;
        return sf::Color(shade, (int)(shade * 0.6f), 20);
        // 'a' → (100, 60, 20)  marron
        // 'i' → (196, 117, 20) marron clair
    }

    // 'j'-'q' : indestructible → BLEU-GRIS froid, rien à voir avec le marron
    if (c >= 'j' && c <= 'q') {
        int v = 180 - (c - 'j') * 15;
        return sf::Color((int)(v * 0.7f), (int)(v * 0.8f), v);
        // 'j' → (126, 144, 180) bleu-gris clair
        // 'q' → (21,  24,  75)  bleu-gris très foncé
    }

    // 'r'-'z' : liquide → bleu vif à rouge
    if (c >= 'r' && c <= 'z') {
        int t = (c - 'r') * 28;
        return sf::Color(20 + t, 80, 220 - t);
    }
    // Switch APRÈS — pour les cas spéciaux seulement
    switch (c) {
        case '>': return sf::Color(180, 130, 70);
        case '<': return sf::Color(180, 130, 70);
        case '+': return sf::Color(110, 110, 110);
        case '-': return sf::Color(110, 110, 110);
        case '1': return sf::Color(255, 200, 0);
        case '2': return sf::Color(0,   220, 100);
        case 'L': return sf::Color(255, 255, 255);
        case 'B': return sf::Color(220, 0,   0);
        case 'C': return sf::Color(255, 140, 0);
        case 'P': return sf::Color(100, 180, 255);
        case 'E': return sf::Color(0,   255, 255);
        case 'F': return sf::Color(200, 0,   200);
        case 'G': return sf::Color(0,   200, 50);
        case 'M': return sf::Color(255, 100, 100);
        case 'O': return sf::Color(50,  50,  50);
        default:  return sf::Color::Transparent;
    }
}

// Retourne true si le caractère est un lemming (à ne pas dessiner dans la boucle grille)
static bool estCaractereL(char c) {
    return c == 'L' || c == 'B' || c == 'C' || c == 'P' ||
           c == 'E' || c == 'F' || c == 'G' || c == 'M' ||
           c == 'O' || c == 'x' || c == ' ';
}

void rendererDraw(Renderer& r, const plat& p, const squad& equipe, int pas, int objectif) {
    r.window.clear(sf::Color(20, 20, 40));

    sf::RectangleShape cell({(float)CELL_SIZE, (float)CELL_SIZE});

    // --- Dessin du plateau ---
    for (int y = 0; y < p.nb_etages; y++) {
        for (int x = 0; x < (int)p.ligne[y].size(); x++) {
            char c = p.ligne[y][x];
            if (estCaractereL(c)) continue;

            sf::Color color = getColorForChar(c);
            cell.setFillColor(color);
            cell.setOutlineThickness(0.f);
            cell.setPosition({(float)(x * CELL_SIZE), (float)(y * CELL_SIZE)});
            r.window.draw(cell);

            // Dessiner la forme des escaliers
            if (c == '>' || c == '<' || c == '+' || c == '-') {
                sf::Text fleche(r.font);
                fleche.setString(std::string(1, c));
                fleche.setCharacterSize(12);
                fleche.setFillColor(sf::Color::White);
                fleche.setPosition({
                    (float)(x * CELL_SIZE + 3),
                    (float)(y * CELL_SIZE + 2)
                });
                r.window.draw(fleche);
            }
        }
    }

    // --- Dessin des lemmings depuis la liste chaînée ---
    Lemmings* courant = equipe;
    while (courant != nullptr) {
        char c = courant->role;
        sf::Color color = getColorForChar(c);

        // Fond coloré
        cell.setFillColor(color);
        cell.setOutlineThickness(1.f);
        cell.setOutlineColor(sf::Color::Black);
        cell.setPosition({(float)(courant->x * CELL_SIZE), (float)(courant->y * CELL_SIZE)});
        r.window.draw(cell);

        // Lettre du rôle
        sf::Text lettre(r.font);
        lettre.setString(std::string(1, c));
        lettre.setCharacterSize(13);
        lettre.setFillColor(sf::Color::Black);
        lettre.setStyle(sf::Text::Bold);

        sf::FloatRect bounds = lettre.getLocalBounds();
        lettre.setPosition({
            courant->x * CELL_SIZE + (CELL_SIZE - bounds.size.x) / 2.f - bounds.position.x,
            courant->y * CELL_SIZE + (CELL_SIZE - bounds.size.y) / 2.f - bounds.position.y
        });
        r.window.draw(lettre);

        // Indicateur bombe : petit carré rouge clignotant si bomb_timer >= 0
        if (courant->bomb_timer >= 0) {
            sf::RectangleShape bombe({6.f, 6.f});
            bombe.setFillColor(sf::Color::Red);
            bombe.setPosition({
                (float)(courant->x * CELL_SIZE + CELL_SIZE - 7),
                (float)(courant->y * CELL_SIZE + 1)
            });
            r.window.draw(bombe);
        }

        courant = courant->suiv;
    }

    // --- UI en bas ---
    const char* nomsRoles[] = {
        "Normal", "Bloqueur", "Creuseur", "Parachute",
        "Escalier", "Foreur", "Grimpant", "Mineur", "Bombe"
    };

    sf::Text text(r.font);
    text.setCharacterSize(13);
    text.setFillColor(sf::Color::White);
    text.setString(
        "Pas: " + std::to_string(pas) +
        "  Objectif: " + std::to_string(objectif) +
        "  [1-9] Role: " + nomsRoles[r.selectedRole] +
        "  [ESPACE] Pause"
    );
    text.setPosition({5.f, (float)(p.nb_etages * CELL_SIZE + 5)});
    r.window.draw(text);

    // Stocks de compétences
    extern std::array<type_lemmings, 9> capacites;
    std::string stocks = "";
    for (int i = 1; i < 9; i++) {
        stocks += std::string(1, capacites[i].role) + ":"
               + std::to_string(capacites[i].effectif) + "  ";
    }
    text.setString(stocks);
    text.setPosition({5.f, (float)(p.nb_etages * CELL_SIZE + 28)});
    r.window.draw(text);

    r.window.display();
}

int rendererGetClickedLemming(const sf::Event::MouseButtonPressed& click,
                               const squad& equipe) {
    int mx = click.position.x / CELL_SIZE;
    int my = click.position.y / CELL_SIZE;

    int index = 0;
    Lemmings* courant = equipe;
    while (courant != nullptr) {
        if (courant->x == mx && courant->y == my)
            return index;
        courant = courant->suiv;
        index++;
    }
    return -1;
}

Lemmings* getLemmingAt(squad& equipe, int index) {
    Lemmings* courant = equipe;
    int i = 0;
    while (courant != nullptr) {
        if (i == index) return courant;
        courant = courant->suiv;
        i++;
    }
    return nullptr;
}