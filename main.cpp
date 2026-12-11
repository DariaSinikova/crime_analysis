
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <chrono>
#include <iomanip>

using namespace std;
using namespace chrono;

const double PI = 3.141592653589793;//перевод градусов в радианы
const double EARTH_RADIUS = 6371000.0;//радиус земли
const double RADIUS = 500.0;//радиус исследования
const double LAT0 = 34.05;//широта
const double LON0 = -118.25;//долгота

struct Point {
    double x;
    double y;
};

Point convertCoordinates(double lat, double lon) {
    double x = EARTH_RADIUS * (lon - LON0) * PI / 180.0 * cos(LAT0 * PI / 180.0);
    double y = EARTH_RADIUS * (lat - LAT0) * PI / 180.0;
    return {x, y};
}

vector<Point> readData(const string& filename) {
    ifstream file(filename);
    vector<Point> crimes;
    if (!file.is_open()) {
        cerr << "Error: cannot open dataset" << endl;
        return crimes;
    }

    string line;
    getline(file, line);

    long long skipped = 0;

    while (getline(file, line)) {
        size_t last = line.rfind(';');

        if (last == string::npos || last == 0) {
            skipped++;
            continue;
        }

        size_t previous = line.rfind(';', last - 1);

        if (previous == string::npos) {
            skipped++;
            continue;
        }

        try {
            double lat = stod(
                line.substr(previous + 1, last - previous - 1)
            );

            double lon = stod(line.substr(last + 1));

            if (!isfinite(lat) || !isfinite(lon) ||
                lat < 33.5 || lat > 34.5 ||
                lon < -119.0 || lon > -117.8) {
                skipped++;
                continue;
            }

            crimes.push_back(convertCoordinates(lat, lon));
        }
        catch (const exception&) {
            skipped++;
        }
    }

    cout << "Skipped records: " << skipped << endl;

    return crimes;
}

vector<Point> createGrid(const vector<Point>& crimes,
                         int gridSize) {
    double minX = crimes[0].x;
    double maxX = crimes[0].x;
    double minY = crimes[0].y;
    double maxY = crimes[0].y;

    for (const Point& crime : crimes) {
        minX = min(minX, crime.x);
        maxX = max(maxX, crime.x);
        minY = min(minY, crime.y);
        maxY = max(maxY, crime.y);
    }

    double stepX = (maxX - minX) / (gridSize - 1);
    double stepY = (maxY - minY) / (gridSize - 1);

    vector<Point> grid;

    for (int i = 0; i < gridSize; i++) {
        for (int j = 0; j < gridSize; j++) {
            double x = minX + j * stepX;
            double y = minY + i * stepY;

            grid.push_back({x, y});
        }
    }

    return grid;
}

vector<int> calculate(const vector<Point>& crimes,
                      const vector<Point>& grid) {
    vector<int> result(grid.size(), 0);

    double radiusSquared = RADIUS * RADIUS;

    for (size_t i = 0; i < grid.size(); i++) {
        int count = 0;

        for (size_t j = 0; j < crimes.size(); j++) {
            double dx = grid[i].x - crimes[j].x;
            double dy = grid[i].y - crimes[j].y;

            if (dx * dx + dy * dy <= radiusSquared) {
                count++;
            }
        }

        result[i] = count;
    }

    return result;
}

bool saveResult(const vector<Point>& grid,
                const vector<int>& result,
                int gridSize) {
    ofstream file("results/sequential.csv");

    if (!file.is_open()) {
        cerr << "Error: cannot create result file" << endl;
        return false;
    }

    file << "row,col,lat,lon,count\n";
    file << fixed << setprecision(10);

    for (size_t i = 0; i < grid.size(); i++) {
        double lat = LAT0 + grid[i].y * 180.0
                     / (EARTH_RADIUS * PI);

        double lon = LON0 + grid[i].x * 180.0
                     / (EARTH_RADIUS * PI *
                        cos(LAT0 * PI / 180.0));

        file << i / gridSize << ","
             << i % gridSize << ","
             << lat << ","
             << lon << ","
             << result[i] << "\n";
    }

    return static_cast<bool>(file);
}

int main(int argc, char** argv) {
    int gridSize = 50;

    if (argc > 1) {
        try {
            gridSize = stoi(argv[1]);
        }
        catch (const exception&) {
            cerr << "Error: invalid grid size" << endl;
            return 1;
        }
    }

    if (gridSize < 2 || gridSize > 1000) {
        cerr << "Error: grid size must be from 2 to 1000"
             << endl;
        return 1;
    }

    auto totalStart = steady_clock::now();

    auto loadingStart = steady_clock::now();

    vector<Point> crimes = readData("data/crime.csv");

    if (crimes.empty()) {
        cerr << "Error: no valid records" << endl;
        return 1;
    }

    auto loadingEnd = steady_clock::now();

    vector<Point> grid = createGrid(crimes, gridSize);

    cout << "Mode: Sequential" << endl;
    cout << "Valid records: " << crimes.size() << endl;
    cout << "Grid: " << gridSize << " x "
         << gridSize << endl;
    cout << "Grid points: " << grid.size() << endl;
    cout << "Radius: " << RADIUS << " m" << endl;
    cout << "Distance checks: "
         << static_cast<long long>(grid.size()) * crimes.size()
         << endl;

    auto computationStart = steady_clock::now();

    vector<int> result = calculate(crimes, grid);

    auto computationEnd = steady_clock::now();

    if (!saveResult(grid, result, gridSize)) {
        return 1;
    }

    auto totalEnd = steady_clock::now();

    double loadingTime =
        duration<double>(loadingEnd - loadingStart).count();

    double computationTime =
        duration<double>(computationEnd -
                         computationStart).count();

    double totalTime =
        duration<double>(totalEnd - totalStart).count();

    cout << "Maximum count: "
         << *max_element(result.begin(), result.end()) << endl;

    cout << fixed << setprecision(3);
    cout << "Loading time: " << loadingTime << " s" << endl;
    cout << "Computation time: "
         << computationTime << " s" << endl;
    cout << "Total time: " << totalTime << " s" << endl;

    cout << "Result saved to results/sequential.csv" << endl;

    return 0;
}
