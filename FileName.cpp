#include <iostream>
#include <vector>
#include <queue>
#include <random>
#include <limits>
#include <sstream>
#include <string>
#include <algorithm>
#include <cstdlib>
#include <unordered_map>

using namespace std;

// Функция для преобразования числа в строку
string intToString(int value) {
    stringstream ss;
    ss << value;
    return ss.str();
}

// Функция для ввода целого числа с проверкой
int inputInt(const string& prompt, int minVal, int maxVal) {
    int value;
    while (true) {
        cout << prompt;
        cin >> value;
        if (cin.fail() || value < minVal || value > maxVal) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Ошибка! Введите число от " << minVal << " до " << maxVal << ": ";
        }
        else {
            break;
        }
    }
    return value;
}

// Функция для генерации случайной матрицы смежности
vector<vector<int>> generateAdjacencyMatrix(int n, bool directed, bool weighted) {
    random_device rd;
    mt19937 gen(rd());
    // УБЕДИТЕЛЬНО ДОБАВЛЯЕМ +1 к минимальному весу, чтобы не было 0
    uniform_int_distribution<> weightDist(1, 10);  // Веса от 1 до 10 (0 исключен!)
    uniform_int_distribution<> edgeDist(0, 1);

    vector<vector<int>> matrix(n, vector<int>(n, 0));

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            if (i == j) continue;

            if (!directed) {
                // Неориентированный граф - генерируем только для верхнего треугольника
                if (j > i && edgeDist(gen) == 1) {
                    int weight = weighted ? weightDist(gen) : 1;  // Для невзвешенных всегда 1
                    matrix[i][j] = weight;
                    matrix[j][i] = weight;
                }
            }
            else {
                // Ориентированный граф - генерируем все возможные ребра
                if (edgeDist(gen) == 1) {
                    int weight = weighted ? weightDist(gen) : 1;  // Для невзвешенных всегда 1
                    matrix[i][j] = weight;
                }
            }
        }
    }
    return matrix;
}

// Функция для вывода матрицы смежности
void printMatrix(const vector<vector<int>>& matrix) {
    int n = matrix.size();
    cout << "Матрица смежности графа (" << n << "x" << n << "):" << endl;
    cout << "   ";
    for (int i = 0; i < n; i++) {
        if (i < 10) cout << " ";
        cout << i << " ";
    }
    cout << endl;

    for (int i = 0; i < n; i++) {
        cout << i << ": ";
        for (int j = 0; j < n; j++) {
            if (matrix[i][j] < 10) cout << " ";
            cout << matrix[i][j] << " ";
        }
        cout << endl;
    }
    cout << endl;
}

// Алгоритм BFSD для взвешенного графа (но работает некорректно для весов != 1)
vector<int> BFSD_weighted(const vector<vector<int>>& G, int v) {
    int n = G.size();
    vector<int> DIST(n, -1);
    queue<int> Q;

    DIST[v] = 0;
    Q.push(v);

    while (!Q.empty()) {
        int current = Q.front();
        Q.pop();

        for (int i = 0; i < n; i++) {
            // ОБЯЗАТЕЛЬНО проверяем, что не петля (i != current)
            if (i != current && G[current][i] > 0 && DIST[i] == -1) {
                DIST[i] = DIST[current] + G[current][i];
                Q.push(i);
            }
        }
    }

    return DIST;
}

// Функция для вычисления матрицы расстояний
vector<vector<int>> computeDistanceMatrix(const vector<vector<int>>& G) {
    int n = G.size();
    vector<vector<int>> distMatrix(n, vector<int>(n, -1));

    for (int v = 0; v < n; v++) {
        auto distances = BFSD_weighted(G, v);
        for (int u = 0; u < n; u++) {
            distMatrix[v][u] = distances[u];
        }
    }
    return distMatrix;
}

// Функция для вычисления эксцентриситетов вершин
vector<int> computeEccentricities(const vector<vector<int>>& distMatrix) {
    int n = distMatrix.size();
    vector<int> ecc(n, -1);

    for (int v = 0; v < n; v++) {
        int maxDist = -1;
        for (int u = 0; u < n; u++) {
            // ВАЖНО: проверяем что вершины разные И достижимы
            if (v != u && distMatrix[v][u] != -1) {
                if (distMatrix[v][u] > maxDist) {
                    maxDist = distMatrix[v][u];
                }
            }
        }
        // Если maxDist остался -1 (нет достижимых вершин), оставляем -1
        // Иначе устанавливаем найденное максимальное расстояние
        ecc[v] = maxDist;
    }
    return ecc;
}

// Функция для вычисления радиуса графа
int computeRadius(const vector<int>& eccentricities) {
    int radius = numeric_limits<int>::max();
    bool foundValid = false;

    for (int ecc : eccentricities) {
        // Учитываем только вершины с эксцентриситетом >= 1
        // -1 означает, что вершина изолирована или нет достижимых вершин
        if (ecc >= 1) {
            foundValid = true;
            if (ecc < radius) {
                radius = ecc;
            }
        }
    }

    // Если не нашли ни одной вершины с эксцентриситетом >= 1
    if (!foundValid) {
        return -1;  // Граф несвязный или все вершины изолированы
    }

    return radius;
}

// Функция для вычисления диаметра графа
int computeDiameter(const vector<int>& eccentricities) {
    int diameter = -1;

    for (int ecc : eccentricities) {
        // Учитываем только вершины с эксцентриситетом >= 1
        if (ecc >= 1 && ecc > diameter) {
            diameter = ecc;
        }
    }

    return diameter;
}

// Функция для нахождения центральных вершин
vector<int> findCentralVertices(const vector<int>& eccentricities, int radius) {
    vector<int> central;
    // Если радиус -1 (граф несвязный), центральных вершин нет
    if (radius == -1) return central;

    for (int v = 0; v < eccentricities.size(); v++) {
        if (eccentricities[v] == radius) {
            central.push_back(v);
        }
    }
    return central;
}

// Функция для нахождения периферийных вершин
vector<int> findPeripheralVertices(const vector<int>& eccentricities, int diameter) {
    vector<int> peripheral;
    // Если диаметр -1 (граф несвязный), периферийных вершин нет
    if (diameter == -1) return peripheral;

    for (int v = 0; v < eccentricities.size(); v++) {
        if (eccentricities[v] == diameter) {
            peripheral.push_back(v);
        }
    }
    return peripheral;
}

// Функция для вывода вектора расстояний
void printDistances(const vector<int>& DIST, int startVertex) {
    cout << "Расстояния от вершины " << startVertex << ":" << endl;
    for (int i = 0; i < DIST.size(); i++) {
        if (DIST[i] == -1) {
            cout << "Вершина " << i << ": недостижима" << endl;
        }
        else {
            cout << "Вершина " << i << ": " << DIST[i] << endl;
        }
    }
    cout << endl;
}

// Функция для вывода матрицы расстояний
void printDistanceMatrix(const vector<vector<int>>& distMatrix, const string& title) {
    int n = distMatrix.size();
    cout << title << ":" << endl;
    cout << "   ";
    for (int j = 0; j < n; j++) {
        if (j < 10) cout << " ";
        cout << j << " ";
    }
    cout << endl;

    for (int i = 0; i < n; i++) {
        cout << i << ": ";
        for (int j = 0; j < n; j++) {
            if (distMatrix[i][j] == -1) {
                cout << " - ";
            }
            else {
                if (distMatrix[i][j] < 10) cout << " ";
                cout << distMatrix[i][j] << " ";
            }
        }
        cout << endl;
    }
    cout << endl;
}

// Структура для хранения параметров программы
struct ProgramParams {
    bool weighted = true;
    bool directed = false;
    int graphSize = -1;
    int startVertex = -1;
    bool showHelp = false;
};

// Функция для разбора параметров командной строки
ProgramParams parseCommandLine(int argc, char* argv[]) {
    ProgramParams params;

    if (argc <= 1) return params;

    unordered_map<string, string> paramTypes = {
        {"-weighted", "flag"}, {"--weighted", "flag"},
        {"-unweighted", "flag"}, {"--unweighted", "flag"},
        {"-directed", "flag"}, {"--directed", "flag"},
        {"-undirected", "flag"}, {"--undirected", "flag"},
        {"-help", "flag"}, {"--help", "flag"},
        {"-size", "value"}, {"--size", "value"},
        {"-start", "value"}, {"--start", "value"}
    };

    for (int i = 1; i < argc; i++) {
        string arg = argv[i];

        if (paramTypes.find(arg) != paramTypes.end()) {
            string paramType = paramTypes[arg];

            if (paramType == "flag") {
                if (arg == "-weighted" || arg == "--weighted") params.weighted = true;
                else if (arg == "-unweighted" || arg == "--unweighted") params.weighted = false;
                else if (arg == "-directed" || arg == "--directed") params.directed = true;
                else if (arg == "-undirected" || arg == "--undirected") params.directed = false;
                else if (arg == "-help" || arg == "--help") params.showHelp = true;
            }
            else if (paramType == "value") {
                if (i + 1 < argc) {
                    string value = argv[i + 1];

                    if (paramTypes.find(value) == paramTypes.end()) {
                        try {
                            if (arg == "-size" || arg == "--size") params.graphSize = stoi(value);
                            else if (arg == "-start" || arg == "--start") params.startVertex = stoi(value);
                        }
                        catch (const exception&) {
                            cerr << "Ошибка: некорректное значение для " << arg << endl;
                        }
                        i++;
                    }
                }
            }
        }
        else if (arg.find('=') != string::npos) {
            size_t equalsPos = arg.find('=');
            string paramName = arg.substr(0, equalsPos);
            string paramValue = arg.substr(equalsPos + 1);

            if (paramName == "-size" || paramName == "--size") {
                try {
                    params.graphSize = stoi(paramValue);
                }
                catch (const exception&) {
                    cerr << "Ошибка: некорректное значение для " << paramName << endl;
                }
            }
            else if (paramName == "-start" || paramName == "--start") {
                try {
                    params.startVertex = stoi(paramValue);
                }
                catch (const exception&) {
                    cerr << "Ошибка: некорректное значение для " << paramName << endl;
                }
            }
            else if (paramName == "-weighted" || paramName == "--weighted") {
                params.weighted = true;
            }
            else if (paramName == "-unweighted" || paramName == "--unweighted") {
                params.weighted = false;
            }
            else if (paramName == "-directed" || paramName == "--directed") {
                params.directed = true;
            }
            else if (paramName == "-undirected" || paramName == "--undirected") {
                params.directed = false;
            }
        }
    }

    return params;
}

// Функция для вывода справки
void printHelp() {
    cout << "ЛАБОРАТОРНАЯ РАБОТА №10: ПОИСК РАССТОЯНИЙ В ГРАФЕ" << endl;
    cout << "=================================================" << endl;
    cout << "Параметры командной строки (можно указывать в любом порядке):" << endl;
    cout << endl;
    cout << "  -size <N>      : количество вершин графа (3-20)" << endl;
    cout << "  -start <V>     : начальная вершина для обхода" << endl;
    cout << "  -weighted      : взвешенный граф (веса от 1 до 10)" << endl;
    cout << "  -unweighted    : невзвешенный граф (все веса = 1)" << endl;
    cout << "  -directed      : ориентированный граф" << endl;
    cout << "  -undirected    : неориентированный граф" << endl;
    cout << "  -help          : показать эту справку" << endl;
    cout << endl;
    cout << "Примеры:" << endl;
    cout << "  program.exe -size=10 -start=0 -weighted -undirected" << endl;
    cout << "  program.exe --size 8 --start 2 --unweighted --directed" << endl;
    cout << "  program.exe -size 12" << endl;
}

int main(int argc, char* argv[]) {
    system("chcp 1251");

    // Разбор параметров командной строки
    ProgramParams params = parseCommandLine(argc, argv);

    if (params.showHelp) {
        printHelp();
        return 0;
    }

    cout << "=== ЛАБОРАТОРНАЯ РАБОТА №10 ПОИСК РАССТОЯНИЙ В ГРАФЕ ===" << endl;
    cout << "Параметры графа:" << endl;
    cout << "- Тип графа: " << (params.weighted ? "взвешенный" : "невзвешенный") << endl;
    cout << "- Ориентация: " << (params.directed ? "ориентированный" : "неориентированный") << endl;

    if (params.graphSize != -1) {
        cout << "- Размер графа (из командной строки): " << params.graphSize << " вершин" << endl;
    }
    if (params.startVertex != -1) {
        cout << "- Начальная вершина (из командной строки): " << params.startVertex << endl;
    }
    cout << endl;

    // Ввод или использование размера графа
    int n;
    if (params.graphSize == -1) {
        n = inputInt("Введите количество вершин графа (3-20): ", 3, 20);
    }
    else {
        n = params.graphSize;
        if (n < 3 || n > 20) {
            cout << "Ошибка: размер графа должен быть от 3 до 20. Используется значение по умолчанию: 5" << endl;
            n = 5;
        }
    }

    // Ввод или использование начальной вершины
    int startV;
    if (params.startVertex == -1) {
        startV = inputInt("Введите начальную вершину обхода (0-" + intToString(n - 1) + "): ", 0, n - 1);
    }
    else {
        startV = params.startVertex;
        if (startV < 0 || startV >= n) {
            cout << "Ошибка: начальная вершина должна быть в диапазоне 0-" << (n - 1)
                << ". Используется значение по умолчанию: 0" << endl;
            startV = 0;
        }
    }

    cout << endl << "Дополнительные параметры графа:" << endl;
    cout << "- Количество вершин: " << n << endl;
    cout << "- Начальная вершина: " << startV << endl << endl;

    // ЗАДАНИЕ 1
    cout << "ЗАДАНИЕ 1" << endl;
    cout << "==========" << endl;

    cout << "1. " << (params.directed ? "Ориентированный" : "Неориентированный") << " "
        << (params.weighted ? "взвешенный" : "невзвешенный") << " граф:" << endl;

    auto matrix = generateAdjacencyMatrix(n, params.directed, params.weighted);
    printMatrix(matrix);

    cout << "Поиск расстояний для " << (params.directed ? "ориентированного" : "неориентированного")
        << " " << (params.weighted ? "взвешенного" : "невзвешенного") << " графа:" << endl;

    auto distances = BFSD_weighted(matrix, startV);
    printDistances(distances, startV);

    // ЗАДАНИЕ 2
    cout << "ЗАДАНИЕ 2" << endl;
    cout << "==========" << endl;

    cout << "АНАЛИЗ ГРАФА" << endl;
    cout << "============" << endl;

    auto distMatrix = computeDistanceMatrix(matrix);
    printDistanceMatrix(distMatrix, "Матрица расстояний");

    auto ecc = computeEccentricities(distMatrix);
    int radius = computeRadius(ecc);
    int diameter = computeDiameter(ecc);

    cout << "Эксцентриситеты вершин:" << endl;
    for (int i = 0; i < n; i++) {
        cout << "Вершина " << i << ": ";
        if (ecc[i] == -1) {
            cout << "нет достижимых вершин";
        }
        else {
            cout << ecc[i];
        }
        cout << endl;
    }
    cout << endl;

    cout << "Радиус графа: ";
    if (radius == -1) {
        cout << "не определён (граф несвязный или все вершины изолированы)";
    }
    else {
        cout << radius;
        // Пояснение для минимального радиуса
        if (radius == 1) {
            cout << " - минимально возможный радиус для связного графа";
        }
    }
    cout << endl;

    cout << "Диаметр графа: ";
    if (diameter == -1) {
        cout << "не определён (граф несвязный или все вершины изолированы)";
    }
    else {
        cout << diameter;
    }
    cout << endl;

    auto centralVertices = findCentralVertices(ecc, radius);
    cout << "Центральные вершины: ";
    if (centralVertices.empty()) {
        cout << "отсутствуют";
    }
    else {
        for (size_t i = 0; i < centralVertices.size(); i++) {
            cout << centralVertices[i];
            if (i < centralVertices.size() - 1) cout << ", ";
        }
    }
    cout << endl;

    auto peripheralVertices = findPeripheralVertices(ecc, diameter);
    cout << "Периферийные вершины: ";
    if (peripheralVertices.empty()) {
        cout << "отсутствуют";
    }
    else {
        for (size_t i = 0; i < peripheralVertices.size(); i++) {
            cout << peripheralVertices[i];
            if (i < peripheralVertices.size() - 1) cout << ", ";
        }
    }
    cout << endl << endl;

    // Дополнительная информация о графе
    cout << "ДОПОЛНИТЕЛЬНАЯ ИНФОРМАЦИЯ:" << endl;
    cout << "-------------------------" << endl;

    // Проверка связности
    bool isConnected = true;
    for (int i = 0; i < n; i++) {
        bool hasReachable = false;
        for (int j = 0; j < n; j++) {
            if (i != j && distMatrix[i][j] != -1) {
                hasReachable = true;
                break;
            }
        }
        if (!hasReachable) {
            isConnected = false;
            break;
        }
    }

    if (isConnected) {
        cout << "Граф является " << (params.directed ? "слабо связным" : "связным") << endl;
    }
    else {
        cout << "Граф не является связным (есть изолированные вершины или компоненты)" << endl;
    }

    // Подсчет количества ребер
    int edgeCount = 0;
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            if (matrix[i][j] > 0) {
                edgeCount++;
            }
        }
    }
    // Для неориентированного графа каждое ребро посчитано дважды
    if (!params.directed) {
        edgeCount /= 2;
    }
    cout << "Количество ребер в графе: " << edgeCount << endl;

    // ЗАДАНИЕ 3* 
    if (argc > 1) {
        cout << endl << "ЗАДАНИЕ 3*" << endl;
        cout << "==========" << endl;
        cout << "Программа успешно обработала параметры командной строки." << endl;
    }

    cout << endl << "Лабораторная работа №10 завершена!" << endl;

    return 0;
}