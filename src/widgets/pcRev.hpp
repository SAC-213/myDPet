#pragma once
// Widget "Revision de la computadora": CPU, RAM, disco, GPU y bateria.
// Windows: usa la API de Windows. Linux: lee /proc.

#ifdef _WIN32
    #define WIN32_LEAN_AND_MEAN
    #define NOMINMAX
    #define NOGDI    // evita choques de nombres con raylib (Rectangle, DrawText, CloseWindow...)
    #define NOUSER
    #include <windows.h>
#elif defined(__linux__)
    #include <sys/statvfs.h>
#endif

#include "raylib.h"
#include "../widgetSrc/widget.hpp"
#include <string>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <cstdio>

class SystemCheckWidget : public Widget
{
    private:
        // valores actuales
        float  cpuPct = 0.0f, ramPct = 0.0f, diskPct = 0.0f;
        double ramUsedGB = 0, ramTotalGB = 0, diskUsedGB = 0, diskTotalGB = 0;
        std::string cpuName = "Desconocido", gpuName = "Desconocida", battery = "N/D";
        double lastSample = 0.0;

        // para calcular el uso de CPU entre dos muestras
        unsigned long long prevIdle = 0, prevTotal = 0;

        static std::string cut(const std::string& s, size_t n)
        {
            return s.size() > n ? s.substr(0, n - 3) + "..." : s;
        }

#ifdef _WIN32
        static std::string regString(const char* key, const char* value)
        {
            char buf[256]; DWORD size = sizeof(buf);
            if (RegGetValueA(HKEY_LOCAL_MACHINE, key, value, RRF_RT_REG_SZ, nullptr, buf, &size) == ERROR_SUCCESS)
                return std::string(buf);
            return "";
        }

        static unsigned long long ft(const FILETIME& f)
        {
            return ((unsigned long long)f.dwHighDateTime << 32) | f.dwLowDateTime;
        }

        void loadStaticInfo()
        {
            std::string n = regString("HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", "ProcessorNameString");
            if (!n.empty()) cpuName = n;

            for (int i = 0; i < 10; i++)
            {
                char key[160];
                std::snprintf(key, sizeof(key),
                    "SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}\\%04d", i);
                std::string g = regString(key, "DriverDesc");
                if (!g.empty()) { gpuName = g; break; }
            }
        }

        void sample()
        {
            // CPU
            FILETIME idle, kernel, user;
            if (GetSystemTimes(&idle, &kernel, &user))
            {
                unsigned long long i = ft(idle), t = ft(kernel) + ft(user);   // kernel ya incluye idle
                unsigned long long dI = i - prevIdle, dT = t - prevTotal;
                if (prevTotal != 0 && dT > 0) cpuPct = 100.0f * (1.0f - (float)dI / (float)dT);
                prevIdle = i; prevTotal = t;
            }
            // RAM
            MEMORYSTATUSEX m; m.dwLength = sizeof(m);
            if (GlobalMemoryStatusEx(&m))
            {
                ramTotalGB = m.ullTotalPhys / 1073741824.0;
                ramUsedGB  = (m.ullTotalPhys - m.ullAvailPhys) / 1073741824.0;
                ramPct     = (float)m.dwMemoryLoad;
            }
            // Disco C:
            ULARGE_INTEGER avail, total, freeB;
            if (GetDiskFreeSpaceExA("C:\\", &avail, &total, &freeB) && total.QuadPart > 0)
            {
                diskTotalGB = total.QuadPart / 1073741824.0;
                diskUsedGB  = (total.QuadPart - freeB.QuadPart) / 1073741824.0;
                diskPct     = 100.0f * (float)(diskUsedGB / diskTotalGB);
            }
            // Bateria
            SYSTEM_POWER_STATUS sps;
            if (GetSystemPowerStatus(&sps))
            {
                if (sps.BatteryFlag == 128 || sps.BatteryLifePercent == 255) battery = "Sin bateria (corriente)";
                else battery = std::to_string((int)sps.BatteryLifePercent) + "%" +
                               (sps.ACLineStatus == 1 ? " (cargando)" : " (descargando)");
            }
        }
#elif defined(__linux__)
        void loadStaticInfo()
        {
            std::ifstream f("/proc/cpuinfo"); std::string line;
            while (std::getline(f, line))
                if (line.rfind("model name", 0) == 0)
                {
                    size_t p = line.find(':');
                    if (p != std::string::npos) cpuName = line.substr(p + 2);
                    break;
                }
            gpuName = "No disponible en Linux";
        }

        void sample()
        {
            // CPU
            std::ifstream s("/proc/stat"); std::string tag;
            unsigned long long u, n, sy, id, io, ir, so, st;
            if (s >> tag >> u >> n >> sy >> id >> io >> ir >> so >> st)
            {
                unsigned long long idleAll = id + io, total = u + n + sy + id + io + ir + so + st;
                unsigned long long dI = idleAll - prevIdle, dT = total - prevTotal;
                if (prevTotal != 0 && dT > 0) cpuPct = 100.0f * (1.0f - (float)dI / (float)dT);
                prevIdle = idleAll; prevTotal = total;
            }
            // RAM
            std::ifstream mi("/proc/meminfo"); std::string k, unit; double v, tot = 0, av = 0;
            while (mi >> k >> v >> unit)
            {
                if (k == "MemTotal:") tot = v;
                if (k == "MemAvailable:") av = v;
            }
            if (tot > 0)
            {
                ramTotalGB = tot / 1048576.0; ramUsedGB = (tot - av) / 1048576.0;
                ramPct = 100.0f * (float)((tot - av) / tot);
            }
            // Disco /
            struct statvfs d;
            if (statvfs("/", &d) == 0)
            {
                double t = (double)d.f_blocks * d.f_frsize, fr = (double)d.f_bfree * d.f_frsize;
                diskTotalGB = t / 1073741824.0; diskUsedGB = (t - fr) / 1073741824.0;
                diskPct = t > 0 ? 100.0f * (float)((t - fr) / t) : 0.0f;
            }
            battery = "N/D";
        }
#else
        void loadStaticInfo() {}
        void sample() {}
#endif

        static Color levelColor(float p)
        {
            if (p < 60) return Color{ 75, 200, 120, 255 };
            if (p < 85) return Color{ 235, 180, 50, 255 };
            return Color{ 230, 75, 75, 255 };
        }

        void bar(const char* label, float pct, const std::string& detail, float x, float y, float w) const
        {
            pct = std::clamp(pct, 0.0f, 100.0f);
            DrawText(TextFormat("%s %.0f%%", label, pct), (int)x, (int)y, 12, RAYWHITE);
            DrawText(detail.c_str(), (int)(x + 78), (int)y, 10, LIGHTGRAY);
            Rectangle back = { x, y + 15, w, 10 };
            DrawRectangleRec(back, Color{ 20, 25, 40, 255 });
            DrawRectangleRec({ back.x, back.y, back.width * pct / 100.0f, back.height }, levelColor(pct));
            DrawRectangleLinesEx(back, 1.0f, GRAY);
        }

    public:
        SystemCheckWidget(float x, float y, float width, float height)
            : Widget(x, y, width, height, "Revision de la computadora")
        {
            loadStaticInfo();
            sample();
            lastSample = GetTime();
        }

        void Update() override
        {
            if (GetTime() - lastSample >= 1.0)   // se actualiza cada segundo
            {
                sample();
                lastSample = GetTime();
            }
        }

        void drawContent() override
        {
            float x = bounds.x + 12.0f, w = bounds.width - 24.0f, y = bounds.y + 38.0f;

            DrawText(cut("CPU: " + cpuName, 46).c_str(), (int)x, (int)y, 10, LIGHTGRAY);
            y += 16;
            bar("CPU", cpuPct, "", x, y, w);
            y += 34;
            bar("RAM", ramPct, TextFormat("%.1f / %.1f GB", ramUsedGB, ramTotalGB), x, y, w);
            y += 34;
            bar("Disco", diskPct, TextFormat("%.0f / %.0f GB", diskUsedGB, diskTotalGB), x, y, w);
            y += 36;

            DrawText(cut("GPU: " + gpuName, 46).c_str(), (int)x, (int)y, 10, LIGHTGRAY);
            y += 16;
            DrawText(("Bateria: " + battery).c_str(), (int)x, (int)y, 10, LIGHTGRAY);
            y += 22;

            bool alerta = cpuPct > 85 || ramPct > 85 || diskPct > 90;
            DrawText(alerta ? "Atencion: uso alto de recursos" : "Todo en orden",
                     (int)x, (int)y, 12, alerta ? Color{ 230, 75, 75, 255 } : Color{ 120, 230, 140, 255 });
        }
};
