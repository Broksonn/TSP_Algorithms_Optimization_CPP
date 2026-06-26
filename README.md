# 🗺️ TSP Optimization Algorithms (C++)

A comprehensive study and implementation of exact and heuristic algorithms for the Traveling Salesperson Problem (TSP). This repository demonstrates the evolution of optimization techniques, ranging from exponential Brute-Force to advanced Swarm Intelligence metaheuristics, analyzing their time complexity, memory constraints, and relative errors.

## 📂 Project Structure & Implemented Algorithms

### 1. Brute-Force & Basic Heuristics
* **Brute-Force:** Explores the exact $O(n!)$ complexity, confirming its viability only for very small instances ($n \le 14$).
* **Heuristics (NN, RNN, RAND):** Implements Nearest Neighbor and Repetitive NN with a custom recursive branching mechanism to handle edge weight ties efficiently.

### 2. Branch and Bound (B&B)
* **Strategies:** Evaluates Breadth-First (BFS), Depth-First (DFS), and Best-First (BEST) search strategies.
* **Memory Analysis:** Demonstrates hardware memory limits (Out Of Memory) encountered in node-buffering strategies (BFS/BEST).
* **Pruning:** Utilizes the Nearest Neighbor heuristic to establish a strong initial Upper Bound, significantly improving branch pruning efficiency.

### 3. Tabu Search (Metaheuristic)
* **O(1) Tabu List:** Replaces the traditional FIFO queue with a hybrid timestamp-based memory matrix, allowing $O(1)$ tabu status verification.
* **Dynamic Tenure:** Implements dynamic tabu tenure ($T=n/10$) to balance exploration and exploitation.
* **Neighborhood Generation:** Utilizes `Invert` (2-opt) and `Insert` operations, successfully solving Asymmetric TSP (ATSP) instances with relative errors below 1%.

### 4. Ant Colony Optimization (ACO)
* **Swarm Intelligence:** Simulates ant colony foraging behavior using pheromone matrices and heuristic information.
* **Error Envelope:** Calibrated pheromone evaporation and weight parameters to consistently keep the relative error within a strict theoretical envelope for large instances (up to $n=2392$).

## 🛠️ Tech Stack & Engineering Practices
* **Language:** C++
* **Benchmarking:** `<chrono>` for high-precision execution time profiling.
* **Architecture:** External `config.txt` files for dynamic parameter injection, eliminating the need for code recompilation during algorithmic testing and calibration.
