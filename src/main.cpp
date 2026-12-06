#include "../includes/map.h"
#include "../includes/mapReader.h"
#include "../includes/mapGenerator.h"
#include "../includes/robot.h"
#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include <cstdlib>

// ============================================================================
// Fonctions d'exploration (ajout Erwan)
// ============================================================================

// Nombre de cases inconnues restantes dans la carte du robot
int CompterInconnues(Robot &robot)
{
    Map *carte = robot.GetMap();
    int n = 0;
    for (int y = 0; y < carte->GetHeight(); y++)
        for (int x = 0; x < carte->GetWidth(); x++)
            if (carte->GetCaseType(x, y) == UNKNOWN_ID)
                n++;
    return n;
}

// Nombre de frontières qui ont encore quelque chose à découvrir
int CompterFrontieresUtiles(Robot &robot)
{
    Map *carte = robot.GetMap();
    int n = 0;
    for (int y = 0; y < carte->GetHeight(); y++)
        for (int x = 0; x < carte->GetWidth(); x++)
            if (robot.IsUsefulFrontier(x, y))
                n++;
    return n;
}

// Poids du passage entre deux cases voisines de la carte du robot
// (1 s'il n'y a pas de passage enregistré, comme dans l'A*)
// On compare à 0xFF et pas à INFINITY : dans main.cpp, <cmath> (inclus par mapGenerator.h)
// remplace le INFINITY de cfg.h (0xff) par l'infini des float, et le test serait toujours faux.
int PoidsPas(Robot &robot, int x1, int y1, int x2, int y2)
{
    int poids = robot.GetMap()->GetDistance(x1, y1, x2, y2);
    if (poids == 0xFF || poids == 0)
        return 1;
    return poids;
}

// Stratégie locale d'exploration (choisie au lancement)
enum Strategie
{
    CHECK,    // direction qui découvre le plus de cases
    FRONTIERE // marcher sur les cases frontières voisines
};
Strategie strategie = CHECK;

// Les trois phases de la mission d'un robot
enum Phase
{
    EXPLORATION, // Check() puis Dijkstra vers la frontière la plus proche
    RETOUR,      // A* vers la base de départ
    FINI         // revenu à la base
};

// Ce qu'on suit pour chaque robot
struct Mission
{
    Phase phase = EXPLORATION;
    int pasCheck = 0;        // pas choisis par la stratégie locale (Check ou FollowFrontier)
    int pasDijkstra = 0;     // pas faits vers une frontière (chemin Dijkstra)
    int coutExploration = 0; // somme des poids des pas d'exploration
    int pasRetour = 0;       // pas faits pour revenir à la base (chemin A*)
    int coutRetour = 0;      // somme des poids des pas de retour
};

// Choisit le prochain mouvement selon la phase.
// Renvoie false si le robot n'a plus rien à faire.
//   parChemin = true  : suivre _CurrentPath (Dijkstra ou A*)
//   parChemin = false : suivre la direction d donnée par Check()
bool ChoisirMouvement(Robot &robot, Mission &mission, bool &parChemin, uint8_t &d)
{
    parChemin = robot.HasPath();
    if (parChemin)
        return true; // un chemin est en cours : on le continue

    if (mission.phase == RETOUR)
    {
        mission.phase = FINI; // chemin de retour terminé : le robot est à sa base
        return false;
    }

    // Exploration : d'abord la stratégie locale (Check ou suivi de frontière)
    d = (strategie == CHECK) ? robot.Check() : robot.FollowFrontier();
    if (d != Robot::NO_DIRECTION)
        return true;

    // Plus rien autour : Dijkstra vers la frontière utile la moins coûteuse
    if (robot.GoToNearestFrontier())
    {
        parChemin = true;
        return true;
    }

    // Plus aucune frontière utile : l'exploration est finie, A* vers la base
    mission.phase = RETOUR;
    if (robot.ReturnToStart() && robot.HasPath())
    {
        parChemin = true;
        return true;
    }

    mission.phase = FINI; // déjà sur la base (ou base inaccessible)
    return false;
}

// Fait faire un pas au robot
void FairePas(Robot &robot, Map *map, Case &temp, uint8_t *robotStart, Mission &mission)
{
    if (mission.phase == FINI)
        return;

    bool parChemin;
    uint8_t d = Robot::NO_DIRECTION;
    if (!ChoisirMouvement(robot, mission, parChemin, d))
        return;

    // 1. Quitter la case actuelle (fonction du collègue)
    RemoveDisplayedRobot(map, robot, temp, robotStart);

    // 2. Se déplacer, en notant la position avant et après pour le poids du pas
    int x1 = robot.GetPosition()[0], y1 = robot.GetPosition()[1];
    if (parChemin)
        robot.FollowPath(); // un mouvement du chemin Dijkstra ou A*
    else
        robot.Move(d);
    int x2 = robot.GetPosition()[0], y2 = robot.GetPosition()[1];

    if (x1 != x2 || y1 != y2)
    {
        int poids = PoidsPas(robot, x1, y1, x2, y2);
        if (mission.phase == RETOUR)
        {
            mission.pasRetour++;
            mission.coutRetour += poids;
        }
        else
        {
            if (parChemin)
                mission.pasDijkstra++;
            else
                mission.pasCheck++;
            mission.coutExploration += poids;
        }
    }

    // 3. Regarder autour, puis s'afficher sur la nouvelle case (fonctions du collègue)
    robot.AnalyzeEnvironment(map, robotStart);
    DisplayRobot(map, robot, temp, robotStart);
}

// Position d'un robot sur la vraie carte
void PositionReelle(Robot &robot, uint8_t *robotStart, int &x, int &y)
{
    x = robotStart[0] - robot.GetStartPoint()[0] + robot.GetPosition()[0];
    y = robotStart[1] - robot.GetStartPoint()[1] + robot.GetPosition()[1];
}

// Distance (en cases) à laquelle les robots peuvent se partager la carte.
// 1 = champ de vision 3x3 : ils doivent se voir. Une valeur plus grande simule une radio.
const int PORTEE_PARTAGE = 1;

// true si les deux robots se voient : l'un est dans le champ de vision de l'autre
bool SeVoient(Robot &r1, uint8_t *start1, Robot &r2, uint8_t *start2)
{
    int x1, y1, x2, y2;
    PositionReelle(r1, start1, x1, y1);
    PositionReelle(r2, start2, x2, y2);
    return std::abs(x1 - x2) <= PORTEE_PARTAGE && std::abs(y1 - y2) <= PORTEE_PARTAGE;
}

// Les deux robots échangent leurs cartes.
// Un robot en exploration oublie son chemin en cours : sa cible a pu être
// découverte par l'autre, il replanifie avec la carte commune.
// Renvoie le nombre total de cases apprises.
int PartagerCartes(Robot &r1, uint8_t *start1, Mission &m1, Robot &r2, uint8_t *start2, Mission &m2)
{
    int apprises = r1.ReceiveMap(r2, start1, start2) + r2.ReceiveMap(r1, start2, start1);
    if (apprises > 0)
    {
        if (m1.phase == EXPLORATION)
            r1.ClearPath();
        if (m2.phase == EXPLORATION)
            r2.ClearPath();
    }
    return apprises;
}

// Affiche le bilan d'un robot
void AfficherBilan(Robot &robot, Mission &mission, const char *nom)
{
    bool aLaBase = robot.GetPosition()[0] == robot.GetStartPoint()[0] &&
                   robot.GetPosition()[1] == robot.GetStartPoint()[1];

    std::cout << nom << std::endl;
    std::cout << "    exploration : " << mission.pasCheck + mission.pasDijkstra << " pas ("
              << mission.pasCheck << (strategie == CHECK ? " avec Check, " : " sur la frontiere, ")
              << mission.pasDijkstra << " avec Dijkstra), cout "
              << mission.coutExploration << std::endl;
    std::cout << "    retour a la base (A*) : " << mission.pasRetour << " pas, cout " << mission.coutRetour
              << (aLaBase ? ", robot a la base" : ", robot PAS a la base") << std::endl;
    std::cout << "    victimes trouvees : " << (int)robot.GetVictimCount()
              << " | frontieres utiles restantes : " << CompterFrontieresUtiles(robot)
              << " | cases inconnues restantes : " << CompterInconnues(robot) << std::endl;
}

// ============================================================================

int main(int argc, char **argv)
{
    // Help infos
    if (argv[1] == NULL || argv[1] == "-h" || argv[1] == "--help" || argv[1] == "help"){
        std::cout << "Usage : ./main <width> <height> [robot_speed] [seed] [robot_number] [strategie]" << std::endl;
        std::cout << "  robot_number : 1 ou 2 (2 par defaut)" << std::endl;
        std::cout << "  strategie    : check (par defaut) ou frontiere" << std::endl;
        std::cout << "  '-' a la place de robot_speed ou seed = valeur par defaut" << std::endl;
        return 0;
    }

    // Seed selection ('-' = aleatoire)
    if (argc > 4 && std::string(argv[4]) != "-")
        srand(std::stoi(argv[4]));
    else
        srand((unsigned)time(NULL));

    unsigned short robotSpeed = 100;
    if (argc > 3 && std::string(argv[3]) != "-")
        robotSpeed = std::stoi(argv[3]);

    // Nombre de robots (ajout Erwan) : 1 ou 2
    int nbRobots = 2;
    if (argc > 5)
        nbRobots = std::stoi(argv[5]);
    if (nbRobots < 1)
        nbRobots = 1;
    if (nbRobots > 2)
        nbRobots = 2;
    bool deuxRobots = (nbRobots == 2);

    // Stratégie locale (ajout Erwan) : check ou frontiere
    if (argc > 6 && std::string(argv[6]) == "frontiere")
        strategie = FRONTIERE;

    ClearConsole();


    // Map generation
    int w = std::stoi(argv[1]) , h = std::stoi(argv[2]);
    std::unique_ptr<Map> map = generateMap(w, h);

    Case c(10);

    std::cout << (int)c.GetVisitedCount() << std::endl;
    std::cout << (int)map->GetCase(3, 3)->GetVisitedCount() << std::endl;
    std::cout << (int)map->GetCase(3, 3)->GetValue() << std::endl;

    // Display map
    DisplayMapSVG(map.get());

    // TESTS ****************************************************************************************
    Robot robot1 = Robot(0);
    Robot robot2 = Robot(1);
    uint8_t* robot1Start = findStart(map.get(), 0);
    uint8_t* robot2Start = findStart(map.get(), 1);

    std::cout << (int)map->GetCaseType(robot1Start[0], robot1Start[1]) << std::endl;
    std::cout << (int)map->GetCaseType(robot2Start[0], robot2Start[1]) << std::endl;

    std::cout << "robot1 start : x : " << (int)robot1Start[0] << "\ty : " << (int)robot1Start[1] << std::endl;
    if (deuxRobots)
        std::cout << "robot2 start : x : " << (int)robot2Start[0] << "\ty : " << (int)robot2Start[1] << std::endl;
    robot1.AnalyzeEnvironment(map.get(), robot1Start);
    if (deuxRobots)
        robot2.AnalyzeEnvironment(map.get(), robot2Start);


    Case temp1, temp2;

    DisplayRobot(map.get(), robot1, temp1, robot1Start);
    if (deuxRobots)
        DisplayRobot(map.get(), robot2, temp2, robot2Start);

    DisplayMap(robot1.GetMap());
    std::cout << std::endl << std::endl;
    if (deuxRobots)
    {
        DisplayMap(robot2.GetMap());
        std::cout << std::endl;
    }


    std::cin.ignore();
    ClearConsole();

    // --- Mission des robots (ajout Erwan) ---
    // Exploration : Check(), puis Dijkstra vers la frontière la plus proche
    // Retour      : A* vers la base de départ
    const int MAX_TOURS = 3000; // sécurité contre une boucle infinie
    Mission mission1, mission2;
    if (!deuxRobots)
        mission2.phase = FINI; // le robot 2 ne participe pas
    int tour = 0;
    int nbPartages = 0, premierPartage = 0, casesPartagees = 0;

    while (tour < MAX_TOURS && !(mission1.phase == FINI && mission2.phase == FINI))
    {
        // Chaque robot fait un pas à son tour
        FairePas(robot1, map.get(), temp1, robot1Start, mission1);
        if (deuxRobots)
            FairePas(robot2, map.get(), temp2, robot2Start, mission2);
        tour++;

        // Quand les robots se voient, ils se partagent leurs cartes
        if (deuxRobots && SeVoient(robot1, robot1Start, robot2, robot2Start))
        {
            int apprises = PartagerCartes(robot1, robot1Start, mission1, robot2, robot2Start, mission2);
            if (apprises > 0)
            {
                nbPartages++;
                casesPartagees += apprises;
                if (premierPartage == 0)
                    premierPartage = tour;
            }
        }

        // Affichage (comme le collègue)
        gotoxy(0, 0);
        DisplayMapSVG(map.get());
        PrintEmptyLine(2);
        DisplayMapSVG(robot1.GetMap());
        if (deuxRobots)
        {
            PrintEmptyLine(2);
            DisplayMapSVG(robot2.GetMap());
        }
        std::cout << "Tour " << tour << "      " << std::endl;

        std::this_thread::sleep_for(std::chrono::milliseconds(robotSpeed));
    }

    // Bilan
    ClearConsole();
    DisplayMapSVG(map.get());
    std::cout << std::endl;
    DisplayMapSVG(robot1.GetMap());
    if (deuxRobots)
    {
        std::cout << std::endl << std::endl;
        DisplayMapSVG(robot2.GetMap());
    }

    std::cout << std::endl << "Fin apres " << tour << " tours (" << nbRobots << " robot" << (deuxRobots ? "s" : "")
              << ", strategie " << (strategie == CHECK ? "check" : "frontiere") << ")";
    if (tour >= MAX_TOURS)
        std::cout << " (limite de " << MAX_TOURS << " tours atteinte)";
    std::cout << std::endl;
    if (deuxRobots)
    {
        if (nbPartages > 0)
            std::cout << "Partages de carte : " << nbPartages << " (premier au tour " << premierPartage
                      << "), " << casesPartagees << " cases apprises au total" << std::endl;
        else
            std::cout << "Les robots ne se sont jamais vus : aucun partage de carte" << std::endl;
    }
    AfficherBilan(robot1, mission1, "Robot 1");
    if (deuxRobots)
        AfficherBilan(robot2, mission2, "Robot 2");

    /*
    // neighbours verification on case (2;2)
    auto n = map->GetNeighbours(2, 2);
    for (auto neighbour = n.get()->begin(); neighbour != n.get()->end(); neighbour++){
        uint8_t* pos = map->GetCasePosition(*neighbour);
        std::cout << "x : " << (int)pos[0] << " y : " << (int)pos[1] << std::endl;
        std::cout << (int)vToC(map->GetCase(2, 2))->GetEdgeWeight(*neighbour) << std::endl;
    }*/

    return 0;
}
