// main.cpp
#include <iostream>
#include <string>
#include "structures.h"
#include "../include/ai.h"

int main() {
  std::string groupe;
    int numero;

    std::cout << "Choisis le groupe (a/b/c/d/i/k/m) : ";
    std::cin >> groupe;

    std::cout << "Choisis le numero du niveau (1/2) : ";
    std::cin >> numero;

    std::string levelFile = "../gpe_" + groupe + "_" + std::to_string(numero) + ".lem";

    std::cout << "Niveau choisi : " << levelFile << std::endl;

    std::cout << "1. Jouer moi-même, puis l'IA rejoue" << std::endl;
    std::cout << "2. Jouer moi-même seulement" << std::endl;
    std::cout << "3. IA seulement" << std::endl;
    std::cout << "4. IA calcule seulement (debug)" << std::endl;
    
    int choix;
    std::cin >> choix;

    if (choix == 1) {
        runManualGame(levelFile);   // tu joues d'abord
        std::cout << "\nMaintenant, l'IA va rejouer ce niveau..." << std::endl;
        return runAIGame(levelFile); // l'IA rejoue ensuite
    }
    else if (choix == 2) return runManualGame(levelFile);
    else if (choix == 3) return runAIGame(levelFile);
    else if (choix == 4) return runAIPlanningOnly(levelFile);

    return 0;
}
