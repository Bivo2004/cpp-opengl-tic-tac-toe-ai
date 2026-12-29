#define NOMINMAX
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <gl/gl.h>
#include <gl/glu.h>
#include <gl/glut.h>
#include <vector>
#include <map>
#include <fstream>
#include <algorithm>
#include <string>
#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "glu32.lib")
#pragma comment(lib, "glut32.lib")
using namespace std;
typedef unsigned long long u64;
struct Game { int b[81], big[9], n, k, turn, win, next, from, to; bool ult; u64 h; };
struct Node { Game g; int move, parent, visits; double wins; vector<int> kids, untried; };
struct Entry { int depth, value, flag; };
Game g; vector<int> hist; map<u64, Entry> tt; map<int, double> heat;
u64 Z[81][3], ZNext[10], ZTurn[3];
int pos, board = 0, mode = 1, level = 2, levelX = 2, starter = 1, pickSub = -1, matchLeft = 0;
int score[4], res[4], streak = 0, best = 0, lastWinner = 0, nodes, depthDone, secs;
int uStreak, uLast, uBest, winW = 850, winH = 700;
bool paused, counted, scored, replay, timeUp, matchActive;
bool view3D = false;
Game matchGame;
float anim = 1, spinAngle = 0; int lastMove = -1;
clock_t deadline, began; double used;
const char* names[] = { "Random", "Win/Block", "Minimax", "MCTS" };
int Col(const Game& q, int m);
int Row(const Game& q, int m);
Game Fresh(int first);
int Line(const int* c, int n, int k, int& from, int& to);
bool Full(const int* c, int count);
vector<int> Moves(const Game& q);
void Play(Game& q, int m);
int Open(const int* c, int n, int k, int p);
int Eval(const Game& q, int p);
int Search(const Game& q, int d, int a, int b);
void Minimax(const Game& q, double budget);
int MCTS(const Game& q, double budget);
int Pick(const Game& q, int engine, double budget);
void Reset();
void Count();
void Uncount();
void Move(int m);
void Human(int m);
void Step(int dir);
void OnTimer(int value);
void Text(float x, float y, const char* s);
void Seg(float x1, float y1, float x2, float y2);
void Box(float x, float y, float w, float h);
void Mark(int p, float x, float y, float r, float t);
void Draw2DBoard();
void Draw3DBoard();
void Draw3DMark(int p, float x, float y, float cell, float scale, bool spin);
bool IsWinningMark(const Game& q, int m);
int Pick3DCell(int x, int y);
float Squash(double v);
void OnDisplay();
void OnKeyPress(unsigned char key, int x, int y);
void OnMouse(int button, int state, int x, int y);
void OnReshape(int w, int h);
void SetTransformations();
void InitGraphics(int argc, char *argv[]);
int main(int argc, char* argv[]) {
    srand((unsigned)time(0));
    for (int i = 0; i < 81; i++)
        for (int j = 0; j < 3; j++)
            Z[i][j] = ((u64)rand() << 45) ^ ((u64)rand() << 30) ^ ((u64)rand() << 15) ^ rand();
    for (int i = 0; i < 10; i++)
        ZNext[i] = ((u64)rand() << 45) ^ ((u64)rand() << 30) ^ ((u64)rand() << 15) ^ rand();
    for (int i = 0; i < 3; i++)
        ZTurn[i] = ((u64)rand() << 45) ^ ((u64)rand() << 30) ^ ((u64)rand() << 15) ^ rand();
    ifstream("best.txt") >> best;
    Reset();
    InitGraphics(argc, argv);
    return 0;
}
int Col(const Game& q, int m) { return q.ult ? m / 9 % 3 * 3 + m % 3 : m % q.n; }
int Row(const Game& q, int m) { return q.ult ? m / 27 * 3 + m % 9 / 3 : m / q.n; }
Game Fresh(int first) {
    Game q = {}; q.ult = board == 3; q.n = q.ult ? 3 : 3 + board;
    q.k = board == 0 ? 3 : 4; q.turn = first; q.next = -1; return q;
}
int Line(const int* c, int n, int k, int& from, int& to) {
    int dx[] = { 1, 0, 1, -1 }, dy[] = { 0, 1, 1, 1 };
    for (int i = 0; i < n * n; i++)
        for (int d = 0; d < 4; d++) {
            int p = c[i], j = 1;
            if (p != 1 && p != 2) continue;
            for (; j < k; j++) {
                int x = i % n + dx[d] * j, y = i / n + dy[d] * j;
                if (x < 0 || x >= n || y >= n || c[y * n + x] != p) break;
            }
            if (j == k) { from = i; to = i + (k - 1) * (dy[d] * n + dx[d]); return p; }
        }
    return 0;
}
bool Full(const int* c, int count) { return find(c, c + count, 0) == c + count; }
vector<int> Moves(const Game& q) {
    vector<int> v;
    for (int m = 0; m < (q.ult ? 81 : q.n * q.n); m++)
        if (!q.b[m] && (!q.ult || (!q.big[m / 9] && (q.next < 0 || q.next == m / 9)))) v.push_back(m);
    return v;
}
void Play(Game& q, int m) {
    q.b[m] = q.turn; q.h ^= Z[m][q.turn];
    if (q.ult) {
        int s = m / 9, a, z, w = Line(q.b + s * 9, 3, 3, a, z);
        q.big[s] = w ? w : Full(q.b + s * 9, 9) ? 3 : 0;
        q.win = Line(q.big, 3, 3, q.from, q.to);
        if (!q.win && Full(q.big, 9)) q.win = 3;
        q.next = q.big[m % 9] ? -1 : m % 9;
    } else {
        q.win = Line(q.b, q.n, q.k, q.from, q.to);
        if (!q.win && Full(q.b, q.n * q.n)) q.win = 3;
    }
    q.turn = 3 - q.turn;
}
int Open(const int* c, int n, int k, int p) {
    int dx[] = { 1, 0, 1, -1 }, dy[] = { 0, 1, 1, 1 }, s = 0;
    for (int i = 0; i < n * n; i++)
        for (int d = 0; d < 4; d++) {
            int x = i % n + dx[d] * (k - 1), y = i / n + dy[d] * (k - 1);
            int mine = 0, his = 0, drawn = 0;
            if (x < 0 || x >= n || y < 0 || y >= n) continue;
            for (int j = 0; j < k; j++) {
                int v = c[i + j * (dy[d] * n + dx[d])];
                if (v == p) mine++;
                else if (v == 3) drawn++;
                else if (v != 0) his++;
            }
            if (!drawn && mine && !his) s += (int)pow(10.0, mine);
            if (!drawn && his && !mine) s -= (int)pow(10.0, his);
        }
    return s;
}
int Eval(const Game& q, int p) {
    if (!q.ult) return Open(q.b, q.n, q.k, p);
    int s = 100 * Open(q.big, 3, 3, p);
    for (int i = 0; i < 9; i++) if (!q.big[i]) s += Open(q.b + i * 9, 3, 3, p);
    return s;
}
int Search(const Game& q, int d, int a, int b) {
    nodes++;
    if (q.win) return q.win == 3 ? 0 : -(1000000 + d);
    if (clock() > deadline) { timeUp = true; return 0; }
    if (d == 0) return Eval(q, q.turn);
    u64 key = q.h ^ ZNext[q.next + 1] ^ ZTurn[q.turn];
    int alphaOriginal = a, betaOriginal = b;
    if (tt.count(key) && tt[key].depth >= d) {
        Entry e = tt[key];
        if (e.flag == 0) return e.value;
        if (e.flag == 1) a = max(a, e.value); else b = min(b, e.value);
        if (a >= b) return e.value;
    }
    int top = -1000000000;
    vector<int> legal = Moves(q);
    if (legal.empty()) return 0;
    for (int m : legal) {
        if (timeUp) break;
        Game c = q; Play(c, m);
        top = max(top, -Search(c, d - 1, -b, -a));
        if (timeUp) break;
        a = max(a, top);
        if (a >= b) break;
    }
    if (!timeUp) { Entry e = { d, top, top <= alphaOriginal ? 2 : top >= betaOriginal ? 1 : 0 }; tt[key] = e; }
    return top;
}
void Minimax(const Game& q, double budget) {
    tt.clear(); timeUp = false;
    deadline = clock() + (clock_t)(budget * CLOCKS_PER_SEC);
    int empty = (int)count(q.b, q.b + (q.ult ? 81 : q.n * q.n), 0);
    for (int d = 1; d <= empty && !timeUp; d++) {
        map<int, double> now;
        for (int m : Moves(q)) {
            if (timeUp) break;
            Game c = q; Play(c, m);
            now[m] = -Search(c, d - 1, -1000000000, 1000000000);
            if (timeUp) break;
        }
        if (!timeUp && now.size() == Moves(q).size()) { heat = now; depthDone = d; }
    }
}
int MCTS(const Game& q, double budget) {
    vector<int> rootMoves = Moves(q);
    if (rootMoves.empty()) return -1;
    Node root = Node(); root.g = q; root.parent = -1; root.untried = rootMoves;
    vector<Node> t(1, root);
    for (int m : rootMoves) heat[m] = 50.0;
    clock_t end = clock() + (clock_t)(budget * CLOCKS_PER_SEC);
    do {
        int i = 0, d = 0;
        while (t[i].untried.empty() && !t[i].kids.empty()) {
            double top = -1; int nxt = t[i].kids[0];
            for (int c : t[i].kids) {
                double u = t[c].wins / max(1, t[c].visits)
                    + 1.4 * sqrt(log((double)max(1, t[i].visits)) / max(1, t[c].visits));
                if (u > top) { top = u; nxt = c; }
            }
            i = nxt; d++;
        }
        if (!t[i].untried.empty()) {
            int r = rand() % (int)t[i].untried.size();
            Node c = Node(); c.g = t[i].g; c.move = t[i].untried[r]; c.parent = i;
            t[i].untried.erase(t[i].untried.begin() + r);
            Play(c.g, c.move);
            if (!c.g.win) c.untried = Moves(c.g);
            t[i].kids.push_back((int)t.size()); t.push_back(c);
            i = (int)t.size() - 1; d++;
        }
        Game sim = t[i].g;
        while (!sim.win) {
            vector<int> v = Moves(sim);
            if (v.empty()) { sim.win = 3; break; }
            Play(sim, v[rand() % (int)v.size()]);
        }
        depthDone = max(depthDone, d);
        for (; i >= 0; i = t[i].parent) {
            t[i].visits++;
            t[i].wins += sim.win == 3 ? 0.5 : sim.win == 3 - t[i].g.turn ? 1 : 0;
        }
    } while (clock() < end);
    int move = -1, most = -1;
    for (int c : t[0].kids) {
        heat[t[c].move] = 100.0 * t[c].wins / max(1, t[c].visits);
        if (t[c].visits > most) { most = t[c].visits; move = t[c].move; }
    }
    nodes = (int)t.size();
    return move;
}
int Pick(const Game& q, int engine, double budget) {
    clock_t start = clock(); vector<int> v = Moves(q);
    heat.clear(); nodes = depthDone = 0; used = 0;
    if (v.empty()) return -1;
    int move = v[rand() % (int)v.size()];
    if (engine <= 1) {
        for (int m : v) { Game c = q; Play(c, m); heat[m] = Eval(c, q.turn); }
        nodes = (int)v.size();
        depthDone = 1;
    }
    if (engine == 1)
        for (int pass = 0; pass < (q.ult ? 4 : 2); pass++)
            for (int m : v) {
                Game c = q; if (pass % 2) c.turn = 3 - q.turn;
                int who = c.turn; Play(c, m);
                if (pass < 2 ? (c.win == who) : (c.big[m / 9] == who && !q.big[m / 9])) {
                    used = double(clock() - start) / CLOCKS_PER_SEC;
                    return m;
                }
            }
    if (engine == 2) {
        Minimax(q, budget);
        if (!heat.empty()) {
            double top = -1e18; vector<int> tie;
            for (auto& h : heat) top = max(top, h.second);
            for (auto& h : heat) if (h.second == top) tie.push_back(h.first);
            move = tie[rand() % tie.size()];
        }
    }
    if (engine == 3) { int r = MCTS(q, budget); if (r >= 0) move = r; }
    used = double(clock() - start) / CLOCKS_PER_SEC;
    return move;
}
void Reset() {
    g = Fresh(starter); hist.clear(); heat.clear(); pos = nodes = depthDone = matchLeft = 0;
    paused = counted = scored = replay = matchActive = false;
    anim = 1; spinAngle = 0; lastMove = -1; pickSub = -1;
    used = 0; secs = 0; began = clock();
}
void Count() {
    if (!g.win || counted) return;
    counted = scored = true; uStreak = streak; uLast = lastWinner; uBest = best;
    score[g.win]++; secs = (int)((clock() - began) / CLOCKS_PER_SEC);
    if (mode == 1) streak = g.win == 1 ? streak + 1 : 0;
    else streak = g.win == 3 ? 0 : g.win == lastWinner ? streak + 1 : 1;
    lastWinner = g.win;
    if (streak > best) { best = streak; ofstream("best.txt") << best; }
}
void Uncount() {
    if (!scored) return;
    score[g.win]--; streak = uStreak; lastWinner = uLast;
    if (best != uBest) { best = uBest; ofstream("best.txt") << best; }
    scored = counted = false;
}
void Move(int m) {
    if (m < 0) return;
    hist.resize(pos); hist.push_back(m); pos++; Play(g, m);
    anim = 0; lastMove = m; pickSub = -1;
    Count();
}
void Human(int m) {
    vector<int> v = Moves(g);
    if (!paused && !replay && !matchLeft && !g.win && (mode == 0 || g.turn == 1)
        && find(v.begin(), v.end(), m) != v.end()) Move(m);
}
void Step(int dir) {
    if (matchLeft) return;
    int p = pos;
    do p += dir;
    while (p > 0 && p < (int)hist.size() && mode == 1 && (p % 2 ? 3 - starter : starter) != 1);
    if (p < 0 || p > (int)hist.size()) return;
    Uncount();
    pos = p; g = Fresh(starter); anim = 1; lastMove = -1; pickSub = -1; heat.clear();
    for (int i = 0; i < pos; i++) Play(g, hist[i]);
    if (pos > 0) lastMove = hist[pos - 1];
    if (!g.win) counted = false;
    Count();
}
void OnTimer(int value) {
    if (!paused) {
        if (g.win && view3D) spinAngle = fmodf(spinAngle + 3.5f, 360.0f);
        if (anim < 1) anim = min(1.0f, anim + (replay ? 0.02f : 0.05f));
        else if (matchLeft && matchActive) {
            if (matchGame.win) {
                res[matchGame.win]++;
                --matchLeft;
                if (matchLeft > 0) matchGame = Fresh(matchLeft % 2 ? 2 : 1);
                else matchActive = false;
                g = matchGame; lastMove = -1; anim = 1;
                heat.clear(); nodes = depthDone = 0; used = 0;
            } else {
                int engine = matchGame.turn == 1 ? levelX : level;
                int chosen = Pick(matchGame, engine, 0.005);
                if (chosen >= 0) {
                    Play(matchGame, chosen);
                    lastMove = chosen; anim = 0;
                }
                g = matchGame;
            }
        } else if (replay) {
            if (pos < (int)hist.size()) {
                int replayMove = hist[pos++]; Play(g, replayMove);
                lastMove = replayMove; anim = 0;
            } else { replay = false; counted = g.win != 0; }
        } else if (mode == 1 && g.turn == 2 && !g.win) {
            int chosen = Pick(g, level, 0.5);
            if (chosen >= 0) Move(chosen);
        }
    }
    glutPostRedisplay();
    glutTimerFunc(16, OnTimer, 0);
}
void Text(float x, float y, const char* s) {
    glRasterPos2f(x, y);
    while (*s) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *s++);
}
void Seg(float x1, float y1, float x2, float y2) {
    glBegin(GL_LINES); glVertex2f(x1, y1); glVertex2f(x2, y2); glEnd();
}
void Box(float x, float y, float w, float h) { glRectf(x, y, x + w, y + h); }
void Mark(int p, float x, float y, float r, float t) {
    t = max(0.0f, min(t, 1.0f));
    if (p == 1) {
        glColor3f(1, 0.2f, 0.2f);
        float a = min(t * 2, 1.0f), b = t * 2 - 1;
        Seg(x - r, y + r, x - r + 2 * r * a, y + r - 2 * r * a);
        if (b > 0) Seg(x + r, y + r, x + r - 2 * r * b, y + r - 2 * r * b);
    } else if (p == 2) {
        glColor3f(0.2f, 0.6f, 1);
        glBegin(GL_LINE_STRIP);
        for (int i = 0; i <= (int)(40 * t); i++)
            glVertex2f(x + r * cos(i * 0.157f), y + r * sin(i * 0.157f));
        glEnd();
    }
}
float Squash(double v) {
    return (float)(v < 0 ? -log10(1 - v) : log10(1 + v));
}
bool IsWinningMark(const Game& q, int m) {
    if (q.win != 1 && q.win != 2) return false;
    int index = q.ult ? m / 9 : m;
    int count = q.ult ? 3 : q.k;
    if (count <= 1) return index == q.from;
    int step = (q.to - q.from) / (count - 1);
    for (int i = 0; i < count; ++i)
        if (index == q.from + i * step) return true;
    return false;
}
void Draw2DBoard() {
    int N = g.ult ? 9 : g.n, sub = g.next >= 0 ? g.next : pickSub;
    float cell = 600.0f / N;
    if (g.ult && sub >= 0 && !g.win) {
        glColor3f(0.15f, 0.2f, 0.45f);
        Box(sub % 3 * 200.0f, 400 - sub / 3 * 200.0f, 200, 200);
    }
    glColor3f(1, 1, 1);
    for (int i = 1; i < N; i++) {
        glLineWidth(g.ult && i % 3 == 0 ? 6.0f : 2.0f);
        Seg(i * cell, 0, i * cell, 600);
        Seg(0, i * cell, 600, i * cell);
    }
    glLineWidth(5);
    for (int m = 0; m < N * N; m++) {
        if (g.b[m]) {
            float t = (m == lastMove) ? anim : 1.0f;
            Mark(g.b[m], (Col(g, m) + 0.5f) * cell,
                 600 - (Row(g, m) + 0.5f) * cell, cell * 0.3f, t);
        }
    }
    if (g.ult) {
        glLineWidth(10);
        for (int i = 0; i < 9; i++)
            if (g.big[i] == 1 || g.big[i] == 2)
                Mark(g.big[i], i % 3 * 200 + 100.0f,
                     500 - i / 3 * 200.0f, 80, 1);
    }
    if (g.win == 1 || g.win == 2) {
        int n = g.ult ? 3 : g.n;
        float c = 600.0f / n, a = min(anim, 1.0f);
        float x1, y1, x2, y2;
        if (g.ult) {
            x1 = (g.from % 3 + 0.5f) * c;
            y1 = 600 - (g.from / 3 + 0.5f) * c;
            x2 = (g.to % 3 + 0.5f) * c;
            y2 = 600 - (g.to / 3 + 0.5f) * c;
        } else {
            x1 = (g.from % n + 0.5f) * c;
            y1 = 600 - (g.from / n + 0.5f) * c;
            x2 = (g.to % n + 0.5f) * c;
            y2 = 600 - (g.to / n + 0.5f) * c;
        }
        glColor3f(1, 1, 0);
        Seg(x1, y1, x1 + a * (x2 - x1), y1 + a * (y2 - y1));
    }
}
void Draw3DCube(float x, float y, float z, float sx, float sy, float sz) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(sx, sy, sz);
    glutSolidCube(1.0);
    glPopMatrix();
}
void Draw3DMark(int p, float x, float y, float cell, float scale, bool spin) {
    glPushMatrix();
    glTranslatef(x, y, 0.10f);
    glScalef(scale, scale, scale);
    if (spin) {
        if (p == 1) glRotatef(spinAngle, 0, 0, 1);
        else glRotatef(spinAngle, 1, 0, 0);
    }
    if (p == 1) {
        glColor3f(1.0f, 0.12f, 0.12f);
        glPushMatrix();
        glRotatef(45, 0, 0, 1);
        glScalef(cell * 0.78f, cell * 0.15f, cell * 0.16f);
        glutSolidCube(1.0);
        glPopMatrix();
        glPushMatrix();
        glRotatef(-45, 0, 0, 1);
        glScalef(cell * 0.78f, cell * 0.15f, cell * 0.16f);
        glutSolidCube(1.0);
        glPopMatrix();
    } else if (p == 2) {
        glColor3f(0.15f, 0.55f, 1.0f);
        glutSolidTorus(cell * 0.075f, cell * 0.29f, 18, 36);
    }
    glPopMatrix();
}
// Camera is above the midpoint of a straight edge, not a board corner.
void Set3DView(int N, int w, int h) {
    float aspect = (float)w / max(h, 1);
    float distance = N * 0.36f + N * 1.85f / aspect + 0.3f;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(36.0, aspect, 0.1, 100.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt(0, -distance * 0.7071f, distance * 0.7071f,
              0, 0, 0, 0, 0, 1);
}
void Draw3DBoard() {
    int N = g.ult ? 9 : g.n;
    int vpW = max(1, winW * 600 / 850), vpH = max(1, winH * 600 / 700);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_NORMALIZE);
    glShadeModel(GL_SMOOTH);
    Set3DView(N, vpW, vpH);
    GLfloat lightPos[] = { -5.0f, -7.0f, 12.0f, 1.0f };
    GLfloat ambient[] = { 0.42f, 0.42f, 0.48f, 1.0f };
    GLfloat diffuse[] = { 0.85f, 0.85f, 0.90f, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
    glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse);
    glColor3f(0.08f, 0.12f, 0.28f);
    Draw3DCube(0, 0, -0.09f, N + 0.18f, N + 0.18f, 0.18f);
    glColor3f(0.76f, 0.82f, 0.94f);
    for (int i = 0; i <= N; ++i) {
        float at = -N * 0.5f + i;
        Draw3DCube(0, at, 0.015f, N + 0.08f, 0.055f, 0.10f);
        Draw3DCube(at, 0, 0.015f, 0.055f, N + 0.08f, 0.10f);
    }
    int active = g.next >= 0 ? g.next : pickSub;
    if (g.ult && active >= 0 && !g.win && !g.big[active]) {
        float cx = -3.0f + (active % 3) * 3.0f;
        float cy =  3.0f - (active / 3) * 3.0f;
        glColor3f(0.20f, 0.65f, 1.0f);
        Draw3DCube(cx, cy - 1.5f, 0.12f, 2.85f, 0.045f, 0.06f);
        Draw3DCube(cx, cy + 1.5f, 0.12f, 2.85f, 0.045f, 0.06f);
        Draw3DCube(cx - 1.5f, cy, 0.12f, 0.045f, 2.85f, 0.06f);
        Draw3DCube(cx + 1.5f, cy, 0.12f, 0.045f, 2.85f, 0.06f);
    }
    for (int m = 0; m < N * N; ++m) {
        if (!g.b[m]) continue;
        float wx = Col(g, m) - (N - 1) * 0.5f;
        float wy = (N - 1) * 0.5f - Row(g, m);
        float scale = (m == lastMove) ? (0.15f + 0.85f * anim) : 1.0f;
        Draw3DMark(g.b[m], wx, wy, 1.0f, scale, !g.ult && IsWinningMark(g, m));
    }
    if (g.ult) {
        for (int i = 0; i < 9; ++i) {
            if (g.big[i] == 1 || g.big[i] == 2) {
                float wx = -3.0f + (i % 3) * 3.0f;
                float wy =  3.0f - (i / 3) * 3.0f;
                bool spin = (g.win == 1 || g.win == 2) && IsWinningMark(g, i * 9);
                Draw3DMark(g.big[i], wx, wy, 1.65f, 0.95f, spin);
            } else if (g.big[i] == 3) {
                glColor3f(0.42f, 0.45f, 0.52f);
                Draw3DCube(-3.0f + (i % 3) * 3.0f,
                           3.0f - (i / 3) * 3.0f, 0.14f,
                           0.34f, 0.34f, 0.12f);
            }
        }
    }
    if (g.win == 1 || g.win == 2) {
        int lineN = g.ult ? 3 : g.n;
        float x1, y1, x2, y2;
        if (g.ult) {
            x1 = (g.from % 3) * 3.0f - 3.0f;
            y1 = 3.0f - (g.from / 3) * 3.0f;
            x2 = (g.to % 3) * 3.0f - 3.0f;
            y2 = 3.0f - (g.to / 3) * 3.0f;
        } else {
            x1 = g.from % lineN - (lineN - 1) * 0.5f;
            y1 = (lineN - 1) * 0.5f - g.from / lineN;
            x2 = g.to % lineN - (lineN - 1) * 0.5f;
            y2 = (lineN - 1) * 0.5f - g.to / lineN;
        }
        float a = min(anim, 1.0f);
        glDisable(GL_LIGHTING);
        glLineWidth(7.0f);
        glColor3f(1.0f, 0.95f, 0.1f);
        glBegin(GL_LINES);
        glVertex3f(x1, y1, 0.80f);
        glVertex3f(x1 + a * (x2 - x1), y1 + a * (y2 - y1), 0.80f);
        glEnd();
        glEnable(GL_LIGHTING);
    }
    glDisable(GL_LIGHTING);
    glDisable(GL_COLOR_MATERIAL);
    glDisable(GL_DEPTH_TEST);
}
void OnDisplay() {
    glClearColor(0.04f, 0.06f, 0.2f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (view3D) Draw3DBoard();
    else Draw2DBoard();
    glViewport(0, 0, winW, winH);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, 850, 0, 700);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glColor3f(1, 1, 1);
    char t[220];
    sprintf(t, "Turn: %c    X: %d   O: %d   Draws: %d    Streak: %d   Best: %d",
            g.turn == 1 ? 'X' : 'O', score[1], score[2], score[3], streak, best);
    Text(10, 665, t);
    sprintf(t, "Mode: %s   Board: %s   O AI: %s   X AI: %s   Starts: %c",
            mode ? "vs AI" : "2 Players",
            board == 3 ? "Ultimate" : board == 2 ? "5x5 (4-in-row)" : board ? "4x4" : "3x3",
            names[level], names[levelX], starter == 1 ? 'X' : 'O');
    Text(10, 625, t);
    glColor3f(view3D ? 0.12f : 0.12f, view3D ? 0.48f : 0.32f, view3D ? 0.30f : 0.62f);
    Box(620, 642, 220, 48);
    glColor3f(1, 1, 1);
    Text(644, 660, view3D ? "SWITCH TO 2D" : "SWITCH TO 3D");
    Text(620, 570, "AI Explanation");
    sprintf(t, "Nodes: %d", nodes); Text(620, 540, t);
    sprintf(t, "Depth: %d", depthDone); Text(620, 515, t);
    sprintf(t, "Time: %.2f s", used); Text(620, 490, t);
    double lo = 1e18, hi = -1e18; float cell = 210.0f / (g.ult ? 9 : g.n);
    for (auto& h : heat) {
        lo = min(lo, (double)Squash(h.second));
        hi = max(hi, (double)Squash(h.second));
    }
    for (auto& h : heat) {
        float k = float((Squash(h.second) - lo) / (hi - lo + 0.001));
        float x = 620 + Col(g, h.first) * cell;
        float y = 470 - (Row(g, h.first) + 1) * cell;
        glColor3f(1 - k, k, 0); Box(x, y, cell - 1, cell - 1);
        if (g.ult) continue;
        glColor3f(0, 0, 0);
        if (fabs(h.second) >= 900000) sprintf(t, h.second > 0 ? "W" : "L");
        else if (fabs(h.second) >= 1000) sprintf(t, "%.0fk", h.second / 1000);
        else sprintf(t, "%.0f", h.second);
        Text(x + 3, y + cell / 2 - 6, t);
    }
    glColor3f(1, 1, 1);
    sprintf(t, "Match left: %d", matchLeft); Text(620, 220, t);
    sprintf(t, "X:%d  O:%d  Draw:%d", res[1], res[2], res[3]); Text(620, 195, t);
    const char* help[] = { "1-9 / click: move", "M: mode  B: board", "L: O AI  E: X AI",
                           "S: starter  A: AI match", "U: undo  Y: redo", "F: save  G: replay",
                           "P: pause  R: restart", "V: toggle 2D / 3D" };
    for (int i = 0; i < 8; i++) Text(620, 170 - i * 22.0f, help[i]);
    if (paused || (g.win && anim >= 1 && !replay)) {
        glColor3f(0, 0, 0); Box(120, 40, 360, 150); glColor3f(1, 1, 0);
        if (paused) Text(230, 110, "PAUSED - press P");
        else {
            Text(250, 160, g.win == 3 ? "DRAW!" : g.win == 1 ? "X WINS!" : "O WINS!");
            sprintf(t, "Moves: %d   Time: %d s", pos, secs); Text(200, 125, t);
            sprintf(t, "X: %d  O: %d  Draws: %d  Best: %d", score[1], score[2], score[3], best);
            Text(160, 95, t); Text(220, 60, "R: new game");
        }
    }
    glutSwapBuffers();
}
void OnKeyPress(unsigned char key, int x, int y) {
    if (key == 27) exit(0);
    char k = (char)(key | 32);
    if (k == 'p') paused = !paused;
    if (k == 'r') Reset();
    if (k == 'v') { view3D = !view3D; }
    if (paused) { glutPostRedisplay(); return; }
    if (k == 'm') { mode = !mode; streak = lastWinner = 0; Reset(); }
    if (k == 'b') { board = (board + 1) % 4; Reset(); }
    if (k == 's') { starter = 3 - starter; Reset(); }
    if (k == 'l' && !matchLeft) level = (level + 1) % 4;
    if (k == 'e' && !matchLeft) levelX = (levelX + 1) % 4;
    if (k == 'a') {
        Reset(); res[1] = res[2] = res[3] = 0;
        matchLeft = 100; matchGame = Fresh(1); g = matchGame; matchActive = true;
    }
    if (k == 'u') { replay = false; Step(-1); }
    if (k == 'y') Step(1);
    if (k == 'f') {
        ofstream f("game.txt");
        if (f) {
            f << "TTT2 " << board << ' ' << starter << ' ' << mode << ' ' << level << ' ' << levelX;
            for (int i = 0; i < pos; i++) f << ' ' << hist[i];
        }
    }
    if (k == 'g') {
        ifstream f("game.txt"); int b, s, md, lv, lvx = 2, m;
        string tag;
        if (f >> tag) {
            bool newFormat = tag == "TTT2";
            bool headerOK = false;
            if (newFormat) headerOK = bool(f >> b >> s >> md >> lv >> lvx);
            else {
                try { b = stoi(tag); headerOK = bool(f >> s >> md >> lv); }
                catch (...) { headerOK = false; }
            }
            if (headerOK && b >= 0 && b < 4 && (s == 1 || s == 2)
                && (md == 0 || md == 1) && lv >= 0 && lv < 4) {
                if (lvx < 0 || lvx >= 4) lvx = 2;
                board = b; starter = s; mode = md; level = lv; levelX = lvx;
                Reset(); replay = counted = true;
                Game q = g;
                while (f >> m) {
                    vector<int> v = Moves(q);
                    if (q.win || find(v.begin(), v.end(), m) == v.end()) break;
                    Play(q, m); hist.push_back(m);
                }
            }
        }
    }
    if (key >= '1' && key <= '9') {
        int d = key - '1', sub = g.next >= 0 ? g.next : pickSub;
        if (g.ult) {
            if (sub < 0) { if (!g.big[d]) pickSub = d; }
            else { Human(sub * 9 + d); pickSub = -1; }
        } else if (g.n == 3) Human(d);
        else if (pickSub < 0) { if (d < g.n) pickSub = d; }
        else { if (d < g.n) Human(pickSub * g.n + d); pickSub = -1; }
    }
    glutPostRedisplay();
}
int Pick3DCell(int x, int y) {
    int w = max(1, winW * 600 / 850), h = max(1, winH * 600 / 700);
    if (x < 0 || x >= w || y < winH - h || y >= winH) return -1;
    int N = g.ult ? 9 : g.n, vp[4];
    double model[16], projection[16], ax, ay, az, bx, by, bz;
    Set3DView(N, w, h);
    glGetDoublev(GL_MODELVIEW_MATRIX, model);
    glGetDoublev(GL_PROJECTION_MATRIX, projection);
    glGetIntegerv(GL_VIEWPORT, vp);
    gluUnProject(x, winH - y, 0, model, projection, vp, &ax, &ay, &az);
    gluUnProject(x, winH - y, 1, model, projection, vp, &bx, &by, &bz);
    if (fabs(bz - az) < 1e-9) return -1;
    double t = -az / (bz - az), wx = ax + t * (bx - ax), wy = ay + t * (by - ay);
    int col = (int)floor(wx + N * 0.5), row = (int)floor(N * 0.5 - wy);
    if (col < 0 || col >= N || row < 0 || row >= N) return -1;
    if (!g.ult) return row * N + col;
    return (row / 3 * 3 + col / 3) * 9 + (row % 3 * 3 + col % 3);
}

void OnMouse(int button, int state, int x, int y) {
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) return;
    int lx = x * 850 / max(winW, 1);
    int ly = y * 700 / max(winH, 1);
    if (lx >= 620 && lx <= 840 && ly >= 5 && ly <= 58) {
        view3D = !view3D; glutPostRedisplay(); return;
    }
    if (view3D) {
        int m = Pick3DCell(x, y);
        if (m >= 0) Human(m);
        glutPostRedisplay();
        return;
    }
    if (lx >= 600 || ly < 100 || ly >= 700) return;
    int N = g.ult ? 9 : g.n;
    int col = lx * N / 600;
    int row = (ly - 100) * N / 600;
    if (col < 0 || col >= N || row < 0 || row >= N) return;
    int m;
    if (!g.ult) m = row * g.n + col;
    else {
        int sub = (row / 3) * 3 + col / 3;
        int cell = (row % 3) * 3 + col % 3;
        m = sub * 9 + cell;
    }
    Human(m);
    glutPostRedisplay();
}
void OnReshape(int w, int h) {
    winW = max(w, 1); winH = max(h, 1);
    glViewport(0, 0, winW, winH);
}
void SetTransformations() {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, 850, 0, 700);
    glMatrixMode(GL_MODELVIEW);
}
void InitGraphics(int argc, char *argv[]) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
    glutInitWindowPosition(100, 50);
    glutInitWindowSize(850, 700);
    glutCreateWindow("Tic-Tac-Toe Master");
    glutDisplayFunc(OnDisplay);
    glutKeyboardFunc(OnKeyPress);
    glutMouseFunc(OnMouse);
    glutReshapeFunc(OnReshape);
    SetTransformations();
    OnTimer(0);
    glutMainLoop();
}
