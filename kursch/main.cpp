#include <raylib.h>
#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

using namespace std;

// НАСТРОЙКИ ИГРЫ
const int SCREEN_WIDTH = 750;
const int SCREEN_HEIGHT = 750;
const int CELL_SIZE = 30;
const int CELL_COUNT = 25;

const Color BACKGROUND = {191, 171, 196, 255};
const Color PANEL = {242, 237, 225, 255};
const Color DARK = {45, 43, 48, 255};
const Color GREEN_ROOM = {91, 145, 94, 255};
const Color BLUE_ROOM = {85, 125, 180, 255};
const Color RED_ROOM = {174, 83, 75, 255};

Font russianFont = {0};

void DrawTextRU(const string& text, float x, float y, float size, Color color) {
    DrawTextEx(russianFont, text.c_str(), {x, y}, size, 1.0f, color);
}

float TextWidthRU(const string& text, float size) {
    return MeasureTextEx(russianFont, text.c_str(), size, 1.0f).x;
}

void DrawCenteredTextRU(const string& text, float centerX, float y, float size, Color color) {
    DrawTextRU(text, centerX - TextWidthRU(text, size) / 2.0f, y, size, color);
}

bool PointInRect(Vector2 point, Rectangle rect) {
    return CheckCollisionPointRec(point, rect);
}

// Загружаем ASCII и основные русские символы, включая Ё и ё.
Font LoadRussianFont(const char* fileName, int fontSize) {
    vector<int> codepoints;
    for (int c = 32; c <= 126; ++c) codepoints.push_back(c);
    for (int c = 0x410; c <= 0x44F; ++c) codepoints.push_back(c);
    codepoints.push_back(0x401);
    codepoints.push_back(0x451);
    return LoadFontEx(fileName, fontSize, codepoints.data(), (int)codepoints.size());
}

// ПРЕДМЕТЫ И ИНВЕНТАРЬ
struct Item {
    string name;
    string description;
};

class Inventory {
private:
    vector<Item> items;
    bool opened = false;
    Rectangle button = {SCREEN_WIDTH - 175.0f, 18.0f, 150.0f, 42.0f};
    Rectangle closeButton = {SCREEN_WIDTH / 2.0f + 115.0f, 150.0f, 42.0f, 38.0f};

public:
    void addItem(const string& name, const string& description) {
        items.push_back({name, description});
    }

    bool isOpen() const { return opened; }
    void close() { opened = false; }

    void update(bool allowToggle = true) {
        if (IsKeyPressed(KEY_I)) opened = !opened;
        if (!allowToggle) return;

        Vector2 mouse = GetMousePosition();
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (opened) {
                if (PointInRect(mouse, closeButton)) opened = false;
            } else if (PointInRect(mouse, button)) {
                opened = true;
            }
        }
        if (opened && IsKeyPressed(KEY_ESCAPE)) opened = false;
    }

    void drawButton() const {
        DrawRectangleRounded(button, 0.18f, 8, {68, 75, 92, 255});
        DrawRectangleRoundedLines(button, 0.18f, 8, WHITE);
        DrawCenteredTextRU("ПРЕДМЕТЫ [I]", button.x + button.width / 2, button.y + 11, 18, WHITE);
    }

    void drawOverlay() const {
        if (!opened) return;

        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {0, 0, 0, 155});
        Rectangle panel = {105, 135, 540, 480};
        DrawRectangleRounded(panel, 0.04f, 8, PANEL);
        DrawRectangleRoundedLines(panel, 0.04f, 8, DARK);
        DrawCenteredTextRU("ИНВЕНТАРЬ", SCREEN_WIDTH / 2.0f, 160, 32, DARK);

        DrawRectangleRounded(closeButton, 0.15f, 6, RED);
        DrawCenteredTextRU("X", closeButton.x + closeButton.width / 2, closeButton.y + 7, 22, WHITE);

        if (items.empty()) {
            DrawCenteredTextRU("Пока у вас нет предметов", SCREEN_WIDTH / 2.0f, 340, 23, DARK);
        } else {
            float y = 225;
            for (size_t i = 0; i < items.size(); ++i) {
                DrawRectangleRounded({140, y, 470, 76}, 0.08f, 6, {225, 220, 207, 255});
                DrawRectangleRoundedLines({140, y, 470, 76}, 0.08f, 6, {115, 108, 100, 255});
                DrawTextRU(to_string(i + 1) + ". " + items[i].name, 160, y + 9, 21, DARK);
                DrawTextRU(items[i].description, 160, y + 40, 16, DARKGRAY);
                y += 88;
                if (y > 555) break;
            }
        }
        DrawCenteredTextRU("Нажмите I или X, чтобы закрыть", SCREEN_WIDTH / 2.0f, 575, 16, DARKGRAY);
    }
};

// ОБЩИЙ КЛАСС КОМНАТ
class Room {
public:
    virtual void update() = 0;
    virtual void draw() = 0;
    virtual bool isCompleted() const = 0;
    virtual bool isDefeated() const { return false; }
    virtual ~Room() = default;
};

// ИГРОК ДЛЯ КОМНАТ С ЗАДАЧАМИ
class Player {
public:
    Vector2 position = {2, 19};
    Vector2 target = {2, 19};
    float speed = 25.0f;
    bool isMoving = false;
    bool movingX = true;

    void moveTo(float x, float y) {
        target = {x, y};
        isMoving = true;
        movingX = true;
    }

    void update() {
        if (!isMoving) return;
        if (movingX) {
            float dx = target.x - position.x;
            if (fabsf(dx) < 0.1f) {
                position.x = target.x;
                movingX = false;
            } else {
                float step = speed * GetFrameTime();
                if (step > fabsf(dx)) step = fabsf(dx);
                position.x += (dx > 0 ? 1 : -1) * step;
            }
        } else {
            float dy = target.y - position.y;
            if (fabsf(dy) < 0.1f) {
                position.y = target.y;
                isMoving = false;
            } else {
                float step = speed * GetFrameTime();
                if (step > fabsf(dy)) step = fabsf(dy);
                position.y += (dy > 0 ? 1 : -1) * step;
            }
        }
    }

    void draw() const {
        float cx = (position.x + 0.5f) * CELL_SIZE;
        float cy = (position.y + 0.5f) * CELL_SIZE;
        DrawCircle((int)cx, (int)(cy - 15), 8, BLACK);
        DrawLine((int)cx, (int)(cy - 7), (int)cx, (int)(cy + 8), BLACK);
        DrawLine((int)(cx - 12), (int)(cy + 2), (int)(cx + 12), (int)(cy + 2), BLACK);
        DrawLine((int)cx, (int)(cy + 8), (int)(cx - 9), (int)(cy + 20), BLACK);
        DrawLine((int)cx, (int)(cy + 8), (int)(cx + 9), (int)(cy + 20), BLACK);
    }
};

struct EquationData {
    string text;
    int answer;
    string title;
    string rewardName;
    string rewardDescription;
};

// Три варианта задач
const vector<EquationData> puzzleVariants = {
    {"2x + 5 = 13", 4, "ЗАЛ ДВОИЧНОГО КОДА", "Медальон единицы", "Старый медальон с выгравированной единицей."},
    {"3x - 2 = 16", 6, "КОМНАТА ЧЕТЫРЁХ РЫЧАГОВ", "Синий двоичный кристалл", "Кристалл, внутри которого мерцают цифры."},
    {"5x = 45", 9, "ЗАПЕЧАТАННЫЙ АРХИВ", "Руна восьмёрки", "Руна, найденная за решением последнего уравнения."}
};

class Lever {
public:
    Vector2 position;
    int valueBit;
    bool state = false;
    Rectangle hitbox;

    Lever(Vector2 pos, int value) : position(pos), valueBit(value) {
        hitbox = {pos.x * (float)CELL_SIZE, pos.y * (float)CELL_SIZE,
                  CELL_SIZE * 2.0f, CELL_SIZE * 2.0f};
    }

    void toggle() { state = !state; }
    int value() const { return state ? valueBit : 0; }

    void draw() const {
        float x = position.x * CELL_SIZE;
        float y = position.y * CELL_SIZE;
        DrawRectangle((int)x, (int)y, CELL_SIZE * 2, CELL_SIZE * 2, WHITE);
        DrawRectangleLines((int)x, (int)y, CELL_SIZE * 2, CELL_SIZE * 2, BLACK);
        float cx = x + CELL_SIZE;
        float cy = y + CELL_SIZE;
        if (state) {
            DrawLine((int)cx, (int)cy, (int)(cx + 18), (int)(cy - 18), BLACK);
            DrawCircle((int)(cx + 18), (int)(cy - 18), 6, RED);
        } else {
            DrawLine((int)cx, (int)cy, (int)(cx + 18), (int)(cy + 18), BLACK);
            DrawCircle((int)(cx + 18), (int)(cy + 18), 6, BLACK);
        }
        DrawCenteredTextRU(to_string(valueBit), cx, y + CELL_SIZE * 2 + 5, 18, BLACK);
    }
};

class PuzzleRoom : public Room {
private:
    int variant;
    EquationData data;
    Player player;
    vector<Lever> levers;
    Rectangle checkButton = {600, 300, 105, 60};
    Rectangle exitDoor = {690, 540, 30, 60};
    bool doorOpen = false;
    bool completed = false;
    int errors = 0;
    float failTimer = 0.0f;

    enum class PendingAction { NONE, TOGGLE_LEVER, CHECK_ANSWER, EXIT };
    PendingAction pending = PendingAction::NONE;
    int pendingLever = -1;

    int currentValue() const {
        int sum = 0;
        for (const Lever& lever : levers) sum += lever.value();
        return sum;
    }

    void performPendingAction() {
        if (player.isMoving || pending == PendingAction::NONE) return;

        if (pending == PendingAction::TOGGLE_LEVER && pendingLever >= 0) {
            levers[pendingLever].toggle();
        } else if (pending == PendingAction::CHECK_ANSWER) {
            if (currentValue() == data.answer) {
                doorOpen = true;
            } else {
                ++errors;
                failTimer = 0.65f;
                if (errors >= 4) {
                    errors = 0;
                    for (Lever& lever : levers) lever.state = false;
                }
            }
        } else if (pending == PendingAction::EXIT && doorOpen) {
            completed = true;
        }

        pending = PendingAction::NONE;
        pendingLever = -1;
    }

public:
    explicit PuzzleRoom(int variantIndex) : variant(variantIndex % (int)puzzleVariants.size()),
                                             data(puzzleVariants[variant]) {
        levers.emplace_back(Vector2{4, 10}, 1);
        levers.emplace_back(Vector2{8, 10}, 2);
        levers.emplace_back(Vector2{12, 10}, 4);
        levers.emplace_back(Vector2{16, 10}, 8);
    }

    bool isCompleted() const override { return completed; }

    void update() override {
        if (completed) return;
        player.update();
        if (failTimer > 0) failTimer -= GetFrameTime();
        performPendingAction();

        if (player.isMoving || pending != PendingAction::NONE) return;
        if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return;

        Vector2 mouse = GetMousePosition();
        for (int i = 0; i < (int)levers.size(); ++i) {
            if (PointInRect(mouse, levers[i].hitbox)) {
                player.moveTo(levers[i].position.x + 1, levers[i].position.y + 1);
                pending = PendingAction::TOGGLE_LEVER;
                pendingLever = i;
                return;
            }
        }

        if (PointInRect(mouse, checkButton)) {
            player.moveTo(20.0f, 11.0f);
            pending = PendingAction::CHECK_ANSWER;
            return;
        }

        if (doorOpen && PointInRect(mouse, exitDoor)) {
            player.moveTo(23.0f, 19.0f);
            pending = PendingAction::EXIT;
        }
    }

    void draw() override {
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {213, 205, 190, 255});
        DrawRectangleLinesEx({CELL_SIZE, CELL_SIZE, CELL_SIZE * 23.0f, CELL_SIZE * 23.0f}, 3, DARK);
        DrawRectangle(30, 540, 30, 60, DARKGRAY);

        DrawCenteredTextRU(data.title, SCREEN_WIDTH / 2.0f, 45, 27, DARK);
        DrawRectangle(150, 100, 450, 75, PANEL);
        DrawRectangleLines(150, 100, 450, 75, DARK);
        DrawCenteredTextRU(data.text, SCREEN_WIDTH / 2.0f, 119, 32, DARK);
        DrawCenteredTextRU("Соберите ответ в двоичном виде", SCREEN_WIDTH / 2.0f, 185, 18, DARKGRAY);

        for (const Lever& lever : levers) lever.draw();

        DrawRectangleRec(checkButton, failTimer > 0 ? RED : (doorOpen ? GREEN : BLUE_ROOM));
        DrawRectangleLinesEx(checkButton, 2, DARK);
        DrawCenteredTextRU("ПРОВЕРИТЬ", checkButton.x + checkButton.width / 2, checkButton.y + 19, 17, WHITE);

        DrawRectangleRec(exitDoor, doorOpen ? GREEN : GRAY);
        DrawRectangleLinesEx(exitDoor, 2, DARK);
        DrawCenteredTextRU("ВЫХОД", exitDoor.x - 22, exitDoor.y - 25, 16, DARK);

        player.draw();

        DrawRectangle(20, 650, 710, 75, PANEL);
        DrawRectangleLines(20, 650, 710, 75, DARK);
        DrawTextRU("Текущее значение: " + to_string(currentValue()), 38, 663, 20, DARK);
        DrawTextRU("Ошибки: " + to_string(errors) + "/4", 38, 692, 17, errors >= 3 ? RED : DARK);
        DrawTextRU(doorOpen ? "Дверь открыта! Нажмите на выход." : "Нажимайте на рычаги, затем проверьте ответ.",
                   300, 677, 17, DARK);

        if (completed) {
            DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {255, 255, 255, 210});
            DrawCenteredTextRU("КОМНАТА ПРОЙДЕНА!", SCREEN_WIDTH / 2.0f, 330, 38, GREEN_ROOM);
        }
    }
};

// ТРИ ВАРИАНТА БОЕВЫХ КОМНАТ
struct EnemyData {
    string name;
    int hp;
    int minDamage;
    int maxDamage;
    Color color;
    string description;
};

const vector<EnemyData> enemyVariants = {
    {"ЛЕСНОЙ СЛИЗЕНЬ", 55, 6, 12, {68, 145, 83, 255}, "Медленный, но упрямый противник."},
    {"КАМЕННЫЙ СТРАЖ", 80, 8, 15, {112, 119, 132, 255}, "Крепкий страж древних руин."},
    {"ТЕНЕВОЙ РЫЦАРЬ", 105, 10, 18, {91, 72, 125, 255}, "Опасный противник последнего этапа."}
};

class FightRoom : public Room {
private:
    EnemyData enemy;
    int playerHP = 100;
    const int maxPlayerHP = 100;
    int enemyHP;
    bool completed = false;
    bool defeated = false;
    bool defending = false;
    string message = "Противник появился!";
    Rectangle attackButton = {105, 625, 190, 65};
    Rectangle defendButton = {325, 625, 190, 65};

    void drawHealthBar(float x, float y, int hp, int maxHP, float width) const {
        DrawRectangle((int)x, (int)y, (int)width, 22, DARKGRAY);
        float fill = maxHP > 0 ? width * (float)hp / (float)maxHP : 0;
        if (fill < 0) fill = 0;
        Color healthColor = GREEN;
        if (hp < maxHP * 0.3f) healthColor = RED;
        else if (hp < maxHP * 0.6f) healthColor = ORANGE;
        DrawRectangle((int)x, (int)y, (int)fill, 22, healthColor);
        DrawRectangleLines((int)x, (int)y, (int)width, 22, DARK);
        DrawCenteredTextRU(to_string(hp) + " / " + to_string(maxHP), x + width / 2, y + 2, 16, WHITE);
    }

    void enemyTurn() {
        int damage = GetRandomValue(enemy.minDamage, enemy.maxDamage);
        if (defending) {
            damage = (damage + 1) / 2;
            defending = false;
        }
        playerHP = max(0, playerHP - damage);
        message = enemy.name + " наносит " + to_string(damage) + " урона!";
        if (playerHP <= 0) {
            defeated = true;
            message = "Вы проиграли. Нажмите R, чтобы повторить бой.";
        }
    }

    void attack() {
        if (completed || defeated || (inventoryOpen)) return;
        int damage = GetRandomValue(13, 21);
        enemyHP = max(0, enemyHP - damage);
        message = "Вы нанесли " + to_string(damage) + " урона!";
        if (enemyHP <= 0) {
            completed = true;
            message = "Победа! Противник повержен.";
            return;
        }
        enemyTurn();
    }

    void defend() {
        if (completed || defeated || inventoryOpen) return;
        defending = true;
        message = "Вы приготовились к защите.";
        enemyTurn();
    }

    void restart() {
        playerHP = maxPlayerHP;
        enemyHP = enemy.hp;
        completed = false;
        defeated = false;
        defending = false;
        message = "Противник появился!";
    }

    //ИНВЕНРАТЬ
    bool inventoryOpen = false;

public:
    explicit FightRoom(int variant) : enemy(enemyVariants[variant % (int)enemyVariants.size()]), enemyHP(enemy.hp) {}

    bool isCompleted() const override { return completed; }
    bool isDefeated() const override { return defeated; }
    void setInventoryOpen(bool value) { inventoryOpen = value; }

    void update() override {
        if (inventoryOpen) return;
        if (defeated) {
            if (IsKeyPressed(KEY_R)) restart();
            return;
        }
        if (completed) return;

        if (IsKeyPressed(KEY_ONE)) attack();
        if (IsKeyPressed(KEY_TWO)) defend();

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 mouse = GetMousePosition();
            if (PointInRect(mouse, attackButton)) attack();
            else if (PointInRect(mouse, defendButton)) defend();
        }
    }

    void draw() override {
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {222, 222, 205, 255});
        DrawRectangle(25, 55, 700, 535, {207, 220, 190, 255});
        DrawRectangleLinesEx({25, 55, 700, 535}, 3, DARK);
        DrawCenteredTextRU("БОЕВАЯ КОМНАТА", SCREEN_WIDTH / 2.0f, 18, 27, DARK);

        DrawRectangle(390, 105, 300, 105, PANEL);
        DrawRectangleLines(390, 105, 300, 105, DARK);
        DrawTextRU(enemy.name, 410, 120, 21, DARK);
        drawHealthBar(410, 158, enemyHP, enemy.hp, 255);
        DrawTextRU(enemy.description, 410, 185, 14, DARKGRAY);

        // ПРОТИВНИКИ ПРОСТЫЕ
        DrawEllipse(535, 330, enemy.hp > 90 ? 76 : 64, enemy.hp > 90 ? 67 : 55, enemy.color);
        DrawCircle(510, 310, 9, WHITE);
        DrawCircle(560, 310, 9, WHITE);
        DrawCircle(510, 310, 4, BLACK);
        DrawCircle(560, 310, 4, BLACK);
        DrawLine(520, 355, 550, 355, DARK);

        DrawRectangle(55, 390, 300, 130, PANEL);
        DrawRectangleLines(55, 390, 300, 130, DARK);
        DrawTextRU("ИГРОК", 78, 405, 23, DARK);
        drawHealthBar(78, 448, playerHP, maxPlayerHP, 250);
        DrawTextRU("Здоровье героя", 78, 480, 16, DARKGRAY);

        DrawRectangle(35, 550, 680, 55, WHITE);
        DrawRectangleLines(35, 550, 680, 55, DARK);
        DrawCenteredTextRU(message, SCREEN_WIDTH / 2.0f, 566, 19, DARK);

        DrawRectangleRounded(attackButton, 0.12f, 8, (completed || defeated) ? GRAY : RED_ROOM);
        DrawRectangleRoundedLines(attackButton, 0.12f, 8, DARK);
        DrawCenteredTextRU("АТАКА [1]", attackButton.x + attackButton.width / 2, attackButton.y + 20, 22, WHITE);

        DrawRectangleRounded(defendButton, 0.12f, 8, (completed || defeated) ? GRAY : BLUE_ROOM);
        DrawRectangleRoundedLines(defendButton, 0.12f, 8, DARK);
        DrawCenteredTextRU("ЗАЩИТА [2]", defendButton.x + defendButton.width / 2, defendButton.y + 20, 22, WHITE);

        if (completed || defeated) {
            DrawRectangle(100, 245, 550, 145, {255, 255, 255, 225});
            DrawRectangleLinesEx({100, 245, 550, 145}, 3, DARK);
            DrawCenteredTextRU(completed ? "ПОБЕДА!" : "ПОРАЖЕНИЕ!", 375, 270, 42, completed ? GREEN_ROOM : RED);
            DrawCenteredTextRU(completed ? "Комната пройдена" : "Нажмите R, чтобы начать заново", 375, 330, 21, DARK);
        }
    }
};

// КАРТА ЗАБЕГА
enum class NodeType { START, FIGHT, PUZZLE };

struct MapNode {
    int id;
    Vector2 position;
    NodeType type;
    int variant;
    vector<int> next;
    bool completed = false;
};

class GameMap {
private:
    vector<MapNode> nodes;
    int currentNode = 0;
    int selectedNode = -1;

public:
    GameMap() {
        // Заготовленный маршрут
        nodes = {
            {0, {375, 105}, NodeType::START, 0, {1}, true},
            {1, {375, 250}, NodeType::FIGHT, 0, {2, 3, 4}, false},
            {2, {175, 430}, NodeType::PUZZLE, 1, {5}, false},
            {3, {375, 430}, NodeType::FIGHT, 1, {5}, false},
            {4, {575, 430}, NodeType::PUZZLE, 2, {5}, false},
            {5, {375, 610}, NodeType::FIGHT, 2, {}, false}
        };
    }

    int getCurrentNode() const { return currentNode; }
    int getSelectedNode() const { return selectedNode; }

    bool isAvailable(int id) const {
        const vector<int>& next = nodes[currentNode].next;
        return find(next.begin(), next.end(), id) != next.end() && !nodes[id].completed;
    }

    bool isFinalNode(int id) const { return id == 5; }

    void update() {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 mouse = GetMousePosition();
            for (const MapNode& node : nodes) {
                if (!isAvailable(node.id)) continue;
                Rectangle hit = {node.position.x - 42, node.position.y - 42, 84, 84};
                if (PointInRect(mouse, hit)) {
                    selectedNode = node.id;
                    return;
                }
            }
        }
    }

    bool hasSelection() const { return selectedNode >= 0; }

    NodeType selectedType() const { return nodes[selectedNode].type; }
    int selectedVariant() const { return nodes[selectedNode].variant; }

    void enterSelected() {
        if (selectedNode < 0) return;
        currentNode = selectedNode;
        selectedNode = -1;
    }

    void completeCurrent() {
        nodes[currentNode].completed = true;
    }

    bool runFinished() const {
        return currentNode == 5 && nodes[5].completed;
    }

    void cancelSelection() { selectedNode = -1; }

    void draw() const {
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {225, 219, 205, 255});
        DrawCenteredTextRU("КАРТА ПУТЕШЕСТВИЯ", SCREEN_WIDTH / 2.0f, 25, 31, DARK);
        DrawCenteredTextRU("Выберите одну из доступных соседних комнат", SCREEN_WIDTH / 2.0f, 65, 17, DARKGRAY);

        // Линии маршрутов.
        for (const MapNode& node : nodes) {
            for (int nextId : node.next) {
                const MapNode& next = nodes[nextId];
                DrawLineEx(node.position, next.position, 5, {130, 123, 111, 255});
            }
        }

        for (const MapNode& node : nodes) {
            bool available = isAvailable(node.id);
            bool current = node.id == currentNode;
            Color color = {150, 145, 135, 255};
            if (node.type == NodeType::START) color = {105, 130, 155, 255};
            if (node.type == NodeType::FIGHT) color = RED_ROOM;
            if (node.type == NodeType::PUZZLE) color = BLUE_ROOM;
            if (node.completed) color = GREEN_ROOM;
            if (available) color = YELLOW;

            float radius = current ? 38.0f : 31.0f;
            DrawCircleV(node.position, radius + 5, DARK);
            DrawCircleV(node.position, radius, color);
            if (available) DrawCircleLines((int)node.position.x, (int)node.position.y, radius + 9, ORANGE);

            string label = "?";
            if (node.type == NodeType::START) label = "СТАРТ";
            else if (node.type == NodeType::FIGHT) label = "БОЙ";
            else label = "ЗАДАЧА";
            DrawCenteredTextRU(label, node.position.x, node.position.y - 9, 16, (available || node.completed || current) ? DARK : WHITE);
            if (node.completed) DrawCenteredTextRU("✓", node.position.x, node.position.y + 12, 16, WHITE);
        }

        DrawRectangleRounded({65, 680, 620, 42}, 0.12f, 8, PANEL);
        DrawCenteredTextRU("Пройденные комнаты отмечены зелёным. Доступные — жёлтым.", 375, 692, 16, DARK);

        if (selectedNode >= 0) {
            const MapNode& node = nodes[selectedNode];
            DrawRectangle(125, 285, 500, 145, {255, 255, 255, 235});
            DrawRectangleLinesEx({125, 285, 500, 145}, 3, DARK);
            string typeText = node.type == NodeType::FIGHT ? "БОЕВАЯ КОМНАТА" : "КОМНАТА С ЗАДАЧЕЙ";
            DrawCenteredTextRU(typeText, 375, 305, 27, DARK);
            DrawCenteredTextRU("Нажмите ENTER, чтобы войти", 375, 355, 20, DARKGRAY);
            DrawCenteredTextRU("ESC — отменить выбор", 375, 390, 16, DARKGRAY);
        }
    }
};

// ГЛАВНЫЙ ИГРОВОЙ ЦИКЛ
enum class ScreenState { MENU, PUZZLE, MAP, FIGHT, VICTORY };

int main() {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Путешествие: задачи и сражения");
    SetTargetFPS(60);

    russianFont = LoadRussianFont("DejaVuSans.ttf", 32);
    if (russianFont.texture.id == 0) {
        TraceLog(LOG_WARNING, "Не удалось загрузить DejaVuSans.ttf. Проверьте расположение файла.");
    }

    ScreenState screen = ScreenState::MENU;
    ScreenState nextScreen = ScreenState::MENU;
    bool fading = false;
    bool fadeToBlack = true;
    float fadeAlpha = 0.0f;
    const float fadeSpeed = 520.0f;

    unique_ptr<Room> currentRoom;
    GameMap gameMap;
    Inventory inventory;
    bool initialPuzzleRewardGiven = false;
    bool currentMapPuzzleRewardGiven = false;

    Rectangle startButton = {225, 330, 300, 75};
    Rectangle exitButton = {225, 430, 300, 75};

    auto beginTransition = [&](ScreenState target) {
        if (fading) return;
        nextScreen = target;
        fading = true;
        fadeToBlack = true;
        fadeAlpha = 0.0f;
    };

    auto createSelectedMapRoom = [&]() {
        if (!gameMap.hasSelection()) return;
        NodeType type = gameMap.selectedType();
        int variant = gameMap.selectedVariant();
        gameMap.enterSelected();
        currentMapPuzzleRewardGiven = false;
        if (type == NodeType::FIGHT) {
            currentRoom = make_unique<FightRoom>(variant);
            screen = ScreenState::FIGHT;
        } else if (type == NodeType::PUZZLE) {
            currentRoom = make_unique<PuzzleRoom>(variant);
            screen = ScreenState::PUZZLE;
        }
    };

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        if (fading) {
            if (fadeToBlack) {
                fadeAlpha += fadeSpeed * dt;
                if (fadeAlpha >= 255.0f) {
                    fadeAlpha = 255.0f;
                    screen = nextScreen;
                    fadeToBlack = false;
                }
            } else {
                fadeAlpha -= fadeSpeed * dt;
                if (fadeAlpha <= 0.0f) {
                    fadeAlpha = 0.0f;
                    fading = false;
                }
            }
        } else {
            if (screen == ScreenState::MENU) {
                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    Vector2 mouse = GetMousePosition();
                    if (PointInRect(mouse, startButton)) {
                        currentRoom = make_unique<PuzzleRoom>(0);
                        initialPuzzleRewardGiven = false;
                        beginTransition(ScreenState::PUZZLE);
                    } else if (PointInRect(mouse, exitButton)) {
                        break;
                    }
                }
            } else if (screen == ScreenState::PUZZLE) {
                currentRoom->update();
                if (currentRoom->isCompleted()) {
                    if (!initialPuzzleRewardGiven && !currentMapPuzzleRewardGiven) {
                        // награды за задачи, отображение                                                                                       КАРОЧ Я ПЛАНИРУЮ МОЖЕТ ПРЕДМЕТЫ СДЕЛАТЬ ТУТ ЧИСТО ПРОТОТИП ТЕКСТОВЫЙ И КАРТИНКИ
                        inventory.addItem(puzzleVariants[0].rewardName, puzzleVariants[0].rewardDescription);
                        initialPuzzleRewardGiven = true;
                    } else if (!currentMapPuzzleRewardGiven) {
                        // награды за задачи
                        int completedPuzzleVariant = 1;
                        if (gameMap.getCurrentNode() == 4) completedPuzzleVariant = 2;
                        inventory.addItem(puzzleVariants[completedPuzzleVariant].rewardName,
                                          puzzleVariants[completedPuzzleVariant].rewardDescription);
                        currentMapPuzzleRewardGiven = true;
                    }
                    if (initialPuzzleRewardGiven && screen == ScreenState::PUZZLE && gameMap.getCurrentNode() == 0 && !gameMap.runFinished()) {
                        // первое открытие карты
                        beginTransition(ScreenState::MAP);
                    } else {
                        gameMap.completeCurrent();
                        if (gameMap.runFinished()) beginTransition(ScreenState::VICTORY);
                        else beginTransition(ScreenState::MAP);
                    }
                }
            } else if (screen == ScreenState::MAP) {
                inventory.update();
                if (!inventory.isOpen()) {
                    gameMap.update();
                    if (gameMap.hasSelection()) {
                        if (IsKeyPressed(KEY_ENTER)) {
                            createSelectedMapRoom();
                        } else if (IsKeyPressed(KEY_ESCAPE)) {
                            gameMap.cancelSelection();
                        }
                    }
                }
            } else if (screen == ScreenState::FIGHT) {
                inventory.update();
                FightRoom* fight = dynamic_cast<FightRoom*>(currentRoom.get());
                if (fight) fight->setInventoryOpen(inventory.isOpen());
                if (!inventory.isOpen()) currentRoom->update();
                if (currentRoom->isCompleted()) {
                    gameMap.completeCurrent();
                    if (gameMap.runFinished()) beginTransition(ScreenState::VICTORY);
                    else beginTransition(ScreenState::MAP);
                }
            } else if (screen == ScreenState::VICTORY) {
                if (IsKeyPressed(KEY_ENTER)) {
                    currentRoom.reset();
                    gameMap = GameMap();
                    inventory = Inventory();
                    initialPuzzleRewardGiven = false;
                    beginTransition(ScreenState::MENU);
                }
            }
        }

        BeginDrawing();
        ClearBackground(BACKGROUND);

        if (screen == ScreenState::MENU) {
            DrawRectangleGradientV(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {75, 78, 105, 255}, {35, 38, 55, 255});
            DrawCenteredTextRU("ПУТЕШЕСТВИЕ", SCREEN_WIDTH / 2.0f, 170, 48, WHITE);
            DrawCenteredTextRU("ЗАДАЧИ И СРАЖЕНИЯ", SCREEN_WIDTH / 2.0f, 230, 23, {220, 220, 230, 255});
            DrawRectangleRounded(startButton, 0.16f, 10, GREEN_ROOM);
            DrawRectangleRoundedLines(startButton, 0.16f, 10, WHITE);
            DrawCenteredTextRU("НАЧАТЬ", SCREEN_WIDTH / 2.0f, startButton.y + 20, 28, WHITE);
            DrawRectangleRounded(exitButton, 0.16f, 10, RED_ROOM);
            DrawRectangleRoundedLines(exitButton, 0.16f, 10, WHITE);
            DrawCenteredTextRU("ВЫЙТИ", SCREEN_WIDTH / 2.0f, exitButton.y + 20, 28, WHITE);
        } else if (screen == ScreenState::PUZZLE) {
            if (currentRoom) currentRoom->draw();
        } else if (screen == ScreenState::FIGHT) {
            if (currentRoom) currentRoom->draw();
            inventory.drawButton();
            inventory.drawOverlay();
        } else if (screen == ScreenState::MAP) {
            gameMap.draw();
            inventory.drawButton();
            inventory.drawOverlay();
        } else if (screen == ScreenState::VICTORY) {
            DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {44, 60, 53, 255});
            DrawCenteredTextRU("ПУТЕШЕСТВИЕ ЗАВЕРШЕНО!", SCREEN_WIDTH / 2.0f, 260, 38, WHITE);
            DrawCenteredTextRU("Вы прошли все комнаты этого маршрута.", SCREEN_WIDTH / 2.0f, 330, 22, WHITE);
            DrawCenteredTextRU("Нажмите ENTER, чтобы вернуться в меню", SCREEN_WIDTH / 2.0f, 420, 19, {220, 220, 220, 255});
        }

        if (fading) {
            DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {0, 0, 0, (unsigned char)fadeAlpha});
        }

        EndDrawing();
    }

    currentRoom.reset();
    if (russianFont.texture.id != 0) UnloadFont(russianFont);
    CloseWindow();
    return 0;
}
