#include <iostream>
#include <vector>
#include <chrono>
#include <fstream>
#include <string>
#include <sstream>
#include <algorithm>
#include <cmath>
#include <random>

using namespace std;
using namespace std::chrono;

const int INF = 1000000000;

struct Config {
    string filePath;
    int maxTimeMinutes;
    int tabuTenure;
    bool useUB;
    string neighborhoodType;
    bool useAspiration; 
};

Config readConfig(const string& filename) {
    Config cfg;
    cfg.maxTimeMinutes = 15;
    cfg.tabuTenure = 15;
    cfg.useUB = true;
    cfg.neighborhoodType = "INVERT";
    cfg.useAspiration = true; 

    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Blad: Nie mozna otworzyc config.txt!\n";
        exit(1);
    }

    string line;
    while (getline(file, line)) {
        if (line.back() == '\r') line.pop_back();

        if (line.find("FILE_PATH=") == 0) cfg.filePath = line.substr(10);
        else if (line.find("MAX_TIME_MIN=") == 0) cfg.maxTimeMinutes = stoi(line.substr(13));
        else if (line.find("TABU_TENURE=") == 0) cfg.tabuTenure = stoi(line.substr(12));
        else if (line.find("USE_UB=") == 0) cfg.useUB = (stoi(line.substr(7)) != 0);
        else if (line.find("NEIGHBORHOOD=") == 0) cfg.neighborhoodType = line.substr(13);
        else if (line.find("USE_ASPIRATION=") == 0) cfg.useAspiration = (stoi(line.substr(15)) != 0); // <--- WCZYTYWANIE
    }
    return cfg;
}

vector<vector<int>> loadMatrix(const string& filename) {
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Blad: Nie mozna otworzyc danych: " << filename << "\n";
        exit(1);
    }

    string word;
    int dimension = 0;
    bool isCoord = false;

    file >> word;
    if (isdigit(word[0])) {
        dimension = stoi(word);
    }
    else {
        do {
            if (word == "DIMENSION:" || word == "DIMENSION") {
                if (word == "DIMENSION") {
                    string colon; file >> colon;
                    if (colon == ":") file >> dimension;
                    else dimension = stoi(colon);
                }
                else file >> dimension;
            }
            if (word == "EDGE_WEIGHT_SECTION") { isCoord = false; break; }
            if (word == "NODE_COORD_SECTION") { isCoord = true; break; }
        } while (file >> word);
    }

    if (dimension <= 0) exit(1);
    vector<vector<int>> matrix(dimension, vector<int>(dimension));

    if (isCoord) {
        vector<pair<double, double>> coords(dimension);
        for (int i = 0; i < dimension; i++) {
            int id; file >> id >> coords[i].first >> coords[i].second;
        }
        for (int i = 0; i < dimension; i++) {
            for (int j = 0; j < dimension; j++) {
                if (i == j) matrix[i][j] = INF;
                else {
                    double dx = coords[i].first - coords[j].first;
                    double dy = coords[i].second - coords[j].second;
                    matrix[i][j] = (int)(round(sqrt(dx * dx + dy * dy)));
                }
            }
        }
    }
    else {
        for (int i = 0; i < dimension; i++) {
            for (int j = 0; j < dimension; j++) {
                file >> matrix[i][j];
                if (i == j || matrix[i][j] < 0 || matrix[i][j] == 9999) matrix[i][j] = INF;
            }
        }
    }
    return matrix;
}

int calculatePathCost(const vector<vector<int>>& matrix, const vector<int>& path) {
    int cost = 0;
    for (size_t i = 0; i < path.size() - 1; i++) cost += matrix[path[i]][path[i + 1]];
    return cost;
}

int getInitialUpperBound(const vector<vector<int>>& matrix, vector<int>& bestPath) {
    int n = matrix.size();
    vector<bool> visited(n, false);
    bestPath.push_back(0);
    visited[0] = true;
    int current = 0, cost = 0;

    for (int i = 1; i < n; i++) {
        int next_city = -1;
        int min_edge = INF;
        for (int j = 0; j < n; j++) {
            if (!visited[j] && matrix[current][j] < min_edge) {
                min_edge = matrix[current][j];
                next_city = j;
            }
        }
        if (next_city == -1) return INF;
        cost += min_edge;
        current = next_city;
        bestPath.push_back(current);
        visited[current] = true;
    }
    cost += matrix[current][0];
    bestPath.push_back(0);
    return cost;
}

void solveTabuSearch(const vector<vector<int>>& matrix, const Config& cfg) {
    int n = matrix.size();
    vector<int> currentPath;
    int currentCost = 0;

    if (cfg.useUB) {
        currentCost = getInitialUpperBound(matrix, currentPath);
        cout << "[START] Uzyto heurystyki NN. Koszt startowy: " << currentCost << "\n";
    }
    else {
        for (int i = 0; i < n; i++) currentPath.push_back(i);
        currentPath.push_back(0);
        currentCost = calculatePathCost(matrix, currentPath);
        cout << "[START] Losowa sekwencja. Koszt startowy: " << currentCost << "\n";
    }

    vector<int> bestGlobalPath = currentPath;
    int bestGlobalCost = currentCost;

    // HYBRYDOWA PAMIĘĆ TABU
    vector<vector<int>> tabuList2D(n, vector<int>(n, 0)); // Dla INVERT / SWAP
    vector<int> tabuList1D(n, 0);                         // Dla INSERT

    auto start_time = high_resolution_clock::now();
    long long iter = 0;
    long long iterWithoutImprovement = 0;

    random_device rd;
    mt19937 rng(rd());
    uniform_int_distribution<int> dist(1, n - 1);

    cout << "\n--- Rozpoczeto Tabu Search (" << cfg.neighborhoodType << ") ---\n";
    cout << "Kryterium Aspiracji: " << (cfg.useAspiration ? "Wlaczone" : "Wylaczone") << "\n\n";

    while (true) {
        iter++;
        if (iter % 100 == 0) {
            auto current_time = high_resolution_clock::now();
            if (duration<double, std::milli>(current_time - start_time).count() > cfg.maxTimeMinutes * 60000.0) {
                cout << "\n[!] TIMEOUT.\n"; break;
            }
        }

        if (iterWithoutImprovement > 50000) {
            cout << "\n[!] STOP: Brak poprawy przez 50k iteracji.\n"; break;
        }

        int bestNeighborCost = INF;
        vector<int> bestNeighborPath;
        int bestMoveCity1 = -1, bestMoveCity2 = -1;

        vector<pair<int, int>> moves;
        if (n <= 100) {
            if (cfg.neighborhoodType == "INSERT") {
                for (int i = 1; i < n; i++) {
                    for (int j = 1; j < n; j++) {
                        if (i != j) moves.push_back({ i, j });
                    }
                }
            }
            else {
                for (int i = 1; i < n - 1; i++) {
                    for (int j = i + 1; j < n; j++) moves.push_back({ i, j });
                }
            }
        }
        else {
            for (int k = 0; k < 1500; k++) {
                int r1 = dist(rng), r2 = dist(rng);
                if (r1 != r2) moves.push_back({ r1, r2 });
            }
        }

        for (auto& move : moves) {
            int i = move.first;
            int j = move.second;
            vector<int> neighbor = currentPath;

            int city1 = currentPath[i];
            int city2 = currentPath[j];
            bool isTabu = false;

            if (cfg.neighborhoodType == "SWAP") {
                swap(neighbor[i], neighbor[j]);
                isTabu = (tabuList2D[min(city1, city2)][max(city1, city2)] >= iter);
            }
            else if (cfg.neighborhoodType == "INSERT") {
                int city = neighbor[i];
                neighbor.erase(neighbor.begin() + i);
                neighbor.insert(neighbor.begin() + j, city);
                isTabu = (tabuList1D[city1] >= iter);
            }
            else { // INVERT
                int left = min(i, j);
                int right = max(i, j);
                reverse(neighbor.begin() + left, neighbor.begin() + right + 1);
                isTabu = (tabuList2D[min(city1, city2)][max(city1, city2)] >= iter);
            }

            int cost = calculatePathCost(matrix, neighbor);

            
            bool aspiration = false;
            if (cfg.useAspiration) {
                aspiration = (cost < bestGlobalCost);
            }

            if (!isTabu || aspiration) {
                if (cost < bestNeighborCost) {
                    bestNeighborCost = cost;
                    bestNeighborPath = neighbor;
                    bestMoveCity1 = city1;
                    bestMoveCity2 = city2;
                }
            }
        }

        if (bestMoveCity1 != -1) {
            currentPath = bestNeighborPath;
            currentCost = bestNeighborCost;

            // AKTUALIZACJA PAMIĘCI
            if (cfg.neighborhoodType == "INSERT") {
                tabuList1D[bestMoveCity1] = iter + cfg.tabuTenure;
            }
            else {
                tabuList2D[min(bestMoveCity1, bestMoveCity2)][max(bestMoveCity1, bestMoveCity2)] = iter + cfg.tabuTenure;
            }

            if (currentCost < bestGlobalCost) {
                bestGlobalCost = currentCost;
                bestGlobalPath = currentPath;
                iterWithoutImprovement = 0;
                auto current_time = high_resolution_clock::now();
                cout << "Iteracja: " << iter << " | Czas: " << duration<double>(current_time - start_time).count() << "s | Nowy Koszt: " << bestGlobalCost << "\n";
            }
            else {
                iterWithoutImprovement++;
            }
        }
        else {
            iter += cfg.tabuTenure; // Odblokowanie w razie zakleszczenia
        }
    }

    cout << "\n=== WYNIKI TABU SEARCH ===\n";
    cout << "Optimum: " << bestGlobalCost << "\n";
    cout << "Czas: " << duration<double, std::milli>(high_resolution_clock::now() - start_time).count() << " ms\n";
}

int main() {
    Config cfg = readConfig("config.txt");
    cout << "Plik: " << cfg.filePath << " | Limit: " << cfg.maxTimeMinutes << " min | Kadencja: " << cfg.tabuTenure << "\n";
    vector<vector<int>> matrix = loadMatrix(cfg.filePath);
    solveTabuSearch(matrix, cfg);
    cout << "\nNacisnij ENTER aby zakonczyc...";
    cin.get(); return 0;
}