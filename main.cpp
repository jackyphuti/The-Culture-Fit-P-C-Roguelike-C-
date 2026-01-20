#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <cstring>
#include <fstream>
#include <iostream>
#include <queue>
#include <sstream>
#include <string>
#include <vector>

struct GameConfig {
    int width;
    int height;
    int fillChance;
    int smoothSteps;
    int birthLimit;
    int deathLimit;
};

struct Point {
    int r;
    int c;
    Point() : r(0), c(0) {}
    Point(int row, int col) : r(row), c(col) {}
};

struct GameState {
    std::vector<std::string> map;
    std::vector<std::vector<bool> > seen;
    Point player;
    Point exit;
    int score;
    int steps;
    bool won;
    bool quit;
};

static int randomInt(int maxExclusive) {
    return std::rand() % maxExclusive;
}

static void clearScreen() {
    std::cout << "\033[2J\033[H";
}

static int loadHighScore(const std::string &path) {
    std::ifstream in(path.c_str());
    int best = 0;
    if (!in) return best;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        int val = 0;
        if (iss >> val) best = std::max(best, val);
    }
    return best;
}

static void saveScore(const std::string &path, int score) {
    std::ofstream out(path.c_str(), std::ios::app);
    if (!out) return;
    std::time_t now = std::time(0);
    char buffer[64];
    std::tm *lt = std::localtime(&now);
    if (lt) {
        std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", lt);
    } else {
        std::strcpy(buffer, "unknown");
    }
    out << score << " " << buffer << "\n";
}

static int countWalls(const std::vector<std::string> &grid, int r, int c) {
    int h = static_cast<int>(grid.size());
    int w = static_cast<int>(grid[0].size());
    int cnt = 0;
    for (int dr = -1; dr <= 1; ++dr) {
        for (int dc = -1; dc <= 1; ++dc) {
            if (dr == 0 && dc == 0) continue;
            int nr = r + dr;
            int nc = c + dc;
            if (nr < 0 || nr >= h || nc < 0 || nc >= w) {
                ++cnt;
            } else if (grid[nr][nc] == '#') {
                ++cnt;
            }
        }
    }
    return cnt;
}

static void seedNoise(const GameConfig &cfg, std::vector<std::string> &grid) {
    grid.assign(cfg.height, std::string(cfg.width, '#'));
    for (int r = 0; r < cfg.height; ++r) {
        for (int c = 0; c < cfg.width; ++c) {
            bool border = (r == 0 || r == cfg.height - 1 || c == 0 || c == cfg.width - 1);
            if (border) {
                grid[r][c] = '#';
            } else {
                grid[r][c] = (randomInt(100) < cfg.fillChance) ? '#' : '.';
            }
        }
    }
}

static void smoothStep(const GameConfig &cfg, std::vector<std::string> &grid) {
    std::vector<std::string> next = grid;
    for (int r = 1; r < cfg.height - 1; ++r) {
        for (int c = 1; c < cfg.width - 1; ++c) {
            int walls = countWalls(grid, r, c);
            if (grid[r][c] == '#') {
                next[r][c] = (walls >= cfg.deathLimit) ? '#' : '.';
            } else {
                next[r][c] = (walls > cfg.birthLimit) ? '#' : '.';
            }
        }
    }
    grid.swap(next);
}

static void smoothen(const GameConfig &cfg, std::vector<std::string> &grid) {
    for (int i = 0; i < cfg.smoothSteps; ++i) {
        smoothStep(cfg, grid);
    }
}

static std::vector<Point> floodCollect(std::vector<std::string> &grid, int sr, int sc, std::vector<std::vector<int> > &visited) {
    std::vector<Point> region;
    int h = static_cast<int>(grid.size());
    int w = static_cast<int>(grid[0].size());
    std::queue<Point> q;
    q.push(Point(sr, sc));
    visited[sr][sc] = 1;
    while (!q.empty()) {
        Point p = q.front();
        q.pop();
        region.push_back(p);
        const int dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        for (int i = 0; i < 4; ++i) {
            int nr = p.r + dirs[i][0];
            int nc = p.c + dirs[i][1];
            if (nr < 0 || nr >= h || nc < 0 || nc >= w) continue;
            if (visited[nr][nc]) continue;
            if (grid[nr][nc] != '.') continue;
            visited[nr][nc] = 1;
            q.push(Point(nr, nc));
        }
    }
    return region;
}

static bool keepLargestRegion(std::vector<std::string> &grid) {
    int h = static_cast<int>(grid.size());
    int w = static_cast<int>(grid[0].size());
    std::vector<std::vector<int> > visited(h, std::vector<int>(w, 0));
    std::vector<Point> best;
    for (int r = 0; r < h; ++r) {
        for (int c = 0; c < w; ++c) {
            if (grid[r][c] != '.' || visited[r][c]) continue;
            std::vector<Point> region = floodCollect(grid, r, c, visited);
            if (region.size() > best.size()) best.swap(region);
        }
    }
    if (best.empty()) return false;
    for (int r = 0; r < h; ++r) {
        for (int c = 0; c < w; ++c) {
            if (grid[r][c] == '.') grid[r][c] = '#';
        }
    }
    for (size_t i = 0; i < best.size(); ++i) {
        grid[best[i].r][best[i].c] = '.';
    }
    return true;
}

static std::vector<std::vector<int> > computeDistances(const std::vector<std::string> &grid, const Point &start) {
    int h = static_cast<int>(grid.size());
    int w = static_cast<int>(grid[0].size());
    std::vector<std::vector<int> > dist(h, std::vector<int>(w, -1));
    std::queue<Point> q;
    dist[start.r][start.c] = 0;
    q.push(start);
    const int dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    while (!q.empty()) {
        Point p = q.front();
        q.pop();
        for (int i = 0; i < 4; ++i) {
            int nr = p.r + dirs[i][0];
            int nc = p.c + dirs[i][1];
            if (nr < 0 || nr >= h || nc < 0 || nc >= w) continue;
            if (grid[nr][nc] == '#') continue;
            if (dist[nr][nc] != -1) continue;
            dist[nr][nc] = dist[p.r][p.c] + 1;
            q.push(Point(nr, nc));
        }
    }
    return dist;
}

static Point farthestReachable(const std::vector<std::string> &grid, const Point &start) {
    std::vector<std::vector<int> > dist = computeDistances(grid, start);
    Point best = start;
    int bestD = 0;
    int h = static_cast<int>(grid.size());
    int w = static_cast<int>(grid[0].size());
    for (int r = 0; r < h; ++r) {
        for (int c = 0; c < w; ++c) {
            if (dist[r][c] > bestD) {
                bestD = dist[r][c];
                best = Point(r, c);
            }
        }
    }
    return best;
}

static bool generateMap(const GameConfig &cfg, GameState &state) {
    const int maxAttempts = 20;
    for (int attempt = 0; attempt < maxAttempts; ++attempt) {
        std::vector<std::string> grid;
        seedNoise(cfg, grid);
        smoothen(cfg, grid);
        if (!keepLargestRegion(grid)) continue;
        state.map = grid;
        state.seen.assign(cfg.height, std::vector<bool>(cfg.width, false));
        std::vector<Point> floorTiles;
        for (int r = 0; r < cfg.height; ++r) {
            for (int c = 0; c < cfg.width; ++c) {
                if (grid[r][c] == '.') floorTiles.push_back(Point(r, c));
            }
        }
        if (floorTiles.empty()) continue;
        Point spawn = floorTiles[randomInt(static_cast<int>(floorTiles.size()))];
        Point exit = farthestReachable(grid, spawn);
        if (grid[exit.r][exit.c] == '#') continue;
        if (exit.r == spawn.r && exit.c == spawn.c) continue;
        state.player = spawn;
        state.exit = exit;
        state.map[exit.r][exit.c] = '>';
        state.score = 0;
        state.steps = 0;
        state.won = false;
        state.quit = false;
        return true;
    }
    return false;
}

static void render(const GameState &state, int highScore) {
    clearScreen();
    std::cout << "Cave Runner (C++98)\n";
    std::cout << "Score: " << state.score << "  Steps: " << state.steps << "  Best: " << highScore << "\n";
    for (size_t r = 0; r < state.map.size(); ++r) {
        for (size_t c = 0; c < state.map[r].size(); ++c) {
            if (state.player.r == static_cast<int>(r) && state.player.c == static_cast<int>(c)) {
                std::cout << '@';
            } else {
                std::cout << state.map[r][c];
            }
        }
        std::cout << "\n";
    }
    std::cout << "Move: w/a/s/d  quit: q  regenerate: n\n";
    std::cout << "Reach the '>' to win. Visiting new tiles gives more points.\n";
    std::cout.flush();
}

static void updateScore(GameState &state, bool visitedBefore) {
    state.steps += 1;
    state.score += visitedBefore ? 1 : 5;
}

static void gameLoop(GameState &state, int &highScore, const std::string &scorePath) {
    while (!state.quit && !state.won) {
        render(state, highScore);
        char cmd = 0;
        std::cin >> cmd;
        int dr = 0, dc = 0;
        if (cmd == 'w') dr = -1;
        else if (cmd == 's') dr = 1;
        else if (cmd == 'a') dc = -1;
        else if (cmd == 'd') dc = 1;
        else if (cmd == 'q') { state.quit = true; break; }
        else if (cmd == 'n') { break; }
        else { continue; }
        int nr = state.player.r + dr;
        int nc = state.player.c + dc;
        if (nr < 0 || nr >= static_cast<int>(state.map.size()) || nc < 0 || nc >= static_cast<int>(state.map[0].size())) {
            continue;
        }
        char tile = state.map[nr][nc];
        if (tile == '#') {
            continue;
        }
        bool seenBefore = state.seen[nr][nc];
        state.player.r = nr;
        state.player.c = nc;
        state.seen[nr][nc] = true;
        updateScore(state, seenBefore);
        if (tile == '>') {
            state.won = true;
            state.score += 50;
            if (state.score > highScore) highScore = state.score;
            saveScore(scorePath, state.score);
        }
    }
}

int main() {
    std::srand(static_cast<unsigned>(std::time(0)));
    const std::string scorePath = "scores.txt";
    int highScore = loadHighScore(scorePath);
    GameConfig cfg;
    cfg.width = 64;
    cfg.height = 24;
    cfg.fillChance = 45;
    cfg.smoothSteps = 5;
    cfg.birthLimit = 4;
    cfg.deathLimit = 4;

    bool running = true;
    while (running) {
        GameState state;
        bool ok = generateMap(cfg, state);
        if (!ok) {
            std::cerr << "Failed to generate map after several attempts.\n";
            return 1;
        }
        state.seen[state.player.r][state.player.c] = true;
        gameLoop(state, highScore, scorePath);
        if (!state.quit && !state.won) {
            continue; // player asked for new map
        }
        render(state, highScore);
        if (state.won) {
            std::cout << "You escaped the cave! Final score: " << state.score << "\n";
        } else {
            std::cout << "Goodbye!\n";
        }
        std::cout << "Play again? (y/n): ";
        char again = 0;
        std::cin >> again;
        running = (again == 'y' || again == 'Y');
    }
    return 0;
}
