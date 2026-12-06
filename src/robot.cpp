#include "../includes/robot.h"
#include <algorithm>
#include <cstdlib>

Robot::Robot(uint8_t id)
    : _Map(3, 3)
{
    _RobotID = id;

    _Position[0] = 1;
    _Position[1] = 1;

    _StartPoint[0] = 1;
    _StartPoint[1] = 1;

    _VictimCount = 0;

    for (uint8_t i = 0; i < 3; i++)
        for (uint8_t j = 0; j < 3; j++)
            _Map.SetCaseType(i, j, UNKNOWN_ID);
    _Map.SetCaseType(_Position, ROBOT_BASE_ID + id);
}

void Robot::ExtendMap(uint8_t direction)
{
    switch (direction)
    {
    case UP:
        _Map.ExtendMap(UP);
        _Position[1]++;
        _StartPoint[1]++;
        break;

    case RIGHT:
        _Map.ExtendMap(RIGHT);
        break;

    case DOWN:
        _Map.ExtendMap(DOWN);
        break;

    case LEFT:
        _Map.ExtendMap(LEFT);
        _Position[0]++;
        _StartPoint[0]++;
        break;
    }
}

void Robot::OptimizeFrontier()
{
    // uint8_t h = _Map.GetHeight() - 1;
    // uint8_t w = _Map.GetWidth() - 1;
    uint8_t adjUnknownCount;
    /*for (uint8_t i = 1; i < w; i++)
    {
        for (uint8_t j = 1; j < h; j++)
        {
            adjUnknownCount = 0;
            if (isFrontier(_Map.GetCaseType(i, j)))
            {
                if (_Map.GetCaseType(i - 1, j) == UNKNOWN_ID)
                    adjUnknownCount++;
                if (_Map.GetCaseType(i + 1, j) == UNKNOWN_ID)
                    adjUnknownCount++;
                if (_Map.GetCaseType(i, j - 1) == UNKNOWN_ID)
                    adjUnknownCount++;
                if (_Map.GetCaseType(i, j + 1) == UNKNOWN_ID)
                    adjUnknownCount++;

                if (adjUnknownCount == 0)
                    _Map.SetCaseType(i, j, removeFrontier(_Map.GetCaseType(i, j)));
            }
        }
    }*/

    auto mapGraph = _Map.GetMap().GetGraph();
    uint8_t w = _Map.GetWidth();
    uint8_t *pos = new uint8_t[2];

    auto frontierIte = mapGraph->begin();
    std::advance(frontierIte, w);

    auto endIte = mapGraph->begin();
    std::advance(endIte, w * (_Map.GetHeight() - 1));

    while (frontierIte < endIte)
    {
        frontierIte = std::find_if(frontierIte, endIte,
                                   [](const std::unique_ptr<Vertex> &v)
                                   { return isFrontier(v.get()->GetValue()); });

        if (frontierIte < endIte)
        {

            pos = _Map.GetCasePosition(static_cast<Case *>((*frontierIte).get()));
            if (pos[0] > 0 && pos[0] < w - 1)
            {

                adjUnknownCount = 0;
                if (_Map.GetCaseType(pos[0] - 1, pos[1]) == UNKNOWN_ID || (isFrontier(_Map.GetCaseType(pos[0] - 1, pos[1])) && _Map.GetDistance(pos[0] - 1, pos[1], pos[0], pos[1]) == INFINITY))
                    adjUnknownCount++;
                if (_Map.GetCaseType(pos[0] + 1, pos[1]) == UNKNOWN_ID || (isFrontier(_Map.GetCaseType(pos[0] + 1, pos[1])) && _Map.GetDistance(pos[0] + 1, pos[1], pos[0], pos[1]) == INFINITY))
                    adjUnknownCount++;
                if (_Map.GetCaseType(pos[0], pos[1] - 1) == UNKNOWN_ID || (isFrontier(_Map.GetCaseType(pos[0], pos[1] - 1)) && _Map.GetDistance(pos[0], pos[1] - 1, pos[0], pos[1]) == INFINITY))
                    adjUnknownCount++;
                if (_Map.GetCaseType(pos[0], pos[1] + 1) == UNKNOWN_ID || (isFrontier(_Map.GetCaseType(pos[0], pos[1] + 1)) && _Map.GetDistance(pos[0], pos[1] + 1, pos[0], pos[1]) == INFINITY))
                    adjUnknownCount++;

                if (adjUnknownCount == 0)
                    _Map.SetCaseType(pos[0], pos[1], removeFrontier(_Map.GetCaseType(pos[0], pos[1])));
            }
        }
        frontierIte++;
    }
}

bool Robot::Move(uint8_t direction)
{
    switch (direction)
    {
    case UP:
        if (_Map.GetCaseType(_Position[0], _Position[1] - 1) == WALL_ID)
            return 0;
        _Position[1]--;
        break;
    case RIGHT:
        if (_Map.GetCaseType(_Position[0] + 1, _Position[1]) == WALL_ID)
            return 0;
        _Position[0]++;
        break;
    case DOWN:
        if (_Map.GetCaseType(_Position[0], _Position[1] + 1) == WALL_ID)
            return 0;
        _Position[1]++;
        break;
    case LEFT:
        if (_Map.GetCaseType(_Position[0] - 1, _Position[1]) == WALL_ID)
            return 0;
        _Position[0]--;
        break;
    }

    _MoveCount++;

    return 1;
}

void Robot::FillMap(Map *map, uint8_t start_point_x, uint8_t start_point_y)
{
    if (isFrontier(_Map.GetCaseType(_Position)))
        _Map.SetCaseType(_Position, removeFrontier(_Map.GetCaseType(_Position)));

    if (_Map.GetCaseType(_Position) == ROOM_ID)
        _Map.GetCase(_Position)->IncrementVisits();;

    // Cases filling
    for (uint8_t i = 0; i < 3; i++)
        for (uint8_t j = 0; j < 3; j++)
        {
            if (removeFrontier(_Map.GetCaseType(_Position[0] + i - 1, _Position[1] + j - 1)) != map->GetCaseType(start_point_x - _StartPoint[0] + _Position[0] + i - 1,
                                                                                                     start_point_y - _StartPoint[1] + _Position[1] + j - 1))
            {
                _Map.SetCaseType(_Position[0] + i - 1, _Position[1] + j - 1,
                                 map->GetCaseType(start_point_x - _StartPoint[0] + _Position[0] + i - 1,
                                                  start_point_y - _StartPoint[1] + _Position[1] + j - 1));

                if (_Map.GetCaseType(_Position[0] + i - 1, _Position[1] + j - 1) == VICTIM_ID)
                {
                    _VictimCount++;
                    uint8_t *pos = new uint8_t[2];
                    pos[0] = _Position[0] + i - 1;
                    pos[1] = _Position[1] + j - 1;
                    _VictimPositions.push_back(pos);
                }
                if (_Map.GetCaseType(_Position[0] + i - 1, _Position[1] + j - 1) != WALL_ID)
                    _Map.SetCaseType(_Position[0] + i - 1, _Position[1] + j - 1, addFrontier(_Map.GetCaseType(_Position[0] + i - 1, _Position[1] + j - 1)));
            }
        }

    // Horizontal Edge filling
    uint8_t xc, yc;
    for (uint8_t i = 0; i < 2; i++)
        for (uint8_t j = 0; j < 3; j++)
        {
            xc = _Position[0] + i - 1;
            yc = _Position[1] + j - 1;
            if (_Map.GetDistance(xc, yc, xc + 1, yc) == INFINITY)
                _Map.AddNeighbour(xc, yc, xc + 1, yc, map->GetDistance(start_point_x - _StartPoint[0] + xc, start_point_y - _StartPoint[1] + yc, start_point_x - _StartPoint[0] + xc + 1, start_point_y - _StartPoint[1] + yc));

            if (_Map.GetDistance(xc, yc, xc + 1, yc) != map->GetDistance(start_point_x - _StartPoint[0] + xc,
                                                                         start_point_y - _StartPoint[1] + yc,
                                                                         start_point_x - _StartPoint[0] + xc + 1,
                                                                         start_point_y - _StartPoint[1] + yc))
                _Map.ModifyDistance(xc, yc, xc + 1, yc, map->GetDistance(start_point_x - _StartPoint[0] + xc, start_point_y - _StartPoint[1] + yc, start_point_x - _StartPoint[0] + xc + 1, start_point_y - _StartPoint[1] + yc));
        }

    // Vertical Edge filling
    for (uint8_t i = 0; i < 3; i++)
        for (uint8_t j = 0; j < 2; j++)
        {
            xc = _Position[0] + i - 1;
            yc = _Position[1] + j - 1;
            if (_Map.GetDistance(xc, yc, xc, yc + 1) == INFINITY)
                _Map.AddNeighbour(xc, yc, xc, yc + 1, map->GetDistance(start_point_x - _StartPoint[0] + xc, start_point_y - _StartPoint[1] + yc, start_point_x - _StartPoint[0] + xc, start_point_y - _StartPoint[1] + yc + 1));

            if (_Map.GetDistance(xc, yc, xc, yc + 1) != map->GetDistance(start_point_x - _StartPoint[0] + xc,
                                                                         start_point_y - _StartPoint[1] + yc,
                                                                         start_point_x - _StartPoint[0] + xc,
                                                                         start_point_y - _StartPoint[1] + yc + 1))
                _Map.ModifyDistance(xc, yc, xc, yc + 1, map->GetDistance(start_point_x - _StartPoint[0] + xc, start_point_y - _StartPoint[1] + yc, start_point_x - _StartPoint[0] + xc, start_point_y - _StartPoint[1] + yc + 1));
        }
}

bool Robot::FollowPath()
{
    if (_CurrentPath.empty())
        return 1;

    Move(_CurrentPath.front());
    _CurrentPath.erase(_CurrentPath.begin());
    return 0;
}

int Robot::ClosedRoom(Map *map)
{
    uint8_t sides = 0;
    int enclosedNum = 0;
    for (int i = 0; i < map->GetHeight(); i++)
    {
        for (int j = 0; j < map->GetWidth(); j++)
        {
            sides = 0;
            if (map->GetCaseType(i,j) == UNKNOWN_ID)
            {
                if(map->GetEnclosedState(i,j) == false){
                    for (int x = i; x < map->GetHeight(); x++)
                    {
                        if (map->GetCaseType(x,j) == WALL_ID)
                        {
                            sides++;
                            break;
                        }
                    }
                    for (int x = i; x > 0; x--)
                    {
                        if (map->GetCaseType(x,j) == WALL_ID)
                        {
                            sides++;
                            break;
                        }
                    }
                    for (int y = j; y < map->GetWidth(); y++)
                    {
                        if (map->GetCaseType(i,y) == WALL_ID)
                        {
                            sides++;
                            break;
                        }
                    }
                    for (int y = j; y < map->GetWidth(); y++)
                    {
                        if (map->GetCaseType(i,y) == WALL_ID)
                        {
                            sides++;
                            break;
                        }
                    }
                    if (sides == 4)
                    {
                        map->FloodEnclosed(i,j);
                        enclosedNum++;
                    }
                }
            }
        }
    }
    return enclosedNum;
}

void Robot::AnalyzeEnvironment(Map *map, uint8_t start_point_x, uint8_t start_point_y)
{
    if (_Position[0] == 0)
        ExtendMap(LEFT);
    else if (_Position[0] == _Map.GetWidth() - 1)
        ExtendMap(RIGHT);
    else if (_Position[1] == 0)
        ExtendMap(UP);
    else if (_Position[1] == _Map.GetHeight() - 1)
        ExtendMap(DOWN);

    FillMap(map, start_point_x, start_point_y);
    OptimizeFrontier();
}

void Robot::AnalyzeEnvironment(Map *map, uint8_t *start_point)
{
    AnalyzeEnvironment(map, start_point[0], start_point[1]);
}

Map *Robot::GetMap()
{
    return &_Map;
}

uint8_t *Robot::GetPosition()
{
    return _Position;
}

uint8_t *Robot::GetStartPoint()
{
    return _StartPoint;
}

uint8_t Robot::GetId(){
    return _RobotID;
}
uint8_t Robot::GetVictimCount()
{
    return _VictimCount;
}

const std::vector<const uint8_t *> *Robot::GetVictimPositions()
{
    return &_VictimPositions;
}


// ============================================================================
// Exploration : choix de la direction qui découvre le plus de cases
// (ajouté par Erwan, ne modifie rien au code existant)
// ============================================================================

// Convertit une direction (UP, RIGHT, DOWN, LEFT) en décalage (dx, dy)
void Robot::DirectionVector(uint8_t direction, int &dx, int &dy)
{
    dx = 0;
    dy = 0;
    switch (direction)
    {
    case UP:
        dy = -1;
        break;
    case RIGHT:
        dx = 1;
        break;
    case DOWN:
        dy = 1;
        break;
    case LEFT:
        dx = -1;
        break;
    }
}

// Lit une case de _Map sans risque.
// Hors de la carte = case pas encore vue -> UNKNOWN_ID
uint8_t Robot::GetCell(int x, int y)
{
    if (x < 0 || y < 0 || x >= (int)_Map.GetWidth() || y >= (int)_Map.GetHeight())
        return UNKNOWN_ID;
    return _Map.GetCaseType((uint8_t)x, (uint8_t)y);
}

// Nombre de cases inconnues qu'un pas dans cette direction révélerait
// -1 si la case voisine est un mur
int Robot::CountUnknown(uint8_t direction)
{
    int dx, dy;
    DirectionVector(direction, dx, dy);
    int x = _Position[0];
    int y = _Position[1];

    if (GetCell(x + dx, y + dy) == WALL_ID)
        return -1;

    int n = 0;
    for (int k = -1; k <= 1; k++)
    {
        int cx = x + 2 * dx + (dx == 0 ? k : 0);
        int cy = y + 2 * dy + (dy == 0 ? k : 0);
        if (GetCell(cx, cy) == UNKNOWN_ID)
            n++;
    }
    return n;
}

// Renvoie la direction qui découvre le plus de cases, ou NO_DIRECTION
uint8_t Robot::Check()
{
    const uint8_t ordre[4] = {DOWN, RIGHT, UP, LEFT}; // sud, est, nord, ouest
    uint8_t meilleure = NO_DIRECTION;
    int max = 0;

    for (uint8_t d : ordre)
    {
        int n = CountUnknown(d);
        if (n == 3)
            return d;
        if (n > max)
        {
            max = n;
            meilleure = d;
        }
    }
    return meilleure;
}

// ============================================================================
// A* (ajout Erwan) : implementation
// ============================================================================
/*
    A* adapté au projet Mapping-algorithm.

    Basé sur "a-star" de Damian Barczyński : https://github.com/daancode/a-star

    MIT License
    Copyright (c) 2018 Damian Barczyński

    Permission is hereby granted, free of charge, to any person obtaining a copy
    of this software and associated documentation files (the "Software"), to deal
    in the Software without restriction, including without limitation the rights
    to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
    copies of the Software, and to permit persons to whom the Software is
    furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included in all
    copies or substantial portions of the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
    OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
    SOFTWARE.

    Modifications par rapport à l'original :
      - lit les murs directement dans la carte du projet (Map) au lieu d'une liste
      - les cases MUR et INCONNUES sont infranchissables
      - 4 directions seulement (UP, RIGHT, DOWN, LEFT)
      - coût d'un pas = poids du passage entre les deux cases (GetDistance)
      - mode Dijkstra (H = 0) pour trouver la frontière la plus proche
      - renvoie la liste des directions à suivre, du départ vers l'arrivée
      - renvoie false si aucun chemin n'existe (l'original renvoyait un faux chemin)
      - à score égal, préfère la case la plus proche de l'arrivée
*/

AStar::Node::Node(Vec2i coordinates_, Node *parent_, uint8_t move_)
{
    parent = parent_;
    coordinates = coordinates_;
    move = move_;
    G = H = 0;
}

AStar::uint AStar::Node::getScore() const
{
    return G + H;
}

AStar::Generator::Generator(Map *map_)
{
    map = map_;
    // L'ordre n'a pas d'importance pour la longueur du chemin, seulement pour les égalités
    steps = {
        {UP, {0, -1}},
        {RIGHT, {1, 0}},
        {DOWN, {0, 1}},
        {LEFT, {-1, 0}},
    };
}

// A* : chemin le moins coûteux vers une case connue (retour au départ, victime...)
bool AStar::Generator::findPath(Vec2i source_, Vec2i target_, std::vector<uint8_t> &path_)
{
    path_.clear();

    // Déjà arrivé
    if (source_ == target_)
        return true;

    // Arrivée infranchissable : inutile de chercher
    if (detectCollision(target_))
        return false;

    return search(source_, &target_, path_, nullptr);
}

// Dijkstra : chemin vers la frontière utile la moins coûteuse à atteindre
bool AStar::Generator::findNearestFrontier(Vec2i source_, std::vector<uint8_t> &path_, Vec2i &target_)
{
    path_.clear();
    return search(source_, nullptr, path_, &target_);
}

bool AStar::Generator::search(Vec2i source_, const Vec2i *target_, std::vector<uint8_t> &path_, Vec2i *reached_)
{
    // target_ fourni : A* (H = Manhattan). Sinon : Dijkstra (H = 0)
    bool dijkstra = (target_ == nullptr);

    Node *current = nullptr;
    NodeSet openSet, closedSet;
    openSet.reserve(100);
    closedSet.reserve(100);

    Node *start = new Node(source_);
    start->H = dijkstra ? 0 : manhattan(source_, *target_);
    openSet.push_back(start);

    bool found = false;

    while (!openSet.empty())
    {
        // 1. Prendre la case de la liste ouverte avec le plus petit f = G + H
        //    (à égalité, celle qui a le plus petit H : la plus proche de l'arrivée)
        auto current_it = openSet.begin();
        current = *current_it;
        for (auto it = openSet.begin(); it != openSet.end(); it++)
        {
            Node *node = *it;
            if (node->getScore() < current->getScore() ||
                (node->getScore() == current->getScore() && node->H < current->H))
            {
                current = node;
                current_it = it;
            }
        }

        // 2. Arrivée atteinte
        //    A*       : la case développée est la cible
        //    Dijkstra : la case développée est une frontière utile (autre que le départ)
        bool arrive;
        if (dijkstra)
            arrive = !(current->coordinates == source_) && isUsefulFrontier(current->coordinates);
        else
            arrive = current->coordinates == *target_;

        if (arrive)
        {
            found = true;
            break;
        }

        // 3. La case passe de la liste ouverte à la liste fermée
        closedSet.push_back(current);
        openSet.erase(current_it);

        // 4. Examiner les 4 voisins
        for (const Step &step : steps)
        {
            Vec2i newCoordinates = current->coordinates + step.delta;
            if (detectCollision(newCoordinates) || findNodeOnList(closedSet, newCoordinates))
                continue;

            // Coût du pas = poids du passage entre les deux cases
            uint totalCost = current->G + stepCost(current->coordinates, newCoordinates);

            Node *successor = findNodeOnList(openSet, newCoordinates);
            if (successor == nullptr)
            {
                // Nouvelle case découverte
                successor = new Node(newCoordinates, current, step.dir);
                successor->G = totalCost;
                successor->H = dijkstra ? 0 : manhattan(newCoordinates, *target_);
                openSet.push_back(successor);
            }
            else if (totalCost < successor->G)
            {
                // Chemin moins coûteux trouvé vers une case déjà connue
                successor->parent = current;
                successor->move = step.dir;
                successor->G = totalCost;
            }
        }
    }

    // 5. Reconstruire le chemin en remontant les parents, puis le remettre dans l'ordre
    if (found)
    {
        if (reached_ != nullptr)
            *reached_ = current->coordinates;
        for (Node *n = current; n->parent != nullptr; n = n->parent)
            path_.push_back(n->move);
        std::reverse(path_.begin(), path_.end());
    }

    releaseNodes(openSet);
    releaseNodes(closedSet);

    return found;
}

// Poids du passage entre deux cases voisines, lu dans la carte du robot.
// GetDistance renvoie INFINITY (255) s'il n'y a pas de passage enregistré :
// on compte alors 1, car la génération des passages oublie la dernière
// ligne et la dernière colonne intérieures alors que Move() y laisse aller le robot.
AStar::uint AStar::Generator::stepCost(Vec2i from_, Vec2i to_)
{
    uint8_t poids = map->GetDistance((uint8_t)from_.x, (uint8_t)from_.y, (uint8_t)to_.x, (uint8_t)to_.y);
    // 0xFF = pas de passage (valeur de INFINITY dans cfg.h, écrite en dur pour ne pas
    // dépendre de l'ordre des #include : <cmath> redéfinit INFINITY en infini flottant)
    if (poids == 0xFF || poids == 0)
        return 1;
    return poids;
}

// Frontière utile : case marquée frontière, avec au moins une case inconnue
// (ou hors de la carte du robot) dans son champ de vision 3x3
bool AStar::Generator::isUsefulFrontier(Vec2i coordinates_)
{
    if (coordinates_.x < 0 || coordinates_.y < 0 ||
        coordinates_.x >= (int)map->GetWidth() || coordinates_.y >= (int)map->GetHeight())
        return false;

    // Résultat rangé dans une variable : la macro isFrontier n'a pas de parenthèses extérieures
    bool frontiere = isFrontier(map->GetCaseType((uint8_t)coordinates_.x, (uint8_t)coordinates_.y));
    if (!frontiere)
        return false;

    for (int dy = -1; dy <= 1; dy++)
    {
        for (int dx = -1; dx <= 1; dx++)
        {
            int x = coordinates_.x + dx;
            int y = coordinates_.y + dy;

            // Hors de la carte du robot : terrain jamais vu
            if (x < 0 || y < 0 || x >= (int)map->GetWidth() || y >= (int)map->GetHeight())
                return true;

            if (map->GetCaseType((uint8_t)x, (uint8_t)y) == UNKNOWN_ID)
                return true;
        }
    }
    return false;
}

AStar::Node *AStar::Generator::findNodeOnList(NodeSet &nodes_, Vec2i coordinates_)
{
    for (Node *node : nodes_)
        if (node->coordinates == coordinates_)
            return node;
    return nullptr;
}

void AStar::Generator::releaseNodes(NodeSet &nodes_)
{
    for (Node *node : nodes_)
        delete node;
    nodes_.clear();
}

bool AStar::Generator::detectCollision(Vec2i coordinates_)
{
    // Hors de la carte
    if (coordinates_.x < 0 || coordinates_.y < 0 ||
        coordinates_.x >= (int)map->GetWidth() || coordinates_.y >= (int)map->GetHeight())
        return true;

    // On retire le bit "frontière" pour ne garder que le type de la case
    uint8_t type = removeFrontier(map->GetCaseType((uint8_t)coordinates_.x, (uint8_t)coordinates_.y));
    return type == WALL_ID || type == UNKNOWN_ID;
}

AStar::uint AStar::manhattan(Vec2i source_, Vec2i target_)
{
    return std::abs(source_.x - target_.x) + std::abs(source_.y - target_.y);
}

// ============================================================================
// A* : chemin le plus court vers une case (ajout Erwan)
// FindPath etait declaree dans robot.h mais pas encore ecrite
// ============================================================================

// Cherche le chemin le plus court vers (x, y) dans la carte du robot
// Remplit _CurrentPath avec les directions a suivre
// Renvoie le nombre de pas, ou NO_PATH si la case est inaccessible
uint16_t Robot::FindPath(uint8_t x, uint8_t y)
{
    AStar::Generator generator(&_Map);
    std::vector<uint8_t> path;

    if (!generator.findPath({_Position[0], _Position[1]}, {x, y}, path))
        return NO_PATH;

    _CurrentPath = path;
    return path.size();
}

uint16_t Robot::FindPath(uint8_t *destination)
{
    return FindPath(destination[0], destination[1]);
}

bool Robot::GoTo(uint8_t x, uint8_t y)
{
    return FindPath(x, y) != NO_PATH;
}

bool Robot::HasPath()
{
    return !_CurrentPath.empty();
}

// ============================================================================
// Dijkstra : frontière la plus proche, en tenant compte des poids (ajout Erwan)
// FindNearestFrontier etait declaree dans robot.h mais pas encore ecrite
// ============================================================================

// Cherche la frontière utile la moins coûteuse à atteindre.
// Remplit _CurrentPath avec le chemin pour y aller.
// Renvoie sa position (tableau [x, y] à libérer avec delete[]), ou nullptr s'il n'y en a plus.
uint8_t *Robot::FindNearestFrontier()
{
    AStar::Generator generator(&_Map);
    std::vector<uint8_t> chemin;
    AStar::Vec2i frontiere;

    if (!generator.findNearestFrontier({_Position[0], _Position[1]}, chemin, frontiere))
        return nullptr;

    _CurrentPath = chemin;

    uint8_t *position = new uint8_t[2];
    position[0] = frontiere.x;
    position[1] = frontiere.y;
    return position;
}

bool Robot::GoToNearestFrontier()
{
    uint8_t *frontiere = FindNearestFrontier();
    if (frontiere == nullptr)
        return false;
    delete[] frontiere;
    return true;
}

// A* vers la base de départ du robot
bool Robot::ReturnToStart()
{
    return FindPath(_StartPoint) != NO_PATH;
}

bool Robot::IsUsefulFrontier(int x, int y)
{
    AStar::Generator generator(&_Map);
    return generator.isUsefulFrontier({x, y});
}

// ============================================================================
// Partage de carte entre deux robots (ajout Erwan)
// ============================================================================

// Les deux cartes n'ont pas la même origine : chacune commence en 3x3 autour
// de son robot et s'agrandit à sa façon. On passe par la vraie carte :
//   position réelle = départ réel - _StartPoint + position dans la carte du robot
int Robot::ReceiveMap(Robot &other, uint8_t *myStart, uint8_t *otherStart)
{
    Map &source = other._Map;
    int largeurSource = source.GetWidth();
    int hauteurSource = source.GetHeight();

    // 1. Zone connue de l'autre robot (dans sa carte)
    int minX = largeurSource, maxX = -1, minY = hauteurSource, maxY = -1;
    for (int y = 0; y < hauteurSource; y++)
        for (int x = 0; x < largeurSource; x++)
            if (removeFrontier(source.GetCaseType(x, y)) != UNKNOWN_ID)
            {
                minX = std::min(minX, x);
                maxX = std::max(maxX, x);
                minY = std::min(minY, y);
                maxY = std::max(maxY, y);
            }
    if (maxX < 0)
        return 0; // l'autre ne connaît rien

    // Décalage : case (x, y) de l'autre carte = case (x + dx, y + dy) de ma carte.
    // Il change quand ma carte s'agrandit vers la gauche ou le haut (_StartPoint bouge).
    int dx = (otherStart[0] - other._StartPoint[0]) - (myStart[0] - _StartPoint[0]);
    int dy = (otherStart[1] - other._StartPoint[1]) - (myStart[1] - _StartPoint[1]);

    // 2. Agrandir ma carte pour qu'elle contienne toute la zone connue de l'autre
    while (minX + dx < 0)
    {
        ExtendMap(LEFT);
        dx++;
    }
    while (maxX + dx >= _Map.GetWidth())
        ExtendMap(RIGHT);
    while (minY + dy < 0)
    {
        ExtendMap(UP);
        dy++;
    }
    while (maxY + dy >= _Map.GetHeight())
        ExtendMap(DOWN);

    // 3. Recopier les cases que je ne connais pas encore
    std::vector<AStar::Vec2i> apprises;
    for (int y = minY; y <= maxY; y++)
    {
        for (int x = minX; x <= maxX; x++)
        {
            uint8_t valeur = source.GetCaseType(x, y);
            uint8_t type = removeFrontier(valeur);

            // Inconnue chez l'autre, ou case occupée par un robot (sa vraie valeur n'est pas dans la carte)
            if (type == UNKNOWN_ID || type == ROBOT_ID)
                continue;

            int mx = x + dx, my = y + dy;
            if (_Map.GetCaseType(mx, my) != UNKNOWN_ID)
                continue; // je la connais déjà : je garde ma version

            _Map.SetCaseType(mx, my, valeur);
            apprises.push_back({mx, my});

            if (type == VICTIM_ID)
            {
                _VictimCount++;
                uint8_t *pos = new uint8_t[2];
                pos[0] = mx;
                pos[1] = my;
                _VictimPositions.push_back(pos);
            }
        }
    }

    // 4. Recopier les poids des passages (à droite et en bas de chaque case connue)
    for (int y = minY; y <= maxY; y++)
    {
        for (int x = minX; x <= maxX; x++)
        {
            if (removeFrontier(source.GetCaseType(x, y)) == UNKNOWN_ID)
                continue;
            int mx = x + dx, my = y + dy;

            if (x + 1 < largeurSource)
            {
                uint8_t poids = source.GetDistance(x, y, x + 1, y);
                if (poids != 0xFF && poids != 0 && _Map.GetDistance(mx, my, mx + 1, my) == 0xFF)
                    _Map.AddNeighbour(mx, my, mx + 1, my, poids);
            }
            if (y + 1 < hauteurSource)
            {
                uint8_t poids = source.GetDistance(x, y, x, y + 1);
                if (poids != 0xFF && poids != 0 && _Map.GetDistance(mx, my, mx, my + 1) == 0xFF)
                    _Map.AddNeighbour(mx, my, mx, my + 1, poids);
            }
        }
    }

    // 5. Une case apprise qui touche encore de l'inconnu devient frontière,
    //    pour que Dijkstra puisse la viser
    AStar::Generator generator(&_Map);
    for (const AStar::Vec2i &c : apprises)
    {
        uint8_t valeur = _Map.GetCaseType(c.x, c.y);
        bool frontiere = isFrontier(valeur);
        if (frontiere || removeFrontier(valeur) == WALL_ID)
            continue;

        bool toucheInconnu = false;
        for (int ey = -1; ey <= 1 && !toucheInconnu; ey++)
            for (int ex = -1; ex <= 1 && !toucheInconnu; ex++)
            {
                int x = c.x + ex, y = c.y + ey;
                if (x < 0 || y < 0 || x >= _Map.GetWidth() || y >= _Map.GetHeight() ||
                    _Map.GetCaseType(x, y) == UNKNOWN_ID)
                    toucheInconnu = true;
            }
        if (toucheInconnu)
            _Map.SetCaseType(c.x, c.y, addFrontier(valeur));
    }

    return apprises.size();
}

void Robot::ClearPath()
{
    _CurrentPath.clear();
}

// ============================================================================
// Stratégie "suivre la frontière" (ajout Erwan)
// Le robot ne marche que sur des cases frontières utiles voisines.
// ============================================================================
uint8_t Robot::FollowFrontier()
{
    AStar::Generator generator(&_Map);
    const uint8_t ordre[4] = {DOWN, RIGHT, UP, LEFT};

    uint8_t meilleure = NO_DIRECTION;
    int meilleurScore = -1;

    for (uint8_t d : ordre)
    {
        int dx, dy;
        DirectionVector(d, dx, dy);
        int x = _Position[0] + dx;
        int y = _Position[1] + dy;

        // La case voisine doit être une frontière utile (connue, pas un mur, avec de l'inconnu autour)
        if (!generator.isUsefulFrontier({x, y}))
            continue;

        // Tout droit : on continue le long de la frontière sans hésiter
        if (d == _LastDirection)
        {
            meilleure = d;
            break;
        }

        // Sinon, la frontière voisine qui découvre le plus de cases
        int score = CountUnknown(d);
        if (score > meilleurScore)
        {
            meilleurScore = score;
            meilleure = d;
        }
    }

    _LastDirection = meilleure;
    return meilleure;
}
