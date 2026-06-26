#include <iostream>
#include <vector>
#include <queue>
#include <stack>
#include <chrono>
#include <fstream>
#include <string>
#include <sstream>
#include <algorithm>
#include <cmath>

using namespace std;
using namespace std::chrono;

const int INF = 1000000000; // umowna nieskonczonosc, zeby nie wywalilo overflowa

enum SearchStrategy { BFS, DFS, BEST };

struct Config {
    string filePath;
    SearchStrategy strategy;
    int maxTimeMinutes;
};

struct Node {
    vector<vector<int>> matrix;
    vector<int> path;
    int bound;
    int vertex;
    int level;

    // do priority_queue zeby sortowalo po najmniejszym boundzie
    bool operator>(const Node& other) const {
        return bound > other.bound;
    }
};

Config readConfig(const string& filename) {
    Config cfg;
    cfg.maxTimeMinutes = 15; // default
    cfg.strategy = BEST;

    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Blad: Nie mozna otworzyc config.txt!\n";
        exit(1);
    }

    string line;
    while (getline(file, line)) {
        if (line.find("FILE_PATH=") == 0) cfg.filePath = line.substr(10);
        else if (line.find("STRATEGY=") == 0) {
            string s = line.substr(9);
            if (s == "BFS") cfg.strategy = BFS;
            else if (s == "DFS") cfg.strategy = DFS;
            else cfg.strategy = BEST;
        }
        else if (line.find("MAX_TIME_MIN=") == 0) {
            cfg.maxTimeMinutes = stoi(line.substr(13));
        }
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
                else {
                    file >> dimension;
                }
            }
            if (word == "EDGE_WEIGHT_SECTION") {
                isCoord = false;
                break;
            }
            if (word == "NODE_COORD_SECTION") {
                isCoord = true; // plik z TSPLIB
                break;
            }
        } while (file >> word);
    }

    if (dimension <= 0) {
        cerr << "Blad: Zly wymiar macierzy!\n";
        exit(1);
    }

    vector<vector<int>> matrix(dimension, vector<int>(dimension));

    // jak plik ma wspolrzedne (np berlin52) to liczymy euklidesa
    if (isCoord) {
        vector<pair<double, double>> coords(dimension);
        for (int i = 0; i < dimension; i++) {
            int id;
            file >> id >> coords[i].first >> coords[i].second;
        }
        for (int i = 0; i < dimension; i++) {
            for (int j = 0; j < dimension; j++) {
                if (i == j) {
                    matrix[i][j] = INF;
                }
                else {
                    double dx = coords[i].first - coords[j].first;
                    double dy = coords[i].second - coords[j].second;
                    matrix[i][j] = (int)(round(sqrt(dx * dx + dy * dy))); // wg normy tsplib
                }
            }
        }
    }
    else {
        for (int i = 0; i < dimension; i++) {
            for (int j = 0; j < dimension; j++) {
                file >> matrix[i][j];
                // zastepujemy zera, ujemne i 9999 naszym INF
                if (i == j || matrix[i][j] < 0 || matrix[i][j] == 9999) {
                    matrix[i][j] = INF;
                }
            }
        }
    }
    return matrix;
}

int reduceMatrix(vector<vector<int>>& matrix) {
    int n = matrix.size();
    int reductionCost = 0;

    // redukcja wierszy
    for (int i = 0; i < n; i++) {
        int min_val = INF;
        for (int j = 0; j < n; j++) if (matrix[i][j] < min_val) min_val = matrix[i][j];
        if (min_val != INF && min_val > 0) {
            reductionCost += min_val;
            for (int j = 0; j < n; j++) if (matrix[i][j] != INF) matrix[i][j] -= min_val;
        }
    }

    // redukcja kolumn
    for (int j = 0; j < n; j++) {
        int min_val = INF;
        for (int i = 0; i < n; i++) if (matrix[i][j] < min_val) min_val = matrix[i][j];
        if (min_val != INF && min_val > 0) {
            reductionCost += min_val;
            for (int i = 0; i < n; i++) if (matrix[i][j] != INF) matrix[i][j] -= min_val;
        }
    }
    return reductionCost;
}

// heurystyka NN na start zeby znalezc jakiekolwiek gorne ograniczenie i ciac drzewo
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
        if (next_city == -1) return INF; // nie powinno wejsc w pelnym grafie
        cost += min_edge;
        current = next_city;
        bestPath.push_back(current);
        visited[current] = true;
    }
    cost += matrix[current][0];
    bestPath.push_back(0);
    return cost;
}

Node createChildNode(const Node& parent, int to) {
    Node child;
    child.matrix = parent.matrix;
    child.path = parent.path;
    child.path.push_back(to);
    child.level = parent.level + 1;
    child.vertex = to;

    int from = parent.vertex;
    int edge_cost = parent.matrix[from][to];
    int n = child.matrix.size();

    // wygaszamy wiersz i kolumne
    for (int k = 0; k < n; k++) {
        child.matrix[from][k] = INF;
        child.matrix[k][to] = INF;
    }
    child.matrix[to][0] = INF; // blokujemy wracanie przed czasem

    child.bound = parent.bound + edge_cost + reduceMatrix(child.matrix);
    return child;
}

void solveBranchAndBound(vector<vector<int>> initialMatrix, Config cfg) {
    int n = initialMatrix.size();
    vector<int> bestPath;
    int upperBound = getInitialUpperBound(initialMatrix, bestPath);
    cout << "Startowe UB (z NN): " << upperBound << "\n";

    queue<Node> queue_bfs;
    stack<Node> stack_dfs;
    priority_queue<Node, vector<Node>, greater<Node>> pq_best;

    Node root;
    root.matrix = initialMatrix;
    root.path.push_back(0);
    root.level = 1;
    root.vertex = 0;
    root.bound = reduceMatrix(root.matrix);

    if (cfg.strategy == BFS) queue_bfs.push(root);
    else if (cfg.strategy == DFS) stack_dfs.push(root);
    else pq_best.push(root);

    auto start_time = high_resolution_clock::now();
    long long iteracje = 0;

    while (true) {
        bool isEmpty = (cfg.strategy == BFS) ? queue_bfs.empty() :
            ((cfg.strategy == DFS) ? stack_dfs.empty() : pq_best.empty());
        if (isEmpty) break;

        iteracje++;
        // timer co 10k wezlow zeby nie zarzynac procesora ciaglym pobieraniem czasu
        if (iteracje % 10000 == 0) {
            auto current_time = high_resolution_clock::now();
            duration<double, std::milli> elapsed = current_time - start_time;
            if (elapsed.count() > cfg.maxTimeMinutes * 60.0 * 1000.0) {
                cout << "\n[!] TIMEOUT: Limit " << cfg.maxTimeMinutes << " min osiagniety.\n";
                break;
            }
        }

        Node current;
        if (cfg.strategy == BFS) { current = queue_bfs.front(); queue_bfs.pop(); }
        else if (cfg.strategy == DFS) { current = stack_dfs.top(); stack_dfs.pop(); }
        else { current = pq_best.top(); pq_best.pop(); }

        // odciecie galezii (pruning)
        if (current.bound >= upperBound) continue;

        // znalezlismy pelna trase
        if (current.level == n) {
            if (current.bound < upperBound) {
                upperBound = current.bound;
                bestPath = current.path;
                bestPath.push_back(0); // domykamy cykl
                cout << "-> Nowe UB: " << upperBound << "\n";
            }
            continue;
        }

        // rozgalezianie
        for (int i = 1; i < n; i++) {
            if (current.matrix[current.vertex][i] != INF) {
                Node child = createChildNode(current, i);
                if (child.bound < upperBound) {
                    if (cfg.strategy == BFS) queue_bfs.push(child);
                    else if (cfg.strategy == DFS) stack_dfs.push(child);
                    else pq_best.push(child);
                }
            }
        }
    }

    auto end_time = high_resolution_clock::now();
    duration<double, std::milli> time_span = end_time - start_time;

    cout << "\n=== WYNIK ===\n";
    cout << "Optimum: " << upperBound << "\n";
    cout << "Czas: " << time_span.count() << " ms\n";
    cout << "Trasa: ";
    for (int v : bestPath) cout << v << " ";
    cout << "\n";
}

int main() {
    cout << "--- Branch and Bound (TSP) ---\n";
    Config cfg = readConfig("config.txt");

    string stratName = (cfg.strategy == BFS) ? "BFS" : (cfg.strategy == DFS) ? "DFS" : "BEST-FS";
    cout << "Plik: " << cfg.filePath << "\nStrategia: " << stratName << "\nLimit: " << cfg.maxTimeMinutes << " min\n\n";

    vector<vector<int>> matrix = loadMatrix(cfg.filePath);
    solveBranchAndBound(matrix, cfg);

    cout << "\nNacisnij klawisz ENTER, aby zakonczyc program...";
    cin.get(); // Czeka na enter, blokujac natychmiastowe zamkniecie konsoli

    return 0;
}