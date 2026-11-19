#pragma once
#include "raylib.h"
#include <string>

#define PANEL_COLOR (Color){ 30, 30, 42, 255 }
#define BORDER_COLOR (Color){ 60, 60, 80, 255 }
#define TITLE_BAR_COLOR (Color){ 45, 45, 60, 255 }

class Widget
{
    protected: 
        Rectangle bounds;
        std::string title;
    public:
        Widget(float x, float y, float width, float height, const std::string& widgetTitle)
        {
            bounds = { x, y, width, height };
            title = widgetTitle;
        }

        virtual ~Widget() = default;

        virtual void Update() = 0;
        virtual void drawContent() = 0;

        virtual void renderContainer()
        {
            Color panelColor = PANEL_COLOR;
            Color borderColor = BORDER_COLOR;
            Color titleBarColor = TITLE_BAR_COLOR;

            DrawRectangleRec(bounds, panelColor);
            DrawRectangleLinesEx(bounds, 2, borderColor);

            Rectangle titleBar = { bounds.x, bounds.y, bounds.width, 30.0f };
            DrawRectangleRec(titleBar, titleBarColor);
            
            DrawText(title.c_str(), (int)titleBar.x + 10, (int)titleBar.y + 8, 14, RAYWHITE);

            drawContent();
        }

        void setPosition(float x, float y)
        {
            bounds.x = x;
            bounds.y = y;
        }

        Rectangle GetBounds() const { return bounds; }
};