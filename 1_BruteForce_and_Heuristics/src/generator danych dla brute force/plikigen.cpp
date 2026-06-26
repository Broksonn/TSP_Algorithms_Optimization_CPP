#include <iostream>
#include <fstream>
#include <vector>
#include <random>
#include <string>

using namespace std;

void generateInstance(int n, bool isSymmetric, const string& filename) {
    ofstream file(filename);
    if (!file.is_open()) {
        cerr << "Blad tworzenia pliku: " << filename << endl;
        return;
    }

    file << n << "\n";
    vector<vector<int>> matrix(n, vector<int>(n, 0));

    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> dist(1, 100); // wagi 1-100

    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            if (i == j) {
                matrix[i][j] = -1; // brak przejscia do samego siebie
            }
            else {
                if (isSymmetric) {
                    if (i < j) {
                        int weight = dist(gen);
                        matrix[i][j] = weight;
                        matrix[j][i] = weight; // symetria
                    }
                }
                else {
                    matrix[i][j] = dist(gen);
                }
            }
        }
    }

    // zapis do pliku
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            file << matrix[i][j] << "\t";
        }
        file << "\n";
    }
    file.close();
}

int main() {
    cout << "Generowanie plikow testowych..." << endl;

    for (int n = 6; n <= 15; ++n) {
        generateInstance(n, true, "sym_" + to_string(n) + ".txt");
        generateInstance(n, false, "asym_" + to_string(n) + ".txt");
    }

    cout << "Gotowe." << endl;
    return 0;
}