#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
#include <climits>
#include <chrono>
#include <random>
#include <cmath>
#include <sstream>

using namespace std;

struct Config {
    string algorithm;
    string filePath;
};

// Wczytywanie ustawien z pliku
Config readConfig(const string& configFileName) {
    Config config;
    ifstream file(configFileName);
    if (!file.is_open()) {
        cerr << "Blad: Nie mozna otworzyc pliku configu: " << configFileName << endl;
        exit(1);
    }

    string line;
    while (getline(file, line)) {
        // usuniecie znaku \r (Windows)
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        // ignorowanie komentarzy
        if (line.empty() || line[0] == '#') continue;

        size_t delimiterPos = line.find('=');
        if (delimiterPos != string::npos) {
            string key = line.substr(0, delimiterPos);
            string value = line.substr(delimiterPos + 1);

            // wywalenie ewentualnych spacji
            value.erase(remove(value.begin(), value.end(), ' '), value.end());

            if (key == "ALGORITHM") config.algorithm = value;
            else if (key == "FILE_PATH") config.filePath = value;
        }
    }
    return config;
}

// Ladowanie macierzy (obsluguje proste .txt i pliki TSPLIB)
vector<vector<int>> readData(const string& filePath) {
    ifstream file(filePath);
    if (!file.is_open()) {
        cerr << "Blad: Nie mozna otworzyc pliku z danymi: " << filePath << endl;
        exit(1);
    }

    string line;
    getline(file, line);
    file.clear();
    file.seekg(0);

    // zwykly plik txt z wymiarem w pierwszej linii
    if (line.find("NAME") == string::npos && line.find("TYPE") == string::npos && line.find("DIMENSION") == string::npos) {
        int n;
        file >> n;
        vector<vector<int>> matrix(n, vector<int>(n));
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < n; ++j) file >> matrix[i][j];
        }
        return matrix;
    }

    int dimension = 0;
    bool isEuc2D = false;
    bool isExplicit = false;

    // parsowanie naglowka TSPLIB
    while (getline(file, line)) {
        if (line.find("DIMENSION") != string::npos) {
            size_t colonPos = line.find(':');
            if (colonPos != string::npos) {
                dimension = stoi(line.substr(colonPos + 1));
            }
            else {
                stringstream ss(line); string dummy; ss >> dummy >> dimension;
            }
        }
        else if (line.find("EUC_2D") != string::npos) {
            isEuc2D = true;
        }
        else if (line.find("EXPLICIT") != string::npos) {
            isExplicit = true;
        }
        else if (line.find("NODE_COORD_SECTION") != string::npos || line.find("EDGE_WEIGHT_SECTION") != string::npos) {
            break;
        }
    }

    vector<vector<int>> matrix(dimension, vector<int>(dimension, 0));

    if (isEuc2D) {
        // liczenie dystansu euklidesowego ze wspolrzednych
        vector<pair<double, double>> coords(dimension);
        for (int i = 0; i < dimension; ++i) {
            int id; double x, y;
            file >> id >> x >> y;
            coords[i] = { x, y };
        }

        for (int i = 0; i < dimension; ++i) {
            for (int j = 0; j < dimension; ++j) {
                if (i == j) matrix[i][j] = 0;
                else {
                    double dx = coords[i].first - coords[j].first;
                    double dy = coords[i].second - coords[j].second;
                    matrix[i][j] = round(sqrt(dx * dx + dy * dy));
                }
            }
        }
    }
    else if (isExplicit) {
        for (int i = 0; i < dimension; ++i) {
            for (int j = 0; j < dimension; ++j) {
                file >> matrix[i][j];
            }
        }
    }
    else {
        cerr << "Blad: Brak wsparcia dla tego formatu TSPLIB" << endl;
        exit(1);
    }

    return matrix;
}

// --- ALGORYTMY ---

// Brute-Force
int bruteForceTSP(const vector<vector<int>>& matrix, vector<int>& bestPath) {
    int n = matrix.size();
    vector<int> vertices;

    for (int i = 1; i < n; ++i) {
        vertices.push_back(i);
    }

    int minPathCost = INT_MAX;
    vector<int> currentBestVertices;

    do {
        int currentPathCost = 0;
        int currentVertex = 0;

        for (int i = 0; i < vertices.size(); ++i) {
            currentPathCost += matrix[currentVertex][vertices[i]];
            currentVertex = vertices[i];
        }
        currentPathCost += matrix[currentVertex][0];

        if (currentPathCost < minPathCost) {
            minPathCost = currentPathCost;
            currentBestVertices = vertices;
        }

    } while (next_permutation(vertices.begin(), vertices.end()));

    bestPath = currentBestVertices;
    bestPath.insert(bestPath.begin(), 0);
    bestPath.push_back(0);

    return minPathCost;
}

// NN (Nearest Neighbour)
int nearestNeighbourTSP(const vector<vector<int>>& matrix, vector<int>& bestPath) {
    int n = matrix.size();
    vector<bool> visited(n, false);
    bestPath.clear();

    int currentVertex = 0;
    bestPath.push_back(currentVertex);
    visited[currentVertex] = true;

    int totalCost = 0;

    for (int step = 1; step < n; ++step) {
        int nextVertex = -1;
        int minEdgeCost = INT_MAX;

        for (int i = 0; i < n; ++i) {
            if (!visited[i] && matrix[currentVertex][i] < minEdgeCost) {
                minEdgeCost = matrix[currentVertex][i];
                nextVertex = i;
            }
        }

        bestPath.push_back(nextVertex);
        visited[nextVertex] = true;
        totalCost += minEdgeCost;
        currentVertex = nextVertex;
    }

    totalCost += matrix[currentVertex][0];
    bestPath.push_back(0);

    return totalCost;
}

// rekurencja do obslugi remisow wagowych w RNN
void rnn_branching(int currentVertex, const vector<vector<int>>& matrix, vector<bool>& visited,
    int currentCost, int nodesVisited, int& bestOverallCost,
    vector<int>& currentPath, vector<int>& bestOverallPath) {

    int n = matrix.size();

    if (nodesVisited == n) {
        int finalCost = currentCost + matrix[currentVertex][currentPath[0]];
        if (finalCost < bestOverallCost) {
            bestOverallCost = finalCost;
            bestOverallPath = currentPath;
            bestOverallPath.push_back(currentPath[0]);
        }
        return;
    }

    int minEdgeCost = INT_MAX;
    vector<int> nextVertices;

    for (int i = 0; i < n; ++i) {
        if (!visited[i]) {
            if (matrix[currentVertex][i] < minEdgeCost) {
                minEdgeCost = matrix[currentVertex][i];
                nextVertices.clear();
                nextVertices.push_back(i);
            }
            else if (matrix[currentVertex][i] == minEdgeCost) {
                // remis - dodajemy do sprawdzenia
                nextVertices.push_back(i);
            }
        }
    }

    // backtracking
    for (int nextV : nextVertices) {
        visited[nextV] = true;
        currentPath.push_back(nextV);

        rnn_branching(nextV, matrix, visited, currentCost + minEdgeCost,
            nodesVisited + 1, bestOverallCost, currentPath, bestOverallPath);

        visited[nextV] = false;
        currentPath.pop_back();
    }
}

// Repetitive Nearest Neighbour (RNN)
int repetitiveNearestNeighbourTSP(const vector<vector<int>>& matrix, vector<int>& bestPath) {
    int n = matrix.size();
    int globalBestCost = INT_MAX;
    vector<int> globalBestPath;

    // petla po wszystkich startowych
    for (int startVertex = 0; startVertex < n; ++startVertex) {
        vector<bool> visited(n, false);
        vector<int> currentPath;

        visited[startVertex] = true;
        currentPath.push_back(startVertex);

        int localBestCost = INT_MAX;
        vector<int> localBestPath;

        rnn_branching(startVertex, matrix, visited, 0, 1, localBestCost, currentPath, localBestPath);

        if (localBestCost < globalBestCost) {
            globalBestCost = localBestCost;
            globalBestPath = localBestPath;
        }
    }

    bestPath = globalBestPath;
    return globalBestCost;
}

// RAND (losowy)
int randomTSP(const vector<vector<int>>& matrix, vector<int>& bestPath, int iterations) {
    int n = matrix.size();
    vector<int> vertices;

    for (int i = 1; i < n; ++i) {
        vertices.push_back(i);
    }

    int minPathCost = INT_MAX;
    vector<int> currentBestVertices;

    random_device rd;
    mt19937 g(rd());

    for (int iter = 0; iter < iterations; ++iter) {
        shuffle(vertices.begin(), vertices.end(), g);

        int currentPathCost = 0;
        int currentVertex = 0;

        for (int i = 0; i < vertices.size(); ++i) {
            currentPathCost += matrix[currentVertex][vertices[i]];
            currentVertex = vertices[i];
        }
        currentPathCost += matrix[currentVertex][0];

        if (currentPathCost < minPathCost) {
            minPathCost = currentPathCost;
            currentBestVertices = vertices;
        }
    }

    bestPath = currentBestVertices;
    bestPath.insert(bestPath.begin(), 0);
    bestPath.push_back(0);

    return minPathCost;
}

// --- MAIN ---
int main() {
    Config config = readConfig("config.txt");
    cout << "--- START PROGRAMU ---" << endl;
    cout << "Tryb/algorytm: " << config.algorithm << endl;
    cout << "Plik z danymi: " << config.filePath << endl;

    vector<vector<int>> distanceMatrix = readData(config.filePath);
    int n = distanceMatrix.size();
    cout << "Rozmiar grafu: " << n << " wierzcholkow.\n" << endl;
    cout << "----------------------------------------\n";

    if (config.algorithm == "AUTO") {
        cout << "Pomiary automatyczne...\n";
        cout << "ALGORYTM\tKOSZT\tCZAS [ms]\n";
        cout << "----------------------------------------\n";

        if (n <= 15) {
            vector<int> path;
            auto start = chrono::high_resolution_clock::now();
            int cost = bruteForceTSP(distanceMatrix, path);
            auto end = chrono::high_resolution_clock::now();
            chrono::duration<double, std::milli> duration = end - start;
            cout << "Brute-Force\t" << cost << "\t" << duration.count() << "\n";
        }
        else {
            cout << "Brute-Force\tPOMINIETO (>15)\n";
        }

        vector<int> pathNN;
        auto startNN = chrono::high_resolution_clock::now();
        int costNN = nearestNeighbourTSP(distanceMatrix, pathNN);
        auto endNN = chrono::high_resolution_clock::now();
        chrono::duration<double, std::milli> durNN = endNN - startNN;
        cout << "NN\t\t" << costNN << "\t" << durNN.count() << "\n";

        vector<int> pathRNN;
        auto startRNN = chrono::high_resolution_clock::now();
        int costRNN = repetitiveNearestNeighbourTSP(distanceMatrix, pathRNN);
        auto endRNN = chrono::high_resolution_clock::now();
        chrono::duration<double, std::milli> durRNN = endRNN - startRNN;
        cout << "RNN\t\t" << costRNN << "\t" << durRNN.count() << "\n";

        vector<int> pathRAND;
        int iterations = 10000;
        auto startRAND = chrono::high_resolution_clock::now();
        int costRAND = randomTSP(distanceMatrix, pathRAND, iterations);
        auto endRAND = chrono::high_resolution_clock::now();
        chrono::duration<double, std::milli> durRAND = endRAND - startRAND;
        cout << "RAND (10k)\t" << costRAND << "\t" << durRAND.count() << "\n";
        cout << "----------------------------------------\n";
    }
    else if (config.algorithm == "BRUTE_FORCE") {
        cout << "Brute-Force..." << endl;
        if (n > 15) {
            cout << "Ostrzezenie: Dla n > 15 obliczenia moga potrwac bardzo dlugo." << endl;
        }
        vector<int> bestPath;
        auto startTime = chrono::high_resolution_clock::now();
        int optimalCost = bruteForceTSP(distanceMatrix, bestPath);
        auto endTime = chrono::high_resolution_clock::now();
        chrono::duration<double, std::milli> duration = endTime - startTime;

        cout << "Koszt: " << optimalCost << endl;
        cout << "Czas: " << duration.count() << " ms" << endl;
    }
    else if (config.algorithm == "NN") {
        cout << "NN..." << endl;
        vector<int> bestPath;
        auto startTime = chrono::high_resolution_clock::now();
        int nnCost = nearestNeighbourTSP(distanceMatrix, bestPath);
        auto endTime = chrono::high_resolution_clock::now();
        chrono::duration<double, std::milli> duration = endTime - startTime;

        cout << "Koszt NN: " << nnCost << endl;
        cout << "Czas NN: " << duration.count() << " ms" << endl;
    }
    else if (config.algorithm == "RNN") {
        cout << "RNN..." << endl;
        vector<int> bestPath;
        auto startTime = chrono::high_resolution_clock::now();
        int rnnCost = repetitiveNearestNeighbourTSP(distanceMatrix, bestPath);
        auto endTime = chrono::high_resolution_clock::now();
        chrono::duration<double, std::milli> duration = endTime - startTime;

        cout << "Koszt RNN: " << rnnCost << endl;
        cout << "Czas RNN: " << duration.count() << " ms" << endl;
    }
    else if (config.algorithm == "RAND") {
        cout << "RAND..." << endl;
        vector<int> bestPath;
        int iterations = 10000;
        auto startTime = chrono::high_resolution_clock::now();
        int randCost = randomTSP(distanceMatrix, bestPath, iterations);
        auto endTime = chrono::high_resolution_clock::now();
        chrono::duration<double, std::milli> duration = endTime - startTime;

        cout << "Koszt RAND: " << randCost << " (iteracje: " << iterations << ")" << endl;
        cout << "Czas RAND: " << duration.count() << " ms" << endl;
    }
    else {
        cout << "Blad: Nieznany algorytm w config.txt (AUTO, BRUTE_FORCE, NN, RNN, RAND)." << endl;
    }

    cout << "\nWcisnij dowolny klawisz, aby zakonczyc..." << endl;
    system("pause >nul");

    return 0;
}