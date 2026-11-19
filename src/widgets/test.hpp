//esta prueba está vibecodeada porque necesitaba ver que si se pudiera integrar

#pragma once
#include "raylib.h"
#include "../widgetSrc/widget.hpp"
#include <vector>

class CircleTestWidget : public Widget
{
    private:
        std::vector<Color> palette;
        int colorIndex = 0;

    public:
        CircleTestWidget(float x, float y, float width, float height)
            : Widget(x, y, width, height, "Prueba: Circulo Click")
        {
            palette = {
                (Color){ 75, 200, 120, 255 }, 
                (Color){ 230, 75, 75, 255 },  
                (Color){ 75, 150, 230, 255 }, 
                (Color){ 235, 180, 50, 255 }  
            };
        }

        void Update() override
        {
            Rectangle contentArea = {
                bounds.x,
                bounds.y + 30.0f,
                bounds.width,
                bounds.height - 30.0f
            };

            Vector2 mousePos = GetMousePosition();

            if (CheckCollisionPointRec(mousePos, contentArea) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            {
                colorIndex = (colorIndex + 1) % static_cast<int>(palette.size());
            }
        }

        void drawContent() override
        {
            float contentTop = bounds.y + 30.0f;
            float contentHeight = bounds.height - 30.0f;

            float centerX = bounds.x + (bounds.width * 0.5f);
            float centerY = contentTop + (contentHeight * 0.5f);
            float radius = std::min(bounds.width, contentHeight) * 0.22f;

            DrawCircleV({ centerX, centerY }, radius, palette[colorIndex]);
            DrawCircleLines(static_cast<int>(centerX), static_cast<int>(centerY), radius, RAYWHITE);

            DrawText("Click dentro para cambiar color", static_cast<int>(bounds.x + 12.0f), static_cast<int>(contentTop + 10.0f), 12, LIGHTGRAY);
        }
};