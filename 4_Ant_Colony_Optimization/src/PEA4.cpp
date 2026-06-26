#include <iostream>
#include <vector>
#include <chrono>
#include <fstream>
#include <string>
#include <sstream>
#include <algorithm>
#include <cmath>
#include <random>
#include <iomanip>

using namespace std;
using namespace std::chrono;

const int INF = 1000000000;

struct Config {
    string filePath;
    string csvPath;
    int maxTimeMinutes;
    double alpha;
    double beta;
    double rho;
    int antCount;
};

Config readConfig(const string& filename) {
    Config cfg;
    cfg.csvPath = "results.csv";
    cfg.maxTimeMinutes = 15;
    cfg.alpha = 1.0;
    cfg.beta = 2.0;
    cfg.rho = 0.5;
    cfg.antCount = 20;

    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Blad: Nie mozna otworzyc pliku konfiguracyjnego!\n";
        cout << "\nWcisnij Enter, aby zakonczyc...";
        cin.get();
        exit(1);
    }

    string line;
    while (getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;

        if (line.find("FILE_PATH=") == 0) cfg.filePath = line.substr(10);
        else if (line.find("CSV_PATH=") == 0) cfg.csvPath = line.substr(9);
        else if (line.find("MAX_TIME_MIN=") == 0) cfg.maxTimeMinutes = stoi(line.substr(13));
        else if (line.find("ALPHA=") == 0) cfg.alpha = stod(line.substr(6));
        else if (line.find("BETA=") == 0) cfg.beta = stod(line.substr(5));
        else if (line.find("RHO=") == 0) cfg.rho = stod(line.substr(4));
        else if (line.find("ANT_COUNT=") == 0) cfg.antCount = stoi(line.substr(10));
    }
    return cfg;
}

int getGeoDistance(double x1, double y1, double x2, double y2) {
    const double PI = 3.141592;

    auto toRadians = [PI](double x) {
        int deg = (int)x;
        double min = x - deg;
        return PI * (deg + 5.0 * min / 3.0) / 180.0;
        };

    double lat1 = toRadians(x1);
    double lon1 = toRadians(y1);
    double lat2 = toRadians(x2);
    double lon2 = toRadians(y2);

    const double RRR = 6378.388;
    double q1 = cos(lon1 - lon2);
    double q2 = cos(lat1 - lat2);
    double q3 = cos(lat1 + lat2);

    int dij = (int)(RRR * acos(0.5 * ((1.0 + q1) * q2 - (1.0 - q1) * q3)) + 1.0);
    return dij;
}

vector<vector<int>> loadMatrix(const string& filename, string& instanceName) {
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Blad: Nie mozna otworzyc danych: " << filename << "\n";
        cout << "\nWcisnij Enter, aby zakonczyc...";
        cin.get();
        exit(1);
    }

    size_t lastSlash = filename.find_last_of("/\\");
    instanceName = (lastSlash == string::npos) ? filename : filename.substr(lastSlash + 1);

    string word;
    int dimension = 0;
    bool isCoord = false;
    bool isGeo = false;

    while (file >> word) {
        if (word == "DIMENSION:" || word == "DIMENSION") {
            string nextWord; file >> nextWord;
            if (nextWord == ":") file >> dimension;
            else dimension = stoi(nextWord);
        }
        else if (word == "EDGE_WEIGHT_TYPE:" || word == "EDGE_WEIGHT_TYPE") {
            string type; file >> type;
            if (type == ":") file >> type;
            if (type == "GEO") isGeo = true;
        }
        else if (word == "EDGE_WEIGHT_SECTION") {
            isCoord = false;
            break;
        }
        else if (word == "NODE_COORD_SECTION") {
            isCoord = true;
            break;
        }
    }

    if (dimension <= 0) {
        cerr << "Blad parsowania wymiaru dla: " << filename << "\n";
        cout << "\nWcisnij Enter, aby zakonczyc...";
        cin.get();
        exit(1);
    }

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
                    if (isGeo) {
                        matrix[i][j] = getGeoDistance(coords[i].first, coords[i].second, coords[j].first, coords[j].second);
                    }
                    else {
                        double dx = coords[i].first - coords[j].first;
                        double dy = coords[i].second - coords[j].second;
                        matrix[i][j] = (int)(round(sqrt(dx * dx + dy * dy)));
                    }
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

void saveToCSV(const string& filename, const string& instance, int n, double timeSec, int bestCost, const Config& cfg) {
    ifstream checkFile(filename);
    bool writeHeader = !checkFile.is_open();
    checkFile.close();

    ofstream file(filename, ios::app);
    if (writeHeader) {
        file << "Instance,Dimension,Time[s],BestCost,Alpha,Beta,Rho,AntCount,MaxTimeMin\n";
    }
    file << instance << "," << n << "," << fixed << setprecision(3) << timeSec << ","
        << bestCost << "," << cfg.alpha << "," << cfg.beta << "," << cfg.rho << ","
        << cfg.antCount << "," << cfg.maxTimeMinutes << "\n";
}

void solveACO(const vector<vector<int>>& matrix, const Config& cfg, const string& instanceName) {
    int n = matrix.size();
    auto start_time = high_resolution_clock::now();

    vector<vector<double>> pheromone(n, vector<double>(n, 1.0));
    vector<vector<double>> heuristic(n, vector<double>(n, 0.0));

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            if (i != j && matrix[i][j] != INF) {
                heuristic[i][j] = pow(1.0 / matrix[i][j], cfg.beta);
            }
        }
    }

    int bestGlobalCost = INF;
    vector<int> bestGlobalPath;

    random_device rd;
    mt19937 rng(rd());
    uniform_real_distribution<double> distZeroOne(0.0, 1.0);
    uniform_int_distribution<int> distCity(0, n - 1);

    long long iter = 0;

    cout << "Rozpoczeto optymalizacje algorytmem mrowkowym (ACO)...\n";

    while (true) {
        iter++;
        auto current_time = high_resolution_clock::now();
        double elapsedSeconds = duration<double>(current_time - start_time).count();
        if (elapsedSeconds > cfg.maxTimeMinutes * 60.0) {
            break;
        }

        vector<vector<int>> antPaths(cfg.antCount);
        vector<int> antCosts(cfg.antCount, 0);

        for (int k = 0; k < cfg.antCount; k++) {
            vector<bool> visited(n, false);
            int currentCity = distCity(rng);
            antPaths[k].push_back(currentCity);
            visited[currentCity] = true;

            for (int step = 1; step < n; step++) {
                vector<double> probabilities(n, 0.0);
                double sumProbabilities = 0.0;

                for (int j = 0; j < n; j++) {
                    if (!visited[j] && matrix[currentCity][j] != INF) {
                        double tau = pow(pheromone[currentCity][j], cfg.alpha);
                        double eta = heuristic[currentCity][j];
                        probabilities[j] = tau * eta;
                        sumProbabilities += probabilities[j];
                    }
                }

                int nextCity = -1;
                if (sumProbabilities > 0.0) {
                    double r = distZeroOne(rng) * sumProbabilities;
                    double cumulative = 0.0;
                    for (int j = 0; j < n; j++) {
                        if (!visited[j]) {
                            cumulative += probabilities[j];
                            if (cumulative >= r) {
                                nextCity = j;
                                break;
                            }
                        }
                    }
                }

                if (nextCity == -1) {
                    int minEdge = INF;
                    for (int j = 0; j < n; j++) {
                        if (!visited[j] && matrix[currentCity][j] < minEdge) {
                            minEdge = matrix[currentCity][j];
                            nextCity = j;
                        }
                    }
                }

                antPaths[k].push_back(nextCity);
                visited[nextCity] = true;
                currentCity = nextCity;
            }
            antPaths[k].push_back(antPaths[k][0]);
            antCosts[k] = calculatePathCost(matrix, antPaths[k]);

            if (antCosts[k] < bestGlobalCost) {
                bestGlobalCost = antCosts[k];
                bestGlobalPath = antPaths[k];
                cout << "Iteracja: " << iter << " | Czas: " << fixed << setprecision(2) << elapsedSeconds
                    << "s | Nowy Koszt: " << bestGlobalCost << "\n";
            }
        }

        for (int i = 0; i < n; i++) {
            for (int j = 0; j < n; j++) {
                pheromone[i][j] *= (1.0 - cfg.rho);
            }
        }

        for (int k = 0; k < cfg.antCount; k++) {
            double q = 1.0;
            double deposit = q / antCosts[k];
            for (size_t step = 0; step < antPaths[k].size() - 1; step++) {
                int from = antPaths[k][step];
                int to = antPaths[k][step + 1];
                pheromone[from][to] += deposit;
                pheromone[to][from] += deposit;
            }
        }
    }

    double totalTimeSec = duration<double>(high_resolution_clock::now() - start_time).count();
    cout << "\n=== WYNIKI ACO ===\n";
    cout << "Instancja: " << instanceName << " (Rozmiar: " << n << ")\n";
    cout << "Optimum: " << bestGlobalCost << "\n";
    cout << "Czas calkowity: " << fixed << setprecision(3) << totalTimeSec << " s\n";

    saveToCSV(cfg.csvPath, instanceName, n, totalTimeSec, bestGlobalCost, cfg);
}

int main() {
    Config cfg = readConfig("config.txt");
    string instanceName;
    vector<vector<int>> matrix = loadMatrix(cfg.filePath, instanceName);

    cout << "Plik konfiguracyjny poprawny.\n";
    cout << "Parametry: ALPHA=" << cfg.alpha << " | BETA=" << cfg.beta
        << " | RHO=" << cfg.rho << " | MRÓWKI=" << cfg.antCount
        << " | LIMIT_CZASU=" << cfg.maxTimeMinutes << " min\n\n";

    solveACO(matrix, cfg, instanceName);

    cout << "\nWcisnij Enter, aby zakonczyc...";
    cin.get(); 
    return 0;
}