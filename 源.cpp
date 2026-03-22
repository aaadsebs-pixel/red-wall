#include <iostream>
#include <windows.h>
#include <imm.h>
#pragma comment(lib, "Imm32.lib")
#define NOMINMAX
#include <fstream>
#include <string>
#include <vector>
#include <cstdlib>
#include <algorithm>
#include <cstring>
#include <sstream>
#include <limits>
#include <map>
#include <functional>
#include <graphics.h>
#include <conio.h>

const int MAX_NAME_LENGTH = 50;
const int MAX_MEMBERS = 500;
const int MAX_RESULTS = 100;
const int WINDOW_WIDTH = 1280;
const int WINDOW_HEIGHT = 720;
const int BUTTON_WIDTH = 200;
const int BUTTON_HEIGHT = 50;
const int INPUT_BOX_HEIGHT = 40;
const int FONT_SIZE = 20;
const int TITLE_FONT_SIZE = 28;

#define _CRT_SECURE_NO_WARNINGS

const COLORREF COLOR_BG = 0xF5F5F5;
const COLORREF COLOR_TITLE = 0x2C3E50;
const COLORREF COLOR_BUTTON_NORMAL = 0x3498DB;
const COLORREF COLOR_BUTTON_HOVER = 0x2980B9;
const COLORREF COLOR_BUTTON_CLICK = 0x1ABC9C;
const COLORREF COLOR_TEXT = 0x34495E;
const COLORREF COLOR_INPUT_BORDER = 0xBDC3C7;
const COLORREF COLOR_INPUT_FOCUS = 0x3498DB;
const COLORREF COLOR_RESULT_BG = 0xFFFFFF;

class FamilyMember {
public:
    wchar_t name[MAX_NAME_LENGTH];
    int generation;
    FamilyMember* parent;
    FamilyMember* spouse;
    FamilyMember* firstChild;
    FamilyMember* nextSibling;
    int x;
    int y;

    FamilyMember(const wchar_t* name = L"", int generation = 0) {
        wcsncpy_s(this->name, name, MAX_NAME_LENGTH - 1);
        this->name[MAX_NAME_LENGTH - 1] = L'\0';
        this->generation = generation;
        this->parent = nullptr;
        this->spouse = nullptr;
        this->firstChild = nullptr;
        this->nextSibling = nullptr;
        this->x = 0;
        this->y = 0;
    }
};

class FamilySystem {
private:
    std::vector<FamilyMember*> roots;
    std::vector<FamilyMember*> members;

    std::vector<std::string> splitString(const std::string& str, char delimiter) {
        std::vector<std::string> tokens;
        std::string token;
        std::istringstream tokenStream(str);
        while (std::getline(tokenStream, token, delimiter)) {
            tokens.push_back(token);
        }
        return tokens;
    }

    std::string trimString(const std::string& str) {
        size_t start = str.find_first_not_of(" \t\n\r");
        size_t end = str.find_last_not_of(" \t\n\r");
        return (start == std::string::npos || end == std::string::npos) ? "" : str.substr(start, end - start + 1);
    }

    std::wstring trimWString(const std::wstring& str) {
        size_t start = str.find_first_not_of(L" \t\n\r");
        size_t end = str.find_last_not_of(L" \t\n\r");
        return (start == std::wstring::npos || end == std::wstring::npos) ? L"" : str.substr(start, end - start + 1);
    }

    void saveToFileRecursive(FamilyMember* member, std::ofstream& file, std::vector<bool>& saved) {
        if (member == nullptr) return;

        int index = -1;
        for (int i = 0; i < members.size(); i++) {
            if (members[i] == member) { index = i; break; }
        }
        if (index != -1 && saved[index]) return;
        if (index != -1) saved[index] = true;

        char nameC[MAX_NAME_LENGTH] = "";
        WideCharToMultiByte(CP_ACP, 0, member->name, -1, nameC, MAX_NAME_LENGTH, nullptr, nullptr);

        char parentC[MAX_NAME_LENGTH] = "";
        if (member->parent) {
            WideCharToMultiByte(CP_ACP, 0, member->parent->name, -1, parentC, MAX_NAME_LENGTH, nullptr, nullptr);
        }

        char spouseC[MAX_NAME_LENGTH] = "";
        if (member->spouse) {
            WideCharToMultiByte(CP_ACP, 0, member->spouse->name, -1, spouseC, MAX_NAME_LENGTH, nullptr, nullptr);
        }

        file << nameC << "|" << member->generation << "|" << parentC << "|" << spouseC << "\n";
        saveToFileRecursive(member->firstChild, file, saved);
        saveToFileRecursive(member->nextSibling, file, saved);
    }

    std::wstring getFamilyName(FamilyMember* root) {
        if (root == nullptr) return L"未知";
        std::wstring name = root->name;
        if (name == L"贾演") return L"宁国府";
        else if (name == L"贾源") return L"荣国府";
        else if (name == L"祖宗") return L"我的家族";
        else if (name.find(L"史") == 0) return L"史氏家族";
        else if (name.find(L"王") == 0) return L"王氏家族";
        else if (name.find(L"薛") == 0) return L"薛氏家族";
        return L"";
    }

public:
    FamilySystem() {}

    ~FamilySystem() {
        clearSystem();
    }

    void initSystem() {
        clearSystem();
        roots.clear();
        members.clear();
    }

    bool loadFromFile(const std::string& filename) {
        std::ifstream file(filename);
        if (!file.is_open()) return false;

        initSystem();

        std::string line;
        std::vector<std::string> namesStr, parentsStr, spousesStr;
        std::vector<int> generations;
        int count = 0;

        while (std::getline(file, line) && count < MAX_MEMBERS) {
            if (line.empty() || line[0] == '#') continue;
            std::vector<std::string> tokens = splitString(line, '|');
            if (tokens.size() < 2) continue;

            std::string name = trimString(tokens[0]);
            if (name.empty()) continue;
            namesStr.push_back(name);

            int gen = 1;
            try {
                gen = std::stoi(trimString(tokens[1]));
            }
            catch (...) {}
            generations.push_back(gen);

            parentsStr.push_back(tokens.size() > 2 ? trimString(tokens[2]) : "");
            spousesStr.push_back(tokens.size() > 3 ? trimString(tokens[3]) : "");
            count++;
        }
        file.close();

        for (int i = 0; i < count; i++) {
            if (members.size() >= MAX_MEMBERS) break;

            std::string nameStr = namesStr[i];
            wchar_t nameW[MAX_NAME_LENGTH];
            MultiByteToWideChar(CP_ACP, 0, nameStr.c_str(), -1, nameW, MAX_NAME_LENGTH);

            if (findMember(std::wstring(nameW)) != nullptr) continue;

            FamilyMember* newMember = new FamilyMember(nameW, generations[i]);
            members.push_back(newMember);

            if (parentsStr[i].empty()) {
                roots.push_back(newMember);
            }
        }

        for (int i = 0; i < count; i++) {
            std::string nameStr = namesStr[i];
            wchar_t nameW[MAX_NAME_LENGTH];
            MultiByteToWideChar(CP_ACP, 0, nameStr.c_str(), -1, nameW, MAX_NAME_LENGTH);
            FamilyMember* member = findMember(std::wstring(nameW));
            if (!member) continue;

            std::string parentStr = parentsStr[i];
            if (!parentStr.empty()) {
                wchar_t parentW[MAX_NAME_LENGTH];
                MultiByteToWideChar(CP_ACP, 0, parentStr.c_str(), -1, parentW, MAX_NAME_LENGTH);
                FamilyMember* parent = findMember(std::wstring(parentW));
                if (parent) {
                    member->parent = parent;
                    if (!parent->firstChild) {
                        parent->firstChild = member;
                    }
                    else {
                        FamilyMember* lastChild = parent->firstChild;
                        while (lastChild->nextSibling) lastChild = lastChild->nextSibling;
                        lastChild->nextSibling = member;
                    }
                }
            }

            std::string spouseStr = spousesStr[i];
            if (!spouseStr.empty()) {
                wchar_t spouseW[MAX_NAME_LENGTH];
                MultiByteToWideChar(CP_ACP, 0, spouseStr.c_str(), -1, spouseW, MAX_NAME_LENGTH);
                FamilyMember* spouse = findMember(std::wstring(spouseW));
                if (spouse && spouse != member) {
                    member->spouse = spouse;
                    spouse->spouse = member;
                }
            }
        }

        return true;
    }

    bool saveToFile(const std::string& filename) {
        std::ofstream file(filename);
        if (!file.is_open()) return false;

        file << "# 红楼梦家族关系数据文件\n# 格式：姓名|代数|父亲|配偶\n# 空值表示无对应关系\n\n";

        std::vector<bool> saved(members.size(), false);
        for (FamilyMember* root : roots) {
            saveToFileRecursive(root, file, saved);
        }

        file.close();
        return true;
    }

    FamilyMember* findMember(const std::wstring& name) {
        std::wstring trimName = trimWString(name);
        for (FamilyMember* m : members) {
            if (m && wcscmp(m->name, trimName.c_str()) == 0) {
                return m;
            }
        }
        return nullptr;
    }

    bool isMemberExists(const std::wstring& name) {
        return findMember(name) != nullptr;
    }

    bool addMember(const std::wstring& name, int generation, const std::wstring& parentName, const std::wstring& spouseName) {
        std::wstring trimName = trimWString(name);
        if (trimName.empty() || isMemberExists(trimName) || members.size() >= MAX_MEMBERS) {
            return false;
        }

        wchar_t nameW[MAX_NAME_LENGTH];
        wcsncpy_s(nameW, trimName.c_str(), MAX_NAME_LENGTH - 1);
        nameW[MAX_NAME_LENGTH - 1] = L'\0';

        FamilyMember* newMember = new FamilyMember(nameW, generation);
        members.push_back(newMember);

        std::wstring trimParent = trimWString(parentName);
        if (!trimParent.empty()) {
            FamilyMember* parent = findMember(trimParent);
            if (!parent) {
                delete newMember;
                members.pop_back();
                return false;
            }
            newMember->parent = parent;
            if (!parent->firstChild) {
                parent->firstChild = newMember;
            }
            else {
                FamilyMember* lastChild = parent->firstChild;
                while (lastChild->nextSibling) lastChild = lastChild->nextSibling;
                lastChild->nextSibling = newMember;
            }
        }
        else {
            char nameC[MAX_NAME_LENGTH];
            WideCharToMultiByte(CP_ACP, 0, trimName.c_str(), -1, nameC, MAX_NAME_LENGTH, nullptr, nullptr);
            std::string nameStr(nameC);
            if (nameStr.find("贾") == 0 || nameStr.find("史") == 0 || nameStr.find("王") == 0 || nameStr.find("薛") == 0) {
                roots.push_back(newMember);
            }
        }

        std::wstring trimSpouse = trimWString(spouseName);
        if (!trimSpouse.empty()) {
            FamilyMember* spouse = findMember(trimSpouse);
            if (spouse) {
                newMember->spouse = spouse;
                spouse->spouse = newMember;
            }
        }

        return true;
    }

    void getAncestors(FamilyMember* member, std::vector<std::wstring>& ancestors) {
        if (!member || !member->parent || ancestors.size() >= MAX_RESULTS) {
            return;
        }
        std::wstring parentName = member->parent->name;
        if (std::find(ancestors.begin(), ancestors.end(), parentName) == ancestors.end()) {
            ancestors.push_back(parentName);
        }
        getAncestors(member->parent, ancestors);
    }

    void getParents(FamilyMember* member, std::vector<std::wstring>& parents) {
        if (!member) return;
        if (member->parent) {
            parents.push_back(member->parent->name);
            if (member->parent->spouse) {
                parents.push_back(member->parent->spouse->name);
            }
        }
    }

    void getChildren(FamilyMember* member, std::vector<std::wstring>& children) {
        if (!member) return;

        FamilyMember* child = member->firstChild;
        while (child && children.size() < MAX_RESULTS) {
            if (std::find(children.begin(), children.end(), child->name) == children.end()) {
                children.push_back(child->name);
            }
            child = child->nextSibling;
        }

        if (member->spouse) {
            child = member->spouse->firstChild;
            while (child && children.size() < MAX_RESULTS) {
                if (std::find(children.begin(), children.end(), child->name) == children.end()) {
                    children.push_back(child->name);
                }
                child = child->nextSibling;
            }
        }

        std::sort(children.begin(), children.end());
    }

    void getSiblings(FamilyMember* member, std::vector<std::wstring>& siblings) {
        if (!member || !member->parent) return;

        FamilyMember* child = member->parent->firstChild;
        while (child && siblings.size() < MAX_RESULTS) {
            if (child != member && std::find(siblings.begin(), siblings.end(), child->name) == siblings.end()) {
                siblings.push_back(child->name);
            }
            child = child->nextSibling;
        }

        if (member->parent->spouse) {
            child = member->parent->spouse->firstChild;
            while (child && siblings.size() < MAX_RESULTS) {
                if (child != member && std::find(siblings.begin(), siblings.end(), child->name) == siblings.end()) {
                    siblings.push_back(child->name);
                }
                child = child->nextSibling;
            }
        }

        std::sort(siblings.begin(), siblings.end());
    }

    void getDescendants(FamilyMember* member, std::vector<std::wstring>& descendants) {
        if (!member) return;

        FamilyMember* child = member->firstChild;
        while (child && descendants.size() < MAX_RESULTS) {
            if (std::find(descendants.begin(), descendants.end(), child->name) == descendants.end()) {
                descendants.push_back(child->name);
                getDescendants(child, descendants);
            }
            child = child->nextSibling;
        }

        if (member->spouse) {
            child = member->spouse->firstChild;
            while (child && descendants.size() < MAX_RESULTS) {
                if (std::find(descendants.begin(), descendants.end(), child->name) == descendants.end()) {
                    descendants.push_back(child->name);
                    getDescendants(child, descendants);
                }
                child = child->nextSibling;
            }
        }

        std::sort(descendants.begin(), descendants.end());
    }

    std::wstring getFamilyNameByMember(FamilyMember* member) {
        if (!member) return L"未知";
        FamilyMember* current = member;
        while (current->parent) {
            current = current->parent;
        }
        return getFamilyName(current);
    }

    void calculateTreeLayout(FamilyMember* member, int x, int y, int levelHeight = 120, int siblingWidth = 180) {
        if (!member) return;

        member->x = x;
        member->y = y;

        int childCount = 0;
        FamilyMember* child = member->firstChild;
        while (child) {
            childCount++;
            child = child->nextSibling;
        }

        int adjustedSiblingWidth = siblingWidth;
        if (childCount == 2) {
            adjustedSiblingWidth = 300;
        }
        if (childCount == 5) {
            adjustedSiblingWidth = 300;
        }
        if (childCount == 3) {
            adjustedSiblingWidth = 300;
        }

        int startX = x - (childCount - 1) * adjustedSiblingWidth / 2;
        child = member->firstChild;
        while (child) {
            calculateTreeLayout(child, startX, y + levelHeight, levelHeight, adjustedSiblingWidth);
            startX += adjustedSiblingWidth;
            child = child->nextSibling;
        }
    }

    void drawFamilyTree(FamilyMember* member, COLORREF familyColor) {
        if (!member) return;

        setfillcolor(familyColor);
        setlinecolor(WHITE);
        setlinestyle(PS_SOLID, 2);
        fillroundrect(member->x - 80, member->y - 30, member->x + 80, member->y + 30, 10, 10);

        settextcolor(WHITE);
        setbkmode(TRANSPARENT);
        setfont(20, 0, L"微软雅黑");
        wchar_t text[100];
        swprintf_s(text, L"%s（%d代）", member->name, member->generation);
        outtextxy(member->x - textwidth(text) / 2, member->y - textheight(text) / 2, text);

        if (member->parent) {
            setlinecolor(LIGHTGRAY);
            setlinestyle(PS_SOLID, 2);
            line(member->x, member->y - 25, member->parent->x, member->parent->y + 25);
        }

        drawFamilyTree(member->firstChild, familyColor);
        drawFamilyTree(member->nextSibling, familyColor);
    }

    void generateEasyXVisualization() {
        initgraph(1400, 900);
        setbkcolor(0x1A1A1A);
        cleardevice();

        std::map<std::wstring, COLORREF> familyColors = {
            {L"宁国府", 0x0078D7},
            {L"我的家族", 0x00796B},
            {L"荣国府", 0xDC3912},
            {L"史氏家族", 0x00A300},
            {L"王氏家族", 0x9C27B0},
            {L"薛氏家族", 0xF7630C}
        };

        for (size_t i = 0; i < roots.size(); i++) {
            cleardevice();
            FamilyMember* root = roots[i];
            std::wstring familyNameW = getFamilyName(root);
            if (familyNameW.empty()) continue;

            settextcolor(WHITE);
            setfont(24, 0, L"微软雅黑");
            wchar_t title[200];
            swprintf_s(title, L"===== %s（始祖：%s）=====  鼠标点击【切换家族】  点击【退出】返回主菜单",
                familyNameW.c_str(), root->name);
            outtextxy(700 - textwidth(title) / 2, 40, title);

            fillroundrect(500, 620, 700, 670, 10, 10);
            setfillcolor(0x000000);
            fillroundrect(500, 620, 700, 670, 10, 10);
            settextcolor(0xFFFFFF);
            outtextxy(600 - textwidth(L"切换家族") / 2, 635, L"切换家族");

            fillroundrect(750, 620, 950, 670, 10, 10);
            setfillcolor(0x000000);
            fillroundrect(750, 620, 950, 670, 10, 10);
            settextcolor(0xFFFFFF);
            outtextxy(850 - textwidth(L"退出") / 2, 635, L"退出");

            calculateTreeLayout(root, 700, 150, 100, 300);
            COLORREF color = familyColors.count(familyNameW) ? familyColors[familyNameW] : LIGHTBLUE;
            drawFamilyTree(root, color);

            MOUSEMSG msg;
            bool exitFlag = false;
            RECT switchRect = { 500, 620, 700, 670 };
            RECT exitRect = { 750, 620, 950, 670 };
            POINT mousePt;

            while (!exitFlag) {
                msg = GetMouseMsg();
                mousePt.x = msg.x;
                mousePt.y = msg.y;

                switch (msg.uMsg) {
                case WM_LBUTTONDOWN:
                    if (PtInRect(&switchRect, mousePt)) {
                        exitFlag = true;
                    }
                    if (PtInRect(&exitRect, mousePt)) {
                        closegraph();
                        return;
                    }
                    break;
                }
            }
        }

        cleardevice();
        settextcolor(WHITE);
        setfont(24, 0, L"微软雅黑");
        const wchar_t* endText = L"所有家族已显示完毕，点击任意位置返回主菜单";
        outtextxy(700 - textwidth(endText) / 2, 450, endText);
        GetMouseMsg();
        closegraph();
    }

    void clearSystem() {
        for (FamilyMember* m : members) {
            delete m;
        }
        members.clear();
        roots.clear();
    }

    const std::vector<FamilyMember*>& getRoots() const {
        return roots;
    }
};

class Button {
public:
    int x, y;
    int width, height;
    std::wstring text;
    COLORREF normalColor;
    COLORREF hoverColor;
    COLORREF clickColor;
    bool isHovered;

    Button(int x, int y, int width, int height, const std::wstring& text)
        : x(x), y(y), width(width), height(height), text(text),
        normalColor(COLOR_BUTTON_NORMAL),
        hoverColor(COLOR_BUTTON_HOVER),
        clickColor(COLOR_BUTTON_CLICK),
        isHovered(false) {
    }

    void draw() {
        COLORREF color = isHovered ? hoverColor : normalColor;
        setfillcolor(color);
        setlinecolor(WHITE);
        setlinestyle(PS_SOLID, 2);
        fillroundrect(x, y, x + width, y + height, 10, 10);

        settextcolor(WHITE);
        setbkmode(TRANSPARENT);
        setfont(FONT_SIZE, 0, L"微软雅黑");
        int textX = x + (width - textwidth(text.c_str())) / 2;
        int textY = y + (height - textheight(text.c_str())) / 2;
        outtextxy(textX, textY, text.c_str());
    }

    bool isClicked(int mouseX, int mouseY) {
        return (mouseX >= x && mouseX <= x + width && mouseY >= y && mouseY <= y + height);
    }

    void updateHover(int mouseX, int mouseY) {
        isHovered = (mouseX >= x && mouseX <= x + width && mouseY >= y && mouseY <= y + height);
    }

    void drawClickEffect() {
        setfillcolor(clickColor);
        fillroundrect(x, y, x + width, y + height, 10, 10);
        settextcolor(WHITE);
        int textX = x + (width - textwidth(text.c_str())) / 2;
        int textY = y + (height - textheight(text.c_str())) / 2;
        outtextxy(textX, textY, text.c_str());
        FlushBatchDraw();
        Sleep(100);
    }
};

class MyInputBox {
public:
    int x, y;
    int width, height;
    std::wstring text;
    bool isFocused;
    std::wstring hint;
    HFONT hFont;

    MyInputBox(int x, int y, int width, int height, const std::wstring& hint)
        : x(x), y(y), width(width), height(height), hint(hint), isFocused(false), hFont(nullptr) {
        hFont = CreateFont(
            FONT_SIZE, 0, 0, 0, FW_NORMAL,
            FALSE, FALSE, FALSE,
            DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY,
            DEFAULT_PITCH | FF_MODERN,
            L"微软雅黑"
        );
    }

    ~MyInputBox() {
        if (hFont) DeleteObject(hFont);
    }

    void draw() {
        setlinecolor(isFocused ? COLOR_INPUT_FOCUS : COLOR_INPUT_BORDER);
        setlinestyle(PS_SOLID, 2);
        rectangle(x, y, x + width, y + height);

        SelectObject(GetImageHDC(), hFont);
        setbkmode(TRANSPARENT);

        std::wstring displayText = text.empty() ? hint : text;
        COLORREF textColor = text.empty() ? COLOR_INPUT_BORDER : COLOR_TEXT;
        settextcolor(textColor);

        SIZE textSize;
        GetTextExtentPoint32(GetImageHDC(), displayText.c_str(), displayText.length(), &textSize);
        int textY = y + (height - textSize.cy) / 2;
        outtextxy(x + 10, textY, displayText.c_str());

        if (isFocused && (clock() % 1000) < 500) {
            SIZE inputTextSize;
            GetTextExtentPoint32(GetImageHDC(), text.c_str(), text.length(), &inputTextSize);
            int cursorX = x + 10 + inputTextSize.cx;
            int cursorTop = y + 5;
            int cursorBottom = y + height - 5;
            setlinecolor(COLOR_TEXT);
            setlinestyle(PS_SOLID, 1);
            line(cursorX, cursorTop, cursorX, cursorBottom);
        }
    }

    bool isClicked(int mouseX, int mouseY) {
        return (mouseX >= x && mouseX <= x + width && mouseY >= y && mouseY <= y + height);
    }

    void handleInput(UINT message, WPARAM wParam, LPARAM lParam) {
        if (!isFocused) return;

        switch (message) {
        case WM_CHAR: {
            WCHAR ch = (WCHAR)wParam;
            if (ch == VK_BACK) {
                if (!text.empty()) text.pop_back();
            }
            else if ((ch >= 0x20 && ch <= 0x7E) ||
                (ch >= 0x4E00 && ch <= 0x9FFF) ||
                (ch >= 0x3000 && ch <= 0x303F) ||
                (ch >= 0xFF00 && ch <= 0xFFEF)) {
                if (text.length() < MAX_NAME_LENGTH) {
                    text.push_back(ch);
                }
            }
            break;
        }
        case WM_IME_STARTCOMPOSITION:
        case WM_IME_ENDCOMPOSITION:
        case WM_IME_COMPOSITION:
            break;
        }
    }

    std::wstring getText() const { return text; }
    void clear() { text.clear(); }
};

class Label {
public:
    int x, y;
    std::wstring text;
    COLORREF color;
    int fontSize;

    Label(int x, int y, const std::wstring& text, COLORREF color = COLOR_TEXT, int fontSize = FONT_SIZE)
        : x(x), y(y), text(text), color(color), fontSize(fontSize) {
    }

    void draw() {
        settextcolor(color);
        setbkmode(TRANSPARENT);
        setfont(fontSize, 0, L"微软雅黑");
        outtextxy(x, y, text.c_str());
    }
};

class ResultPanel {
public:
    int x, y;
    int width, height;
    std::vector<std::wstring> results;
    std::wstring title;

    ResultPanel(int x, int y, int width, int height)
        : x(x), y(y), width(width), height(height) {
    }

    void draw() {
        setfillcolor(COLOR_RESULT_BG);
        setlinecolor(COLOR_INPUT_BORDER);
        fillrectangle(x, y, x + width, y + height);
        rectangle(x, y, x + width, y + height);

        settextcolor(COLOR_TITLE);
        setfont(FONT_SIZE, 0, L"微软雅黑");
        outtextxy(x + 10, y + 10, title.c_str());

        settextcolor(COLOR_TEXT);
        int yOffset = 40;
        for (const auto& res : results) {
            if (yOffset + textheight(res.c_str()) > y + height - 10) break;
            outtextxy(x + 20, y + yOffset, res.c_str());
            yOffset += 30;
        }
        if (results.empty()) {
            outtextxy(x + 20, y + 40, L"无相关结果");
        }
    }

    void setResults(const std::vector<std::wstring>& results, const std::wstring& title) {
        this->results = results;
        this->title = title;
    }

    void clear() {
        results.clear();
        title.clear();
    }
};

enum class UIState {
    MAIN_MENU,
    LOAD_FILE,
    SAVE_FILE,
    FIND_MEMBER,
    ADD_MEMBER,
    QUERY_PARENTS,
    QUERY_ANCESTORS,
    QUERY_SIBLINGS,
    QUERY_CHILDREN,
    QUERY_DESCENDANTS,
    VISUAL_TREE
};

class UIManager {
private:
    FamilySystem& familySystem;
    UIState currentState;
    std::string defaultFilename;

    std::vector<Button> mainMenuButtons;
    Label mainTitle;

    Button backButton;
    MyInputBox filenameInput;
    Label filenameLabel;
    ResultPanel resultPanel;

    MyInputBox memberInput;
    Label memberLabel;

    MyInputBox nameInput;
    MyInputBox generationInput;
    MyInputBox parentInput;
    MyInputBox spouseInput;
    Label nameLabel;
    Label generationLabel;
    Label parentLabel;
    Label spouseLabel;

public:
    UIManager(FamilySystem& fs)
        : familySystem(fs), currentState(UIState::MAIN_MENU), defaultFilename("red_chamber_family.txt"),
        mainMenuButtons({
            Button(200, 150, BUTTON_WIDTH, BUTTON_HEIGHT, L"1. 加载家族数据"),
            Button(540, 150, BUTTON_WIDTH, BUTTON_HEIGHT, L"2. 保存家族数据"),
            Button(880, 150, BUTTON_WIDTH, BUTTON_HEIGHT, L"3. 查找家族成员"),
            Button(200, 250, BUTTON_WIDTH, BUTTON_HEIGHT, L"4. 添加新成员"),
            Button(540, 250, BUTTON_WIDTH, BUTTON_HEIGHT, L"5. 查询双亲"),
            Button(880, 250, BUTTON_WIDTH, BUTTON_HEIGHT, L"6. 查询祖先"),
            Button(200, 350, BUTTON_WIDTH, BUTTON_HEIGHT, L"7. 查询兄弟"),
            Button(540, 350, BUTTON_WIDTH, BUTTON_HEIGHT, L"8. 查询孩子"),
            Button(880, 350, BUTTON_WIDTH, BUTTON_HEIGHT, L"9. 查询子孙"),
            Button(470, 450, BUTTON_WIDTH + 100, BUTTON_HEIGHT, L"10. 可视化家族树"),
            Button(540, 550, BUTTON_WIDTH, BUTTON_HEIGHT, L"0. 退出系统")
            }),
        mainTitle(400, 50, L"红楼梦家族关系查询系统", COLOR_TITLE, TITLE_FONT_SIZE),
        backButton(50, 620, 120, 40, L"返回主菜单"),
        filenameInput(300, 200, 500, INPUT_BOX_HEIGHT, L"输入文件路径（如：red_chamber_family.txt）"),
        filenameLabel(300, 170, L"文件路径："),
        resultPanel(300, 500, 600, 250),
        memberInput(300, 200, 500, INPUT_BOX_HEIGHT, L"输入成员姓名（如：贾宝玉）"),
        memberLabel(300, 170, L"成员姓名："),
        nameInput(300, 200, 500, INPUT_BOX_HEIGHT, L"输入新成员姓名"),
        generationInput(300, 280, 500, INPUT_BOX_HEIGHT, L"输入代数（正整数）"),
        parentInput(300, 360, 500, INPUT_BOX_HEIGHT, L"输入父亲姓名（无则留空）"),
        spouseInput(300, 440, 500, INPUT_BOX_HEIGHT, L"输入配偶姓名（无则留空）"),
        nameLabel(300, 170, L"成员姓名："),
        generationLabel(300, 250, L"成员代数："),
        parentLabel(300, 330, L"父亲姓名："),
        spouseLabel(300, 410, L"配偶姓名：") {
    }

    void init() {
        initgraph(WINDOW_WIDTH, WINDOW_HEIGHT);
        setbkcolor(COLOR_BG);
        setbkmode(TRANSPARENT);
        BeginBatchDraw();

        loadDefaultData();
        drawMainMenu();
        EndBatchDraw();
    }

    void loadDefaultData() {
        if (familySystem.loadFromFile(defaultFilename)) {
            resultPanel.setResults({ L"默认数据加载成功！" }, L"提示");
        }
        else {
            resultPanel.setResults({ L"未找到默认数据文件，将创建新数据。" }, L"提示");
        }
    }

    void run() {
        ExMessage msg;
        while (true) {
            if (peekmessage(&msg)) {
                if (msg.message == WM_CLOSE) break;

                if (msg.message == WM_MOUSEMOVE || msg.message == WM_LBUTTONDOWN) {
                    handleMouseEvent(msg);
                }

                if (msg.message == WM_CHAR || msg.message == WM_IME_STARTCOMPOSITION ||
                    msg.message == WM_IME_ENDCOMPOSITION || msg.message == WM_IME_COMPOSITION) {
                    handleInputMessage(msg.message, msg.wParam, msg.lParam);
                }
            }

            drawCurrentUI();
            EndBatchDraw();
            Sleep(10);
        }

        familySystem.saveToFile(defaultFilename);
        closegraph();
        exit(0);
    }

    void handleMouseEvent(const ExMessage& msg) {
        switch (msg.message) {
        case WM_MOUSEMOVE:
            updateHoverStates(msg.x, msg.y);
            break;
        case WM_LBUTTONDOWN:
            handleMouseClick(msg.x, msg.y);
            activateIMEIfNeeded(msg.x, msg.y);
            break;
        }
    }

    void activateIMEIfNeeded(int x, int y) {
        bool isAnyInputFocused = false;

        if (currentState == UIState::LOAD_FILE || currentState == UIState::SAVE_FILE) {
            isAnyInputFocused = filenameInput.isClicked(x, y);
        }
        else if (currentState == UIState::FIND_MEMBER || currentState == UIState::QUERY_PARENTS ||
            currentState == UIState::QUERY_ANCESTORS || currentState == UIState::QUERY_SIBLINGS ||
            currentState == UIState::QUERY_CHILDREN || currentState == UIState::QUERY_DESCENDANTS) {
            isAnyInputFocused = memberInput.isClicked(x, y);
        }
        else if (currentState == UIState::ADD_MEMBER) {
            isAnyInputFocused = nameInput.isClicked(x, y) || generationInput.isClicked(x, y) ||
                parentInput.isClicked(x, y) || spouseInput.isClicked(x, y);
        }

        HWND hGraphWnd = GetHWnd();
        HIMC hIMC = ImmGetContext(hGraphWnd);

        if (isAnyInputFocused) {
            ImmSetOpenStatus(hIMC, TRUE);
            SetFocus(hGraphWnd);
        }
        else {
            ImmSetOpenStatus(hIMC, FALSE);
        }

        ImmReleaseContext(hGraphWnd, hIMC);
    }

    void handleInputMessage(UINT message, WPARAM wParam, LPARAM lParam) {
        if (currentState == UIState::LOAD_FILE || currentState == UIState::SAVE_FILE) {
            filenameInput.handleInput(message, wParam, lParam);
        }
        else if (currentState == UIState::FIND_MEMBER || currentState == UIState::QUERY_PARENTS ||
            currentState == UIState::QUERY_ANCESTORS || currentState == UIState::QUERY_SIBLINGS ||
            currentState == UIState::QUERY_CHILDREN || currentState == UIState::QUERY_DESCENDANTS) {
            memberInput.handleInput(message, wParam, lParam);
        }
        else if (currentState == UIState::ADD_MEMBER) {
            if (nameInput.isFocused) nameInput.handleInput(message, wParam, lParam);
            else if (generationInput.isFocused) generationInput.handleInput(message, wParam, lParam);
            else if (parentInput.isFocused) parentInput.handleInput(message, wParam, lParam);
            else if (spouseInput.isFocused) spouseInput.handleInput(message, wParam, lParam);
        }
    }

    void updateHoverStates(int x, int y) {
        if (currentState == UIState::MAIN_MENU) {
            for (auto& btn : mainMenuButtons) btn.updateHover(x, y);
        }
        else {
            backButton.updateHover(x, y);
            if (currentState == UIState::LOAD_FILE || currentState == UIState::SAVE_FILE) {
                filenameInput.isFocused = filenameInput.isClicked(x, y);
            }
            else if (currentState == UIState::FIND_MEMBER || currentState == UIState::QUERY_PARENTS ||
                currentState == UIState::QUERY_ANCESTORS || currentState == UIState::QUERY_SIBLINGS ||
                currentState == UIState::QUERY_CHILDREN || currentState == UIState::QUERY_DESCENDANTS) {
                memberInput.isFocused = memberInput.isClicked(x, y);
            }
            else if (currentState == UIState::ADD_MEMBER) {
                nameInput.isFocused = nameInput.isClicked(x, y);
                generationInput.isFocused = generationInput.isClicked(x, y);
                parentInput.isFocused = parentInput.isClicked(x, y);
                spouseInput.isFocused = spouseInput.isClicked(x, y);
            }
        }
    }

    void handleMouseClick(int x, int y) {
        if (currentState == UIState::MAIN_MENU) {
            handleMainMenuClick(x, y);
        }
        else {
            if (backButton.isClicked(x, y)) {
                backButton.drawClickEffect();
                currentState = UIState::MAIN_MENU;
                resultPanel.clear();
                return;
            }

            switch (currentState) {
            case UIState::LOAD_FILE:
                handleLoadFileClick(x, y);
                break;
            case UIState::SAVE_FILE:
                handleSaveFileClick(x, y);
                break;
            case UIState::FIND_MEMBER:
                handleFindMemberClick(x, y);
                break;
            case UIState::ADD_MEMBER:
                handleAddMemberClick(x, y);
                break;
            case UIState::QUERY_PARENTS:
                handleQueryParentsClick(x, y);
                break;
            case UIState::QUERY_ANCESTORS:
                handleQueryAncestorsClick(x, y);
                break;
            case UIState::QUERY_SIBLINGS:
                handleQuerySiblingsClick(x, y);
                break;
            case UIState::QUERY_CHILDREN:
                handleQueryChildrenClick(x, y);
                break;
            case UIState::QUERY_DESCENDANTS:
                handleQueryDescendantsClick(x, y);
                break;
            case UIState::VISUAL_TREE:
                currentState = UIState::MAIN_MENU;
                break;
            default:
                break;
            }
        }
    }

    void handleMainMenuClick(int x, int y) {
        for (auto& btn : mainMenuButtons) {
            if (btn.isClicked(x, y)) {
                btn.drawClickEffect();

                if (btn.text == L"1. 加载家族数据") {
                    currentState = UIState::LOAD_FILE;
                    filenameInput.clear();
                }
                else if (btn.text == L"2. 保存家族数据") {
                    currentState = UIState::SAVE_FILE;
                    filenameInput.clear();
                    filenameInput.text = std::wstring(defaultFilename.begin(), defaultFilename.end());
                }
                else if (btn.text == L"3. 查找家族成员") {
                    currentState = UIState::FIND_MEMBER;
                    memberInput.clear();
                    resultPanel.clear();
                }
                else if (btn.text == L"4. 添加新成员") {
                    currentState = UIState::ADD_MEMBER;
                    nameInput.clear();
                    generationInput.clear();
                    parentInput.clear();
                    spouseInput.clear();
                    resultPanel.clear();
                }
                else if (btn.text == L"5. 查询双亲") {
                    currentState = UIState::QUERY_PARENTS;
                    memberInput.clear();
                    resultPanel.clear();
                }
                else if (btn.text == L"6. 查询祖先") {
                    currentState = UIState::QUERY_ANCESTORS;
                    memberInput.clear();
                    resultPanel.clear();
                }
                else if (btn.text == L"7. 查询兄弟") {
                    currentState = UIState::QUERY_SIBLINGS;
                    memberInput.clear();
                    resultPanel.clear();
                }
                else if (btn.text == L"8. 查询孩子") {
                    currentState = UIState::QUERY_CHILDREN;
                    memberInput.clear();
                    resultPanel.clear();
                }
                else if (btn.text == L"9. 查询子孙") {
                    currentState = UIState::QUERY_DESCENDANTS;
                    memberInput.clear();
                    resultPanel.clear();
                }
                else if (btn.text == L"10. 可视化家族树") {
                    currentState = UIState::VISUAL_TREE;
                    familySystem.generateEasyXVisualization();
                }
                else if (btn.text == L"0. 退出系统") {
                    familySystem.saveToFile(defaultFilename);
                    closegraph();
                    exit(0);
                }
                break;
            }
        }
    }

    void handleLoadFileClick(int x, int y) {
        Button confirmBtn(550, 260, 150, 40, L"确认加载");
        if (confirmBtn.isClicked(x, y)) {
            confirmBtn.drawClickEffect();

            std::string filename;
            int bufSize = WideCharToMultiByte(CP_ACP, 0, filenameInput.getText().c_str(), -1, nullptr, 0, nullptr, nullptr);
            filename.resize(bufSize);
            WideCharToMultiByte(CP_ACP, 0, filenameInput.getText().c_str(), -1, &filename[0], bufSize, nullptr, nullptr);

            if (familySystem.loadFromFile(filename)) {
                resultPanel.setResults({ L"加载成功！" }, L"提示");
            }
            else {
                resultPanel.setResults({ L"加载失败！文件不存在或格式错误。" }, L"错误");
            }
        }
    }

    void handleSaveFileClick(int x, int y) {
        Button confirmBtn(550, 260, 150, 40, L"确认保存");
        if (confirmBtn.isClicked(x, y)) {
            confirmBtn.drawClickEffect();

            std::string filename;
            int bufSize = WideCharToMultiByte(CP_ACP, 0, filenameInput.getText().c_str(), -1, nullptr, 0, nullptr, nullptr);
            filename.resize(bufSize);
            WideCharToMultiByte(CP_ACP, 0, filenameInput.getText().c_str(), -1, &filename[0], bufSize, nullptr, nullptr);

            if (familySystem.saveToFile(filename)) {
                resultPanel.setResults({ L"保存成功！" }, L"提示");
                defaultFilename = filename;
            }
            else {
                resultPanel.setResults({ L"保存失败！权限不足或路径错误。" }, L"错误");
            }
        }
    }

    void handleFindMemberClick(int x, int y) {
        Button confirmBtn(550, 260, 150, 40, L"查询");
        if (confirmBtn.isClicked(x, y)) {
            confirmBtn.drawClickEffect();

            std::wstring memberName = memberInput.getText();
            FamilyMember* member = familySystem.findMember(memberName);
            std::vector<std::wstring> results;

            if (member) {
                results.push_back(L"成员存在！");
                results.push_back(L"家族：" + familySystem.getFamilyNameByMember(member));
                results.push_back(L"代数：第 " + std::to_wstring(member->generation) + L" 代");
                if (member->spouse) {
                    results.push_back(L"配偶：" + std::wstring(member->spouse->name));
                }
            }
            else {
                results.push_back(L"成员不存在！");
            }

            resultPanel.setResults(results, L"查询结果：" + memberName);
        }
    }

    void handleAddMemberClick(int x, int y) {
        Button confirmBtn(850, 300, 150, 40, L"确认添加");
        if (confirmBtn.isClicked(x, y)) {
            confirmBtn.drawClickEffect();

            std::wstring name = nameInput.getText();
            std::wstring generationStr = generationInput.getText();
            std::wstring parent = parentInput.getText();
            std::wstring spouse = spouseInput.getText();

            if (name.empty()) {
                resultPanel.setResults({ L"添加失败！成员姓名不能为空。" }, L"错误");
                return;
            }

            int generation = 0;
            try {
                generation = std::stoi(std::string(generationStr.begin(), generationStr.end()));
                if (generation < 1) {
                    throw std::exception();
                }
            }
            catch (...) {
                resultPanel.setResults({ L"添加失败！代数必须是正整数。" }, L"错误");
                return;
            }

            if (!parent.empty() && !familySystem.isMemberExists(parent)) {
                resultPanel.setResults({ L"添加失败！父亲不存在。" }, L"错误");
                return;
            }

            if (familySystem.addMember(name, generation, parent, spouse)) {
                resultPanel.setResults({ L"添加成功！" }, L"提示");
                nameInput.clear();
                generationInput.clear();
                parentInput.clear();
                spouseInput.clear();
            }
            else {
                resultPanel.setResults({ L"添加失败！成员已存在或达到上限。" }, L"错误");
            }
        }
    }

    void handleQueryParentsClick(int x, int y) {
        Button confirmBtn(550, 260, 150, 40, L"查询");
        if (confirmBtn.isClicked(x, y)) {
            confirmBtn.drawClickEffect();

            std::wstring memberName = memberInput.getText();
            FamilyMember* member = familySystem.findMember(memberName);
            std::vector<std::wstring> results;

            if (member) {
                familySystem.getParents(member, results);
            }
            else {
                results.push_back(L"成员不存在！");
            }

            resultPanel.setResults(results, L"双亲查询结果：" + memberName);
        }
    }

    void handleQueryAncestorsClick(int x, int y) {
        Button confirmBtn(550, 260, 150, 40, L"查询");
        if (confirmBtn.isClicked(x, y)) {
            confirmBtn.drawClickEffect();

            std::wstring memberName = memberInput.getText();
            FamilyMember* member = familySystem.findMember(memberName);
            std::vector<std::wstring> results;

            if (member) {
                familySystem.getAncestors(member, results);
            }
            else {
                results.push_back(L"成员不存在！");
            }

            resultPanel.setResults(results, L"祖先查询结果：" + memberName);
        }
    }

    void handleQuerySiblingsClick(int x, int y) {
        Button confirmBtn(550, 260, 150, 40, L"查询");
        if (confirmBtn.isClicked(x, y)) {
            confirmBtn.drawClickEffect();

            std::wstring memberName = memberInput.getText();
            FamilyMember* member = familySystem.findMember(memberName);
            std::vector<std::wstring> results;

            if (member) {
                familySystem.getSiblings(member, results);
            }
            else {
                results.push_back(L"成员不存在！");
            }

            resultPanel.setResults(results, L"兄弟查询结果：" + memberName);
        }
    }

    void handleQueryChildrenClick(int x, int y) {
        Button confirmBtn(550, 260, 150, 40, L"查询");
        if (confirmBtn.isClicked(x, y)) {
            confirmBtn.drawClickEffect();

            std::wstring memberName = memberInput.getText();
            FamilyMember* member = familySystem.findMember(memberName);
            std::vector<std::wstring> results;

            if (member) {
                familySystem.getChildren(member, results);
            }
            else {
                results.push_back(L"成员不存在！");
            }

            resultPanel.setResults(results, L"孩子查询结果：" + memberName);
        }
    }

    void handleQueryDescendantsClick(int x, int y) {
        Button confirmBtn(550, 260, 150, 40, L"查询");
        if (confirmBtn.isClicked(x, y)) {
            confirmBtn.drawClickEffect();

            std::wstring memberName = memberInput.getText();
            FamilyMember* member = familySystem.findMember(memberName);
            std::vector<std::wstring> results;

            if (member) {
                familySystem.getDescendants(member, results);
            }
            else {
                results.push_back(L"成员不存在！");
            }

            resultPanel.setResults(results, L"子孙查询结果：" + memberName);
        }
    }

    void drawCurrentUI() {
        cleardevice();
        switch (currentState) {
        case UIState::MAIN_MENU:
            drawMainMenu();
            break;
        case UIState::LOAD_FILE:
            drawLoadFileUI();
            break;
        case UIState::SAVE_FILE:
            drawSaveFileUI();
            break;
        case UIState::FIND_MEMBER:
            drawFindMemberUI();
            break;
        case UIState::ADD_MEMBER:
            drawAddMemberUI();
            break;
        case UIState::QUERY_PARENTS:
            drawQueryParentsUI();
            break;
        case UIState::QUERY_ANCESTORS:
            drawQueryAncestorsUI();
            break;
        case UIState::QUERY_SIBLINGS:
            drawQuerySiblingsUI();
            break;
        case UIState::QUERY_CHILDREN:
            drawQueryChildrenUI();
            break;
        case UIState::QUERY_DESCENDANTS:
            drawQueryDescendantsUI();
            break;
        case UIState::VISUAL_TREE:
            drawVisualTreeHint();
            break;
        }
    }

    void drawMainMenu() {
        mainTitle.draw();
        for (auto& btn : mainMenuButtons) btn.draw();
        Label hint(450, 650, L"提示：点击按钮选择功能，支持鼠标悬停反馈", COLOR_INPUT_BORDER);
        hint.draw();
    }

    void drawLoadFileUI() {
        Label title(500, 50, L"加载家族数据", COLOR_TITLE, TITLE_FONT_SIZE);
        title.draw();
        filenameLabel.draw();
        filenameInput.draw();
        Button confirmBtn(550, 260, 150, 40, L"确认加载");
        confirmBtn.draw();
        resultPanel.draw();
        backButton.draw();
    }

    void drawSaveFileUI() {
        Label title(500, 50, L"保存家族数据", COLOR_TITLE, TITLE_FONT_SIZE);
        title.draw();
        filenameLabel.draw();
        filenameInput.draw();
        Button confirmBtn(550, 260, 150, 40, L"确认保存");
        confirmBtn.draw();
        resultPanel.draw();
        backButton.draw();
    }

    void drawFindMemberUI() {
        Label title(500, 50, L"查找家族成员", COLOR_TITLE, TITLE_FONT_SIZE);
        title.draw();
        memberLabel.draw();
        memberInput.draw();
        Button confirmBtn(550, 260, 150, 40, L"查询");
        confirmBtn.draw();
        resultPanel.draw();
        backButton.draw();
    }

    void drawAddMemberUI() {
        Label title(500, 50, L"添加新成员", COLOR_TITLE, TITLE_FONT_SIZE);
        title.draw();
        nameLabel.draw();
        nameInput.draw();
        generationLabel.draw();
        generationInput.draw();
        parentLabel.draw();
        parentInput.draw();
        spouseLabel.draw();
        spouseInput.draw();
        Button confirmBtn(850, 300, 150, 40, L"确认添加");
        confirmBtn.draw();
        resultPanel.draw();
        backButton.draw();
    }

    void drawQueryParentsUI() {
        Label title(500, 50, L"查询成员双亲", COLOR_TITLE, TITLE_FONT_SIZE);
        title.draw();
        memberLabel.draw();
        memberInput.draw();
        Button confirmBtn(550, 260, 150, 40, L"查询");
        confirmBtn.draw();
        resultPanel.draw();
        backButton.draw();
    }

    void drawQueryAncestorsUI() {
        Label title(500, 50, L"查询成员祖先", COLOR_TITLE, TITLE_FONT_SIZE);
        title.draw();
        memberLabel.draw();
        memberInput.draw();
        Button confirmBtn(550, 260, 150, 40, L"查询");
        confirmBtn.draw();
        resultPanel.draw();
        backButton.draw();
    }

    void drawQuerySiblingsUI() {
        Label title(500, 50, L"查询成员兄弟", COLOR_TITLE, TITLE_FONT_SIZE);
        title.draw();
        memberLabel.draw();
        memberInput.draw();
        Button confirmBtn(550, 260, 150, 40, L"查询");
        confirmBtn.draw();
        resultPanel.draw();
        backButton.draw();
    }

    void drawQueryChildrenUI() {
        Label title(500, 50, L"查询成员孩子", COLOR_TITLE, TITLE_FONT_SIZE);
        title.draw();
        memberLabel.draw();
        memberInput.draw();
        Button confirmBtn(550, 260, 150, 40, L"查询");
        confirmBtn.draw();
        resultPanel.draw();
        backButton.draw();
    }

    void drawQueryDescendantsUI() {
        Label title(500, 50, L"查询成员子孙", COLOR_TITLE, TITLE_FONT_SIZE);
        title.draw();
        memberLabel.draw();
        memberInput.draw();
        Button confirmBtn(550, 260, 150, 40, L"查询");
        confirmBtn.draw();
        resultPanel.draw();
        backButton.draw();
    }

    void drawVisualTreeHint() {
        Label title(450, 300, L"家族树可视化已启动，关闭图形窗口后返回主菜单", COLOR_TITLE, TITLE_FONT_SIZE);
        title.draw();
    }
};

int main() {
    SetConsoleOutputCP(936);
    SetConsoleCP(936);

    FamilySystem familySystem;
    UIManager uiManager(familySystem);

    uiManager.init();
    uiManager.run();

    return 0;
}