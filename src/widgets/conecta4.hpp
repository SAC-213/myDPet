#pragma once
#include "raylib.h"
#include "../widgetSrc/widget.hpp"
#include <array>
#include <string>
#include <algorithm>

// Conecta 4 (6x7) 
class Connect4Widget : public Widget
{
    private:
        static constexpr int   F = 6, C = 7, INF = 1000000;
        static constexpr char  PC = 'O', HU = 'X';
        static constexpr float BAR   = 30.0f;   
        static constexpr float PANEL = 80.0f;   
        static constexpr std::array<int, C> orden = {3, 2, 4, 1, 5, 0, 6}; 
        static constexpr int D[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};

        char t[F][C];                
        int  prof = 5;               
        bool poda = true;             
        long nodos = 0;               
        bool turnoPC = false;
        int  fin = 0;                 
        int  espera = 0;              
        int  ult[2] = {-1, -1};       
        int  win[4][2];               
        std::string info, vals;       

        // juego
        int poner(int c, char p) {
            for (int i = F - 1; i >= 0; i--)
                if (t[i][c] == ' ') { t[i][c] = p; return i; }
            return -1;
        }

        int cuenta(int f, int c, int df, int dc, char p) {
            int n = 0;
            while (f >= 0 && f < F && c >= 0 && c < C && t[f][c] == p) { n++; f += df; c += dc; }
            return n;
        }

        bool gana(char p, bool marca = false) {
            for (int i = 0; i < F; i++)
                for (int j = 0; j < C; j++)
                    for (auto& d : D)
                        if (cuenta(i, j, d[0], d[1], p) >= 4) {
                            if (marca)
                                for (int k = 0; k < 4; k++) { win[k][0] = i + k * d[0]; win[k][1] = j + k * d[1]; }
                            return true;
                        }
            return false;
        }

        bool lleno() {
            for (int j = 0; j < C; j++) if (t[0][j] == ' ') return false;
            return true;
        }

        int ventana(int f, int c, int df, int dc) {
            int p = 0, h = 0;
            for (int k = 0; k < 4; k++) {
                char x = t[f + k * df][c + k * dc];
                if (x == PC) p++; else if (x == HU) h++;
            }
            if (p && h) return 0;          
            if (p == 3) return 5;
            if (p == 2) return 2;
            if (h == 3) return -4;
            return 0;
        }

        int eval() {
            int s = 0;
            for (int i = 0; i < F; i++)                 
                s += (t[i][3] == PC) ? 3 : (t[i][3] == HU) ? -3 : 0;
            for (int i = 0; i < F; i++)                 
                for (int j = 0; j < C; j++)
                    for (auto& d : D) {
                        int f2 = i + 3 * d[0], c2 = j + 3 * d[1];
                        if (f2 >= 0 && f2 < F && c2 >= 0 && c2 < C) s += ventana(i, j, d[0], d[1]);
                    }
            return s;
        }

        int mm(int d, int a, int b, bool max) {
            nodos++;
            if (gana(PC)) return  INF + d;
            if (gana(HU)) return -INF - d;
            if (d == 0 || lleno()) return eval();
            int v = max ? -2 * INF : 2 * INF;
            for (int c : orden) {
                int f = poner(c, max ? PC : HU);      
                if (f < 0) continue;                  
                int r = mm(d - 1, a, b, !max);        
                t[f][c] = ' ';                        
                if (max) { if (r > v) v = r; if (v > a) a = v; }   
                else     { if (r < v) v = r; if (v < b) b = v; }   
                if (poda && a >= b) break;            
            }
            return v;
        }

        int mejor() {
            int bc = -1, bv = -2 * INF;
            nodos = 0; vals = "Minimax: ";
            for (int c : orden) {
                int f = poner(c, PC);
                if (f < 0) continue;
                int v = mm(prof - 1, -2 * INF, 2 * INF, false);
                t[f][c] = ' ';
                vals += TextFormat("c%d=%d ", c + 1, v);
                if (v > bv) { bv = v; bc = c; }
            }
            return bc;
        }

        static int ajusta(int p) { return p < 1 ? 1 : (p > 12 ? 12 : p); }

        void nuevo(bool pc) {
            for (auto& fila : t) for (char& x : fila) x = ' ';
            turnoPC = pc; fin = 0; espera = 15;
            ult[0] = ult[1] = -1;
            info = vals = "";
        }

        void cierra(char p) {                         
            if (gana(p, true)) fin = (p == HU) ? 1 : 2;
            else if (lleno())  fin = 3;
            else { turnoPC = !turnoPC; espera = 15; }
        }

       
        Rectangle btn(int i) const {                  
            static const float x[5] = {64, 92, 124, 200, 286}, w[5] = {24, 24, 70, 80, 80};
            return { bounds.x + x[i], bounds.y + BAR + 6.0f, w[i], 24.0f };
        }

        float cell() const {
            return std::min(bounds.width / C, (bounds.height - BAR - PANEL - 8.0f) / F);
        }

        Vector2 origen() const {                      
            float cs = cell(), ah = bounds.height - BAR - PANEL;
            return { bounds.x + (bounds.width - cs * C) * 0.5f,
                     bounds.y + BAR + PANEL + (ah - cs * F) * 0.5f };
        }

        int colEn(Vector2 m) const {                  
            Vector2 o = origen(); float cs = cell();
            if (m.x < o.x || m.y < o.y || m.y >= o.y + cs * F) return -1;
            int c = (int)((m.x - o.x) / cs);
            return c < C ? c : -1;
        }

    public:
        Connect4Widget(float x, float y, float width, float height)
            : Widget(x, y, width, height, "Conecta 4: MINIMAX + Alfa-Beta")
        {
            nuevo(false);
        }

        void Update() override
        {
            Vector2 m = GetMousePosition();

            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                if      (CheckCollisionPointRec(m, btn(0))) prof = ajusta(prof - 1);
                else if (CheckCollisionPointRec(m, btn(1))) prof = ajusta(prof + 1);
                else if (CheckCollisionPointRec(m, btn(2))) poda = !poda;
                else if (CheckCollisionPointRec(m, btn(3))) nuevo(false);
                else if (CheckCollisionPointRec(m, btn(4))) nuevo(true);
                else if (fin == 0 && !turnoPC) {                    
                    int c = colEn(m), f = (c >= 0) ? poner(c, HU) : -1;
                    if (f >= 0) { ult[0] = f; ult[1] = c; cierra(HU); }
                }
            }

            if (fin == 0 && turnoPC && --espera <= 0) {            
                double t0 = GetTime();
                int c = mejor(), f = poner(c, PC);
                ult[0] = f; ult[1] = c;
                info = TextFormat("PC: col %d | prof=%d poda=%s | nodos=%ld | %.3f s",
                                  c + 1, prof, poda ? "ON" : "OFF", nodos, GetTime() - t0);
                cierra(PC);
            }
        }

        void drawContent() override
        {
            float top = bounds.y + BAR;
            DrawText(TextFormat("Prof: %d", prof), (int)bounds.x + 10, (int)top + 11, 14, RAYWHITE);
            const char* tx[5] = {"-", "+", poda ? "Poda ON" : "Poda OFF", "Nuevo: Tu", "Nuevo: PC"};
            for (int i = 0; i < 5; i++) {
                Rectangle r = btn(i);
                bool h = CheckCollisionPointRec(GetMousePosition(), r);
                DrawRectangleRec(r, h ? Color{90, 90, 120, 255} : Color{60, 60, 85, 255});
                DrawRectangleLinesEx(r, 1.0f, GRAY);
                DrawText(tx[i], (int)(r.x + (r.width - MeasureText(tx[i], 12)) * 0.5f), (int)r.y + 6, 12, RAYWHITE);
            }
            const char* st = fin == 1 ? "Ganaste (X)!" : fin == 2 ? "Gana la computadora (O)" :
                             fin == 3 ? "Empate" : turnoPC ? "Pensando..." : "Tu turno (X): click en una columna";
            DrawText(st, (int)bounds.x + 10, (int)top + 38, 14, fin ? Color{120, 230, 140, 255} : RAYWHITE);
            DrawText(info.c_str(), (int)bounds.x + 10, (int)top + 55, 10, LIGHTGRAY);
            DrawText(vals.c_str(), (int)bounds.x + 10, (int)top + 67, 10, LIGHTGRAY);

            // --- tablero ---
            float cs = cell(); Vector2 o = origen();
            DrawRectangleRounded({ o.x - 4, o.y - 4, cs * C + 8, cs * F + 8 }, 0.04f, 6, Color{30, 80, 170, 255});

            int hc = (fin == 0 && !turnoPC) ? colEn(GetMousePosition()) : -1;   // columna con hover
            if (hc >= 0) DrawRectangleRec({ o.x + hc * cs, o.y, cs, cs * F }, Fade(WHITE, 0.10f));

            for (int i = 0; i < F; i++)
                for (int j = 0; j < C; j++) {
                    Vector2 p = { o.x + (j + 0.5f) * cs, o.y + (i + 0.5f) * cs };
                    float r = cs * 0.4f;
                    Color c = t[i][j] == HU ? Color{235, 180, 50, 255} :
                              t[i][j] == PC ? Color{230, 75, 75, 255} : Color{20, 25, 40, 255};
                    DrawCircleV(p, r, c);
                    if (i == ult[0] && j == ult[1]) DrawCircleLines((int)p.x, (int)p.y, r, RAYWHITE);
                }

            if (hc >= 0) {                                                      
                int f = F - 1;
                while (f >= 0 && t[f][hc] != ' ') f--;
                if (f >= 0) DrawCircleV({ o.x + (hc + 0.5f) * cs, o.y + (f + 0.5f) * cs }, cs * 0.4f,
                                        Fade(Color{235, 180, 50, 255}, 0.4f));
            }

            if (fin == 1 || fin == 2)                                           
                for (auto& w : win)
                    DrawRing({ o.x + (w[1] + 0.5f) * cs, o.y + (w[0] + 0.5f) * cs },
                             cs * 0.33f, cs * 0.4f, 0.0f, 360.0f, 24, Color{120, 230, 140, 255});
        }
};

//agregar conecta4.hpp
