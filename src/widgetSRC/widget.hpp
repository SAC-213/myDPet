#pragma once
#include "raylib"
#include <string>

#define PANEL_COLOR 
#define BORDER_COLOR 
#define TITLE_BAR_COLOR 

class Widget
{
    protected: 
        Rectangle bounds;
        std::string title;
    public:
    Widget(float topLeft, float topRight, float bottomLeft, float bottomRight, const std::string& widgetTitle)
    {
        bounds = {topLeft, topRight, bottomLeft, bottomRight};
        title = widgetTitle;
    }

    virtual ~Widget() = default;

    virtual void Update() = 0;
    virtual void drawContent() = 0;

    virtual void renderContainter()
    {
        Color panelColor = PANEL_COLOR;
        Color borderColor = BORDER_COLOR;
        Color titleBarColor = TITLE_BAR_COLOR;

        DrawRectangleRec(bounds, panelColor);
        DrawRectagleLinesEx(bounds, 2, borderColor);

        Rectangle titleBar = {bounds.x, bounds.y,bonds.width}
        DrawRectangleRec(titleBar, titleBarColor);
        DrawText(title.c_str(), (int)titlebar.x + 10, (int)titlebar.y + 8, 14, RAYWHITE);


        drawContent();
    }

    void setPosition(float x, float y)
    {
        bounds.x = x;
        bounds.y = y;
    }

    Rectangle GetBounds() const { return bounds; }
};