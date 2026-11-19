#pragma once
#include "raylib.h"
#include "../widgetSrc/widget.hpp"
#include <memory>
#include <vector>
#include <string>
#include <algorithm>

#define MENU_BTN_NORMAL_COLOR     (Color){ 45, 45, 60, 255 }
#define MENU_BTN_HOVER_COLOR      (Color){ 70, 130, 180, 255 }
#define MENU_BTN_BORDER_COLOR     (Color){ 90, 110, 140, 255 }

#define DROPDOWN_BG_COLOR         (Color){ 25, 25, 35, 240 }
#define DROPDOWN_BORDER_COLOR     (Color){ 60, 60, 80, 255 }

#define ITEM_OPEN_HOVER_COLOR     (Color){ 50, 110, 70, 255 }
#define ITEM_OPEN_NORMAL_COLOR    (Color){ 40, 90, 60, 255 }
#define ITEM_CLOSED_HOVER_COLOR   (Color){ 50, 50, 70, 255 }
#define ITEM_CLOSED_NORMAL_COLOR  (Color){ 35, 35, 45, 255 }

struct widgetData
{
    std::string name;
    std::shared_ptr<Widget> instance;
    bool isOpen;
};

class widgetMenu
{
    private:
        std::vector<widgetData> aviableWidgets;
        bool isMenuOpen = false;
        Vector2 menuPosition = { 15.0f, 15.0f };

    public:
        void registerWidget(const std::string& name, const std::shared_ptr<Widget>& instance)
        {
            aviableWidgets.push_back({name, instance, false});
        }

        bool hasActiveOverlay() const
        {
            if (isMenuOpen) return true;
            for (const auto& w : aviableWidgets)
            {
                if (w.isOpen) return true;
            }
            return false;
        }

        void update()
        {
            for (auto& w : aviableWidgets)
            {
                if (w.isOpen)
                {
                    w.instance->Update();
                }
            }
        }

        void renderAndHandleMenu()
        {
            Vector2 mousePos = GetMousePosition();

            const float btnSize = 50.0f;
            const float panelWidth = 180.0f;
            const float panelHeight = 40.0f + (static_cast<float>(aviableWidgets.size()) * 35.0f);
            const float totalMenuWidth = std::max(btnSize, panelWidth);
            const float totalMenuHeight = 60.0f + panelHeight;

            if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
            {
                isMenuOpen = !isMenuOpen;
                if (isMenuOpen)
                {
                    float winW = static_cast<float>(GetScreenWidth());
                    float winH = static_cast<float>(GetScreenHeight());
                    const float margin = 10.0f;

                    float clampedX = std::clamp(mousePos.x, margin, std::max(margin, winW - totalMenuWidth - margin));
                    float clampedY = std::clamp(mousePos.y, margin, std::max(margin, winH - totalMenuHeight - margin));
                    menuPosition = { clampedX, clampedY };
                }
            }

            if (isMenuOpen)
            {
                Rectangle menuButtonRect = { menuPosition.x, menuPosition.y, btnSize, btnSize };
                bool hoverMenuButton = CheckCollisionPointRec(mousePos, menuButtonRect);

                Color btnColor = hoverMenuButton ? MENU_BTN_HOVER_COLOR : MENU_BTN_NORMAL_COLOR;

                DrawRectangleRounded(menuButtonRect, 0.3f, 4, btnColor);
                DrawRectangleRoundedLines(menuButtonRect, 0.3f, 4, 2, MENU_BTN_BORDER_COLOR);
                
                DrawText("MENU", (int)menuButtonRect.x + 8, (int)menuButtonRect.y + 18, 10, RAYWHITE);

                float panelX = menuPosition.x;
                float panelY = menuPosition.y + 60.0f;

                Rectangle dropdownPanel = { panelX, panelY, panelWidth, panelHeight };
                
                DrawRectangleRounded(dropdownPanel, 0.1f, 4, DROPDOWN_BG_COLOR);
                DrawRectangleRoundedLines(dropdownPanel, 0.1f, 4, 2, DROPDOWN_BORDER_COLOR);

                DrawText("Widgets Disponibles", (int)panelX + 12, (int)panelY + 10, 12, LIGHTGRAY);

                float itemY = panelY + 32;
                for (size_t i = 0; i < aviableWidgets.size(); i++)
                {
                    Rectangle itemRect = { panelX + 10, itemY, panelWidth - 20, 28 };
                    bool hoverItem = CheckCollisionPointRec(mousePos, itemRect);

                    Color itemColor;
                    if (aviableWidgets[i].isOpen) 
                    {
                        itemColor = hoverItem ? ITEM_OPEN_HOVER_COLOR : ITEM_OPEN_NORMAL_COLOR;
                    } 
                    else 
                    {
                        itemColor = hoverItem ? ITEM_CLOSED_HOVER_COLOR : ITEM_CLOSED_NORMAL_COLOR;
                    }

                    DrawRectangleRec(itemRect, itemColor);
                    
                    std::string displayText = aviableWidgets[i].name + (aviableWidgets[i].isOpen ? " [ON]" : "");
                    DrawText(displayText.c_str(), (int)itemRect.x + 8, (int)itemRect.y + 7, 10, RAYWHITE);

                    if (hoverItem && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
                    {
                        aviableWidgets[i].isOpen = !aviableWidgets[i].isOpen;
                    }

                    itemY += 32;
                }
            }

            for (auto& w : aviableWidgets)
            {
                if (w.isOpen)
                {
                    w.instance->renderContainer();
                }
            }
        }
};