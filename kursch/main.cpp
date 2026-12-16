#include <raylib.h>
#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <vector>
using namespace std;

// Глобальные текстуры мне пока лень как то по другому это делать может переделаем переделаем когда будем показывать сметанке
Texture2D texLeverBase = {0};
Texture2D texLeverOff = {0};
Texture2D texLeverOn = {0};
Texture2D texSlime = {0};
Texture2D texStoneGuard = {0};
Image slimeAnimation = {0};
int slimeFrameCount = 0;
int slimeCurrentFrame = 0;
float slimeFrameTimer = 0.0f;
const float SLIME_FRAME_DURATION = 0.10f;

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

// Загружаем ASCii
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
    Color iconColor = {120, 110, 100, 255};
    string iconLabel = "?";
};

class Inventory {                       //КЛАСС 1
private:
    vector<Item> items;
    bool opened = false;
    Rectangle button = {535, 625, 190, 65};
    Rectangle closeButton = {SCREEN_WIDTH / 2.0f + 115.0f, 150.0f, 42.0f, 38.0f};
    int clickedItem = -1;
public:
    void addItem(const string& name, const string& description) {
        for (const Item& item : items) if (item.name == name) return;
        items.push_back({name, description,
            Color{(unsigned char)GetRandomValue(70, 200),
                  (unsigned char)GetRandomValue(70, 200),
                  (unsigned char)GetRandomValue(70, 200), 255},
            string(1, name.empty() ? '?' : name[0])});
    }
    bool isOpen() const { return opened; }
    void close() { opened = false; }
    int itemCount() const { return (int)items.size(); }
    const string& itemName(int i) const { return items[i].name; }
    int takeUsedItem() {
        int r = clickedItem;
        clickedItem = -1;
        return r;
    }
    void removeAt(int i) {
        if (i >= 0 && i < (int)items.size()) items.erase(items.begin() + i);
    }
    void setButton(Rectangle r) { button = r; }
    static Rectangle itemRect(int i) {
        return {130, 215 + 94.0f * i, 490, 82};
    }
    void update(bool allowToggle = true) {
        if (IsKeyPressed(KEY_I)) opened = !opened;
        if (!allowToggle) return;
        Vector2 mouse = GetMousePosition();
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (opened) {
                if (PointInRect(mouse, closeButton)) {
                    opened = false;
                } else {
                    for (int i = 0; i < (int)items.size(); ++i) {
                        if (PointInRect(mouse, itemRect(i))) {
                            clickedItem = i;
                            break;
                        }
                    }
                }
            } else if (PointInRect(mouse, button)) {
                opened = true;
            }
        }
        if (opened && IsKeyPressed(KEY_ESCAPE)) opened = false;
    }
    void drawButton() const {
        DrawRectangleRounded(button, 0.12f, 8, {68, 75, 92, 255});
        DrawRectangleRoundedLines(button, 0.12f, 8, DARK);
        DrawCenteredTextRU("ИНВЕНТАРЬ [I]", button.x + button.width / 2,
            button.y + button.height / 2 - 11, 20, WHITE);
    }
    void drawOverlay() const {
        if (!opened) return;
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {0, 0, 0, 155});
        Rectangle panel = {105, 135, 540, 480};
        DrawRectangleRounded(panel, 0.04f, 8, PANEL);
        DrawRectangleRoundedLines(panel, 0.04f, 8, DARK);
        DrawCenteredTextRU("ИНВЕНТАРЬ", SCREEN_WIDTH / 2.0f, 155, 30, DARK);
        DrawRectangleRounded(closeButton, 0.15f, 6, RED);
        DrawCenteredTextRU("X", closeButton.x + closeButton.width / 2, closeButton.y + 7, 22, WHITE);
        if (items.empty()) {
            DrawCenteredTextRU("Пока у вас нет предметов", SCREEN_WIDTH / 2.0f, 340, 23, DARK);
        } else {
            for (int i = 0; i < (int)items.size(); ++i) {
                Rectangle card = itemRect(i);
                if (card.y > 545) break;
                bool hovered = PointInRect(GetMousePosition(), card);
                DrawRectangleRounded(card, 0.08f, 6,
                    hovered ? Color{210, 205, 190, 255} : Color{225, 220, 207, 255});
                DrawRectangleRoundedLines(card, 0.08f, 6,
                    hovered ? BLUE_ROOM : Color{115, 108, 100, 255});
                Rectangle icon = {card.x + 12, card.y + 11, 60, 60};
                DrawRectangleRounded(icon, 0.12f, 6, items[i].iconColor);
                DrawRectangleRoundedLines(icon, 0.12f, 6, DARK);
                DrawCenteredTextRU(items[i].iconLabel, icon.x + icon.width / 2, icon.y + 17, 26, WHITE);
                DrawTextRU(to_string(i + 1) + ". " + items[i].name, card.x + 86, card.y + 10, 21, DARK);
                DrawTextRU(items[i].description, card.x + 86, card.y + 45, 15, DARKGRAY);
            }
            DrawCenteredTextRU("ЛКМ по предмету — использовать", SCREEN_WIDTH / 2.0f, 555, 15, DARKGRAY);
        }
        DrawCenteredTextRU("Нажмите I или X, чтобы закрыть", SCREEN_WIDTH / 2.0f, 580, 16, DARKGRAY);
    }
};

// ОБЩИЙ КЛАСС КОМНАТ
class Room {                    //КЛАСС 2, УРОВЕНЬ НАСЛЕДОВАНИЯ 1
public:
    virtual void update() = 0;
    virtual void draw() const = 0;
    virtual bool isCompleted() const = 0;
    virtual bool isDefeated() const { return false; }
    virtual ~Room() = default;
};

// ИГРОК ДЛЯ КОМНАТ С ЗАДАЧАМИ
class Player {                      //КЛАСС 3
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

const vector<EquationData> puzzleVariants = {
    {"", 0, "ЗАЛ ДВОИЧНОГО КОДА", "Медальон единицы", "Старый медальон с единицей. Каждая вторая атака наносит +4 урона."},
    {"", 0, "КОМНАТА ЧЕТЫРЁХ РЫЧАГОВ", "Синий двоичный кристалл", "Кристалл с цифрами. Следующая защита действует на два удара."},
    {"", 0, "ЗАПЕЧАТАННЫЙ АРХИВ", "Корм для кота", "Особая рыбная порция. Позволяет пройти бой с подозрительным котом."},
    {"", 0, "ХРАНИЛИЩЕ НУЛЕЙ", "Амулет нулевого бита", "Одноразовый амулет. В бою восстанавливает 30 единиц здоровья."},
    {"", 0, "РУННЫЙ ТЕРМИНАЛ", "Руна восьмёрки", "Руна 1000₂. Следующая атака получает +8 урона."},
    {"", 0, "БИТВА ЗА РЕГИСТР", "Бинарный накопитель", "Накопитель 1010₂. Увеличивает силу следующей атаки на 5."},
    {"", 0, "СЕКРЕТНЫЙ СЕКТОР", "Печать старшего бита", "Печать 10000₂. Позволяет полностью погасить следующий удар врага."}
};

const vector<pair<string, int>> equationPool = {
    {"x + 3 = 4", 1},
    {"2x = 6", 3},
    {"x + 6 = 14", 8},
    {"2x + 5 = 13", 4},
    {"3x = 12", 4},
    {"2x - 2 = 8", 5},
    {"x + 9 = 15", 6},
    {"3x - 3 = 18", 7},
    {"5x = 45", 9},
    {"2x + 3 = 15", 6},
    {"4x - 4 = 16", 5},
    {"2x = 22", 11},
    {"x - 2 = 10", 12},
    {"3x + 1 = 13", 4},
    {"x + 11 = 15", 4},
    {"2x + 8 = 24", 8}, {"4x = 28", 7}, {"3x + 6 = 21", 5},
    {"5x - 5 = 20", 5}, {"2x - 6 = 10", 8}, {"x / 2 = 6", 12},
    {"4x + 4 = 20", 4}
};

// РЫЧАГ 
class Lever {                       //КЛАСС 4
public:
    Vector2 position;
    int valueBit;
    bool state = false;
    Rectangle hitbox;

    static constexpr float LEVER_W = 50.0f;
    static constexpr float LEVER_H = 90.0f;

    Lever(Vector2 pos, int value) : position(pos), valueBit(value) {
        hitbox = {pos.x * (float)CELL_SIZE, pos.y * (float)CELL_SIZE,
                  LEVER_W, LEVER_H};
    }

    void toggle() { state = !state; }
    int value() const { return state ? valueBit : 0; }

    void draw() const {
        float x = position.x * CELL_SIZE;
        float y = position.y * CELL_SIZE;
        float w = LEVER_W;
        float h = LEVER_H;

        if (texLeverBase.id != 0) {
            DrawTexturePro(texLeverBase,
                {0, 0, (float)texLeverBase.width, (float)texLeverBase.height},
                {x, y, w, h},
                {0, 0}, 0.0f, WHITE);
        } else {
            DrawRectangle((int)x, (int)y, (int)w, (int)h, {180, 120, 80, 255});
            DrawRectangleLines((int)x, (int)y, (int)w, (int)h, BLACK);
        }

        Texture2D& leverTex = state ? texLeverOn : texLeverOff;
        if (leverTex.id != 0) {
            float scale = (w * 0.85f) / leverTex.width;
            float lw = leverTex.width * scale;
            float lh = leverTex.height * scale;
            float cx = x + w / 2.0f;
            float cy = state ? (y + h * 0.28f) : (y + h * 0.72f);
            DrawTexturePro(leverTex,
                {0, 0, (float)leverTex.width, (float)leverTex.height},
                {cx - lw / 2, cy - lh / 2, lw, lh},
                {0, 0}, 0.0f, WHITE);
        } else {
            // Запасной вариант если текстура не загрузилась
            float cx = x + w / 2.0f;
            float cy = state ? (y + h * 0.28f) : (y + h * 0.72f);
            DrawRectangle((int)(cx - 8), (int)(cy - 15), 16, 30, 
                state ? Color{100, 150, 200, 255} : Color{150, 100, 80, 255});
            DrawRectangleLines((int)(cx - 8), (int)(cy - 15), 16, 30, BLACK);
        }

        DrawCenteredTextRU(to_string(valueBit), x + w / 2, y + h + 5, 18, BLACK);
    }
};

class PuzzleRoom : public Room {                //КЛАСС 5 УРОВЕНЬ НАСЛЕДОВАНИЯ 2
private:
    int variant;
    EquationData data;
    int equationIndex = 0;
    Player player;
    vector<Lever> levers;
    Rectangle checkButton = {600, 300, 105, 60};
    Rectangle exitDoor = {690, 540, 30, 60};
    bool doorOpen = false;
    bool completed = false;
    int errors = 0;
    float failTimer = 0.0f;
    string roomMessage;
    float messageTimer = 0.0f;
    enum class PendingAction { NONE, TOGGLE_LEVER, CHECK_ANSWER, EXIT };
    PendingAction pending = PendingAction::NONE;
    int pendingLever = -1;

    int currentValue() const {
        int sum = 0;
        for (const Lever& lever : levers) sum += lever.value();
        return sum;
    }

    void pickNewEquation() {
        int old = equationIndex;
        do {
            equationIndex = GetRandomValue(0, (int)equationPool.size() - 1);
        } while ((int)equationPool.size() > 1 && equationIndex == old);
        roomMessage = "Ошибки исчерпаны! Новая задача.";
        messageTimer = 2.0f;
    }

    void performPendingAction() {
        if (player.isMoving || pending == PendingAction::NONE) return;
        if (pending == PendingAction::TOGGLE_LEVER && pendingLever >= 0) {
            levers[pendingLever].toggle();
        } else if (pending == PendingAction::CHECK_ANSWER) {
            if (currentValue() == equationPool[equationIndex].second) {
                doorOpen = true;
                roomMessage = "Верно! Дверь открыта.";
                messageTimer = 2.0f;
            } else {
                ++errors;
                failTimer = 0.65f;
                if (errors >= 4) {
                    errors = 0;
                    for (Lever& lever : levers) lever.state = false;
                    pickNewEquation();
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
        equationIndex = GetRandomValue(0, (int)equationPool.size() - 1);
    }

    bool isCompleted() const override { return completed; }

    void update() override {
        if (completed) return;
        player.update();
        if (failTimer > 0) failTimer -= GetFrameTime();
        if (messageTimer > 0) messageTimer -= GetFrameTime();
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

    void draw() const override {
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {213, 205, 190, 255});
        DrawRectangleLinesEx({CELL_SIZE, CELL_SIZE, CELL_SIZE * 23.0f, CELL_SIZE * 23.0f}, 3, DARK);
        DrawRectangle(30, 540, 30, 60, DARKGRAY);
        DrawCenteredTextRU(data.title, SCREEN_WIDTH / 2.0f, 45, 27, DARK);
        DrawRectangle(150, 100, 450, 75, PANEL);
        DrawRectangleLines(150, 100, 450, 75, DARK);
        DrawCenteredTextRU(equationPool[equationIndex].first, SCREEN_WIDTH / 2.0f, 119, 32, DARK);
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
        if (messageTimer > 0) {
            DrawCenteredTextRU(roomMessage, 330, 677, 15, GREEN_ROOM);
        } else {
            DrawCenteredTextRU(doorOpen ? "Дверь открыта! Нажмите на выход." : "Нажимайте на рычаги, затем проверьте ответ.",
                330, 677, 15, DARK);
        }
    }
};

// ТРИ ВАРИАНТА БОЕВЫХ КОМНАТ
struct EnemyData {                  //КЛАСС может быть 9 структура данных считаем иль не ?
    string name;
    int hp;
    int minDamage;
    int maxDamage;
    Color color;
    string description;
    bool isUnique = false;
    string specialHint;
};

const vector<EnemyData> enemyVariants = {
    {"ЛЕСНОЙ СЛИЗЕНЬ", 42, 4, 8, {68, 145, 83, 255}, "Медленный, но упрямый противник.", false, ""},
    {"КАМЕННЫЙ СТРАЖ", 58, 5, 10, {112, 119, 132, 255}, "Крепкий страж древних руин.", false, ""},
    {"ПОДОЗРИТЕЛЬНЫЙ КОТ", 85, 6, 10, {150, 120, 85, 255}, "Он знает что-то, чего не знаете вы.", true, "Особая способность: корм позволяет пройти бой."},
    {"СКЕЛЕТ-БИТ", 48, 5, 9, {185, 185, 175, 255}, "Скелет из старых двоичных костей.", false, ""},
    {"ЛЕТУЧАЯ МЫШЬ XOR", 38, 4, 9, {100, 80, 145, 255}, "Путает значения битов.", false, ""},
    {"ПАУК НУЛЕВОГО ДНЯ", 52, 5, 9, {80, 75, 65, 255}, "Плетёт паутину из потерянных нулей.", false, ""},
    {"ПРИЗРАК РЕГИСТРА", 62, 5, 11, {145, 155, 190, 255}, "Застрял между двумя состояниями.", false, ""},
    {"ГОЛЕМ 1111", 72, 6, 11, {110, 125, 115, 255}, "Голем из четырёх единиц.", false, ""},
    {"ФИНАЛЬНЫЙ ХРАНИТЕЛЬ", 125, 7, 12, {105, 75, 125, 255}, "Последний страж, охраняющий выход.", false, ""}
};

class FightRoom : public Room {                 //КЛАСС 6 УРОВЕНЬ НАСЛЕДОВАНИЯ 2
private:
    EnemyData enemy;
    int playerHP = 100;
    const int maxPlayerHP = 100;
    int enemyHP;
    bool completed = false;
    bool defeated = false;
    bool defending = false;
    bool specialVictory = false;
    string message = "Противник появился!";
    Rectangle attackButton = {105, 625, 190, 65};
    Rectangle defendButton = {325, 625, 190, 65};
    int turnCount = 0;
    int attackCount = 0;
    int defendCharges = 0;
    bool medallionActive = false;
    bool crystalActive = false;
    bool runeBonus = false;
    bool accumulatorBonus = false;
    bool sealActive = false;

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
        ++turnCount;
        if (enemy.isUnique && turnCount % 3 == 0) {
            message = enemy.name + " просто смотрит на вас... (способность-заглушка)";
            return;
        }
        int damage = GetRandomValue(enemy.minDamage, enemy.maxDamage);
        if (sealActive) {
            damage = 0;
            sealActive = false;
            message = "Печать старшего бита поглотила удар!";
        }
        if (defendCharges > 0) {
            damage = (damage + 1) / 2;
            --defendCharges;
            if (defendCharges <= 0) defending = false;
        }
        playerHP = max(0, playerHP - damage);
        if (damage > 0) message = enemy.name + " наносит " + to_string(damage) + " урона!";
        if (playerHP <= 0) {
            defeated = true;
            message = "Вы проиграли. Нажмите R, чтобы повторить бой.";
        }
    }

    void attack() {
        if (completed || defeated || inventoryOpen) return;
        ++attackCount;
        int damage = GetRandomValue(15, 22);
        bool medallionBonus = medallionActive && attackCount % 2 == 0;
        if (medallionBonus) damage += 4;
        if (runeBonus) { damage += 8; runeBonus = false; }
        if (accumulatorBonus) { damage += 5; accumulatorBonus = false; }
        enemyHP = max(0, enemyHP - damage);
        message = "Вы нанесли " + to_string(damage) + " урона!";
        if (medallionBonus) message += " (медальон +4)";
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
        defendCharges = crystalActive ? 2 : 1;
        message = crystalActive ? "Вы приготовились к защите. (кристалл: 2 удара)" : "Вы приготовились к защите.";
        enemyTurn();
    }

    void restart() {
        playerHP = maxPlayerHP;
        enemyHP = enemy.hp;
        completed = false;
        defeated = false;
        defending = false;
        specialVictory = false;
        runeBonus = false;
        accumulatorBonus = false;
        sealActive = false;
        turnCount = 0;
        attackCount = 0;
        defendCharges = 0;
        message = "Противник появился!";
    }

    bool inventoryOpen = false;

public:
    explicit FightRoom(int variant) : enemy(enemyVariants[variant % (int)enemyVariants.size()]), enemyHP(enemy.hp) {}
    bool isCompleted() const override { return completed; }
    bool isDefeated() const override { return defeated; }
    bool isSpecialVictory() const { return specialVictory; }
    void setInventoryOpen(bool value) { inventoryOpen = value; }
    void setMedallion(bool v) { medallionActive = v; }
    void setCrystal(bool v) { crystalActive = v; }

    bool useItem(const string& name) {
        if (completed || defeated) return false;
        if (name == "Медальон единицы") {
            medallionActive = true;
            message = "Медальон активирован: каждая вторая атака +4 урона.";
            return true;
        }
        if (name == "Синий двоичный кристалл") {
            crystalActive = true;
            message = "Кристалл активирован: защита держится два удара.";
            return true;
        }
        if (name == "Корм для кота") {
            if (enemy.isUnique) {
                specialVictory = true;
                completed = true;
                message = "Вы достали корм. Кот перестал подозревать... и теперь идёт с вами!";
                return true;
            }
            message = "Здесь нет кота, которому можно дать корм.";
            return false;
        }
        if (name == "Амулет нулевого бита") {
            playerHP = min(maxPlayerHP, playerHP + 30);
            message = "Амулет восстановил 30 здоровья.";
            return true;
        }
        if (name == "Руна восьмёрки") {
            runeBonus = true;
            message = "Руна активирована: следующая атака получит +8 урона.";
            return true;
        }
        if (name == "Бинарный накопитель") {
            accumulatorBonus = true;
            message = "Накопитель активирован: следующая атака получит +5 урона.";
            return true;
        }
        if (name == "Печать старшего бита") {
            sealActive = true;
            message = "Печать активирована: следующий удар врага будет отменён.";
            return true;
        }
        return false;
    }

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

    void drawEnemy() const {
        float ex = 535.0f;
        float ey = 330.0f;

        if (enemy.isUnique) {
            // КОТ пока я попросил иишку нарисовать его фигурами потом сделаем картинками как и других
            DrawEllipse(ex, ey + 10, 62, 52, enemy.color);
            DrawCircle(ex, ey - 35, 42, enemy.color);
            DrawTriangle({ex-35, ey-58}, {ex-20, ey-95}, {ex-7, ey-62}, enemy.color);
            DrawTriangle({ex+35, ey-58}, {ex+20, ey-95}, {ex+7, ey-62}, enemy.color);
            DrawTriangle({ex-29, ey-64}, {ex-20, ey-86}, {ex-11, ey-66}, PINK);
            DrawTriangle({ex+29, ey-64}, {ex+20, ey-86}, {ex+11, ey-66}, PINK);
            DrawRectangle(ex-27, ey-42, 16, 6, WHITE);
            DrawRectangle(ex+11, ey-42, 16, 6, WHITE);
            DrawCircle(ex-19, ey-39, 3, BLACK);
            DrawCircle(ex+19, ey-39, 3, BLACK);
            DrawTriangle({ex-4, ey-25}, {ex+4, ey-25}, {ex, ey-18}, PINK);
            DrawLine(ex-30, ey-22, ex-60, ey-28, DARK);
            DrawLine(ex-30, ey-16, ex-60, ey-12, DARK);
            DrawLine(ex+30, ey-22, ex+60, ey-28, DARK);
            DrawLine(ex+30, ey-16, ex+60, ey-12, DARK);
            DrawLine(ex+60, ey+30, ex+105, ey-10, enemy.color);
            DrawCircle(ex+105, ey-10, 7, enemy.color);
            return;
        }

        // ВРАГИ размер 
        const float TARGET_HEIGHT = 110.0f;

        // ЛЕСНОЙ СЛИЗЕНЬ кароч я тестил гифки с ними там чутка нужно команды новые я их потом подредачу потому что по другому не как
        if (enemy.name == "ЛЕСНОЙ СЛИЗЕНЬ" && texSlime.id != 0) {
            float scale = TARGET_HEIGHT / texSlime.height;
            float w = texSlime.width * scale;
            float h = TARGET_HEIGHT;
            DrawTexturePro(texSlime,
                {0, 0, (float)texSlime.width, (float)texSlime.height},
                {ex - w/2, ey - h/2, w, h},
                {0, 0}, 0.0f, WHITE);
            return;
        }

        // КАМЕННЫЙ СТРАЖ картинка
        if (enemy.name == "КАМЕННЫЙ СТРАЖ" && texStoneGuard.id != 0) {
            float scale = TARGET_HEIGHT / texStoneGuard.height;
            float w = texStoneGuard.width * scale;
            float h = TARGET_HEIGHT;
            DrawTexturePro(texStoneGuard,
                {0, 0, (float)texStoneGuard.width, (float)texStoneGuard.height},
                {ex - w/2, ey - h/2, w, h},
                {0, 0}, 0.0f, WHITE);
            return;
        }

        // Временная заглушка для новых врагов: позже здесь будут спрайты.
        DrawCircle((int)ex, (int)ey, 12, BLACK);
    }

    void draw() const override {
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {222, 222, 205, 255});
        DrawRectangle(25, 55, 700, 535, {207, 220, 190, 255});
        DrawRectangleLinesEx({25, 55, 700, 535}, 3, DARK);
        DrawCenteredTextRU("БОЕВАЯ КОМНАТА", SCREEN_WIDTH / 2.0f, 18, 27, DARK);
        DrawRectangle(390, 105, 300, 105, PANEL);
        DrawRectangleLines(390, 105, 300, 105, DARK);
        DrawTextRU(enemy.name, 410, 120, 21, DARK);
        drawHealthBar(410, 158, enemyHP, enemy.hp, 255);
        DrawTextRU(enemy.description, 410, 185, 14, DARKGRAY);
        if (enemy.isUnique) {
            DrawTextRU(enemy.specialHint, 410, 200, 12, RED);
        }
        drawEnemy();
        DrawRectangle(55, 390, 300, 130, PANEL);
        DrawRectangleLines(55, 390, 300, 130, DARK);
        DrawTextRU("ИГРОК", 78, 405, 23, DARK);
        drawHealthBar(78, 448, playerHP, maxPlayerHP, 250);
        DrawTextRU("Здоровье героя", 78, 480, 16, DARKGRAY);
        float fx = 78;
        if (medallionActive) {
            DrawRectangleRounded({fx, 508, 130, 24}, 0.3f, 6, {180, 160, 90, 255});
            DrawCenteredTextRU("МЕДАЛЬОН", fx + 65, 512, 13, WHITE);
            fx += 140;
        }
        if (crystalActive) {
            DrawRectangleRounded({fx, 508, 120, 24}, 0.3f, 6, {85, 125, 180, 255});
            DrawCenteredTextRU("КРИСТАЛЛ", fx + 60, 512, 13, WHITE);
        }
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
            DrawCenteredTextRU(defeated ? "ПОРАЖЕНИЕ!" : (specialVictory ? "КОТ С ВАМИ!" : "ПОБЕДА!"),
                375, 270, 42, defeated ? RED : GREEN_ROOM);
            DrawCenteredTextRU(defeated ? "Нажмите R, чтобы начать заново" : "Комната пройдена",
                375, 330, 21, DARK);
        }
    }
};

// КАРТА ЗАБЕГА С ПРОЦЕДУРНОЙ ГЕНЕРАЦИЕЙ


// третий уровень наследования: 1Room  2FightRoom  3BossFightRoom
class BossFightRoom : public FightRoom {                                //КЛАСС 8, УРОВЕНЬ НАСЛЕДОВАНИЯ 3
public:
    explicit BossFightRoom(int variant) : FightRoom(variant) {}
};
enum class NodeType { START, FIGHT, PUZZLE, BOSS };

struct MapNode {                                                         //КЛАСС может быть 10 тоже структура данных
    int id = -1;
    Vector2 position = {0, 0};
    NodeType type = NodeType::FIGHT;
    int variant = 0;
    vector<int> next;
    bool completed = false;
};

class GameMap {                                              //КЛАСС 7
private:
    vector<MapNode> nodes;
    vector<vector<int>> layers;

    int currentNode = 0;
    int selectedNode = -1;
    int hoverNode = -1;
    int bossNode = -1;
    float nodeScale = 1.0f;

    // создаем вершину и добавлет ее в нужный слой
    int createNode(NodeType type, int variant, int layer) {
        int id = (int)nodes.size();

        MapNode node;
        node.id = id;
        node.type = type;
        node.variant = variant;
        node.completed = (type == NodeType::START);
        nodes.push_back(node);

        layers[layer].push_back(id);
        return id;
    }

    // добовляем ребро не повторяя одну и ту же связб
    void connect(int from, int to) {
        if (from < 0 || to < 0 ||
            from >= (int)nodes.size() || to >= (int)nodes.size()) {
            return;
        }

        vector<int>& next = nodes[from].next;
        if (find(next.begin(), next.end(), to) == next.end()) {
            next.push_back(to);
        }
    }

    NodeType randomRoomType() const {
        return GetRandomValue(0, 1) == 0 ? NodeType::PUZZLE : NodeType::FIGHT;
    }

    int randomVariant(NodeType type) const {
        if (type == NodeType::PUZZLE)
            return GetRandomValue(1, (int)puzzleVariants.size() - 1);
        const int ordinaryEnemies[] = {0, 1, 3, 4, 5, 6, 7};
        return ordinaryEnemies[GetRandomValue(0, 6)];
    }

    void generateConnections() {
        // кароч каждый слой со следущем сначала хотябы один выход из каждой вершины текущего слоя
        // затем хотя бы один вход в каждую вершину след слоя
        for (int layer = 0; layer < (int)layers.size() - 1; ++layer) {
            const vector<int>& current = layers[layer];
            const vector<int>& next = layers[layer + 1];

            for (int from : current) {
                int to = next[GetRandomValue(0, (int)next.size() - 1)];
                connect(from, to);
            }

            for (int to : next) {
                int from = current[GetRandomValue(0, (int)current.size() - 1)];
                connect(from, to);
            }

            // дополнительные случайное ребро для развилок и схождений
            // и ограничение (в 3 пути)что бы она в кашу не превратилась
            for (int from : current) {
                for (int to : next) {
                    if ((int)nodes[from].next.size() < 3 &&
                        GetRandomValue(1, 100) <= 20) {
                        connect(from, to);
                    }
                }
            }
        }
    }

    void calculatePositions() {
        // каждый слой занимает горизонталь  поэтому они не наложатся друг на друга
        const float top = 125.0f;
        const float bottom = 650.0f;
        const float left = 105.0f;
        const float right = 645.0f;

        constexpr float maxVisualRadius = 45.0f; 
        constexpr float minVerticalGap = 12.0f;

        const int layerCount = (int)layers.size();
        const float verticalSpacing = layerCount > 1
            ? (bottom - top) / (float)(layerCount - 1)
            : bottom - top;

        nodeScale = min(1.0f,
            max(0.25f, (verticalSpacing - minVerticalGap) / (2.0f * maxVisualRadius)));

        for (int layer = 0; layer < layerCount; ++layer) {
            const vector<int>& layerNodes = layers[layer];

            const float y = layerCount == 1
                ? (top + bottom) / 2.0f
                : top + verticalSpacing * layer;

            const int count = (int)layerNodes.size();
            for (int i = 0; i < count; ++i) {
                // комнаты одного уровня распределяются равномерно по ширине
                const float x = count == 1
                    ? SCREEN_WIDTH / 2.0f
                    : left + (right - left) * i / (float)(count - 1);

                nodes[layerNodes[i]].position = {x, y};
            }
        }
    }

    void generate(int layerCount = 5) {
        nodes.clear();
        layers.clear();
        currentNode = 0;
        selectedNode = -1;
        hoverNode = -1;
        bossNode = -1;

        // минимум два слоя начальный узел и босс.
        if (layerCount < 2) layerCount = 2;

        layers.resize(layerCount);

        //начальная задачка запущена до открытия карты поэтому она стартовая вершина
        createNode(NodeType::START, 0, 0);

        // две вершины на слой задачка и бой
        // после первой задачка всегда корм, а на 2 слое кот есть, так что можно закончить так быстро
        for (int layer = 1; layer < layerCount - 1; ++layer) {
            if (layer == 1) {
                createNode(NodeType::PUZZLE, 2, layer);
                createNode(NodeType::FIGHT, randomVariant(NodeType::FIGHT), layer);
            } else if (layer == 2) {
                createNode(NodeType::FIGHT, 2, layer);
                createNode(NodeType::PUZZLE, 1, layer);
            } else {
                createNode(NodeType::PUZZLE, randomVariant(NodeType::PUZZLE), layer);
                createNode(NodeType::FIGHT, randomVariant(NodeType::FIGHT), layer);
            }
        }

        bossNode = createNode(NodeType::BOSS, (int)enemyVariants.size() - 1, layerCount - 1);

        generateConnections();
        calculatePositions();
    }

public:
    GameMap() {
        generate(5);
    }

    int getCurrentNode() const { return currentNode; }

    int getCurrentVariant() const {
        if (currentNode < 0 || currentNode >= (int)nodes.size()) return 0;
        return nodes[currentNode].variant;
    }

    int getSelectedNode() const { return selectedNode; }

    bool isAvailable(int id) const {
        if (id < 0 || id >= (int)nodes.size()) return false;

        const vector<int>& next = nodes[currentNode].next;
        return find(next.begin(), next.end(), id) != next.end()
            && !nodes[id].completed;
    }

    bool isFinalNode(int id) const {
        return id >= 0 && id < (int)nodes.size()
            && nodes[id].type == NodeType::BOSS;
    }

    void update() {
        Vector2 mouse = GetMousePosition();
        hoverNode = -1;

        for (const MapNode& node : nodes) {
            if (!isAvailable(node.id)) continue;

            float hitSize = 88.0f * nodeScale;
            Rectangle hit = {
                node.position.x - hitSize / 2.0f,
                node.position.y - hitSize / 2.0f,
                hitSize,
                hitSize
            };

            if (PointInRect(mouse, hit)) {
                hoverNode = node.id;
                break;
            }
        }

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hoverNode >= 0) {
            selectedNode = hoverNode;
        }
    }

    bool hasSelection() const { return selectedNode >= 0; }

    NodeType selectedType() const {
        return nodes[selectedNode].type;
    }

    int selectedVariant() const {
        return nodes[selectedNode].variant;
    }

    void enterSelected() {
        if (selectedNode < 0 || !isAvailable(selectedNode)) return;

        currentNode = selectedNode;
        selectedNode = -1;
    }

    void completeCurrent() {
        if (currentNode >= 0 && currentNode < (int)nodes.size()) {
            nodes[currentNode].completed = true;
        }
    }

    bool runFinished() const {
        return currentNode == bossNode
            && bossNode >= 0
            && nodes[bossNode].completed;
    }

    void cancelSelection() {
        selectedNode = -1;
    }

    void draw() const {
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {225, 219, 205, 255});
        DrawCenteredTextRU("КАРТА ПУТЕШЕСТВИЯ", SCREEN_WIDTH / 2.0f, 18, 31, DARK);
        DrawCenteredTextRU("Выберите одну из доступных соседних комнат",
            SCREEN_WIDTH / 2.0f, 58, 17, DARKGRAY);

        //сначала ребра что бы вершины были поверх
        for (const MapNode& node : nodes) {
            for (int nextId : node.next) {
                const MapNode& next = nodes[nextId];
                DrawLineEx(node.position, next.position, 6,
                    {130, 123, 111, 255});
            }
        }

        for (const MapNode& node : nodes) {
            bool available = isAvailable(node.id);
            bool current = node.id == currentNode;
            bool hovered = node.id == hoverNode;

            Color color = {150, 145, 135, 255};

            if (node.type == NodeType::START) color = {105, 130, 155, 255};
            else if (node.type == NodeType::FIGHT) color = RED_ROOM;
            else if (node.type == NodeType::PUZZLE) color = BLUE_ROOM;
            else if (node.type == NodeType::BOSS) color = {115, 65, 125, 255};

            if (node.completed) color = GREEN_ROOM;
            if (available) color = YELLOW;

            float radius = (current ? 38.0f : (hovered ? 36.0f : 31.0f)) * nodeScale;

            DrawCircleV(node.position, (radius + 5.0f * nodeScale), DARK);
            DrawCircleV(node.position, radius, color);

            if (available) {
                DrawCircleLines((int)node.position.x, (int)node.position.y,
                    radius + 9.0f * nodeScale, ORANGE);
                DrawCircleLines((int)node.position.x, (int)node.position.y,
                    radius + 14.0f * nodeScale, {255, 160, 0, 130});
            }

            if (hovered) {
                DrawCircleLines((int)node.position.x, (int)node.position.y,
                    radius + 5.0f * nodeScale, WHITE);
            }

            string label = "?";
            if (node.type == NodeType::START) label = "СТАРТ";
            else if (node.type == NodeType::FIGHT) label = "БОЙ";
            else if (node.type == NodeType::PUZZLE) label = "ЗАДАЧА";
            else if (node.type == NodeType::BOSS) label = "БОСС";

            DrawCenteredTextRU(label, node.position.x,
                node.position.y - 9, 15,
                (available || node.completed || current) ? DARK : WHITE);

            if (node.completed) {
                DrawCenteredTextRU("✓", node.position.x,
                    node.position.y + 12, 16, WHITE);
            }
        }

        DrawRectangleRounded({40, 692, 430, 42}, 0.12f, 8, PANEL);
        DrawRectangleRoundedLines({40, 692, 430, 42}, 0.12f, 8, DARK);
        DrawCenteredTextRU("Пройденные — зелёные. Доступные — жёлтые.",
            255, 704, 15, DARK);
    }
};

// ГЛАВНЫЙ ИГРОВОЙ ЦИКЛ
enum class ScreenState { MENU, PUZZLE, MAP, FIGHT, VICTORY, CAT_FRIEND };

int main() {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Задачки и Драчки");
    SetTargetFPS(60);
    russianFont = LoadRussianFont("HomeVideo-Regular.otf", 32);

    // ЗАГРУЗКА ТЕКСТУР
    texLeverBase = LoadTexture("kartinki/richag.png");
    texLeverOff = LoadTexture("kartinki/richag1.png");
    texLeverOn = LoadTexture("kartinki/richag2.png");
    slimeAnimation = LoadImageAnim("kartinki/slime.gif", &slimeFrameCount);
    if (slimeAnimation.data == nullptr) {
        slimeFrameCount = 0;
        slimeAnimation = LoadImageAnim("slime.gif", &slimeFrameCount);
    }
    if (slimeAnimation.data != nullptr && slimeFrameCount > 0) {
        texSlime = LoadTextureFromImage(slimeAnimation);
    } else {
        texSlime = LoadTexture("kartinki/slime1.gif");
    }
    texStoneGuard = LoadTexture("kartinki/stoneguard.png");

    if (russianFont.texture.id == 0) {
        TraceLog(LOG_WARNING, "Не удалось загрузить шрифт Проверьте расположение файла.");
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
    Rectangle mapInventoryButton = {490, 692, 220, 42};
    inventory.setButton(mapInventoryButton);

    bool medallionUsed = false;
    bool crystalUsed = false;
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

    auto resetRun = [&]() {
        currentRoom.reset();
        gameMap = GameMap();
        inventory = Inventory();
        inventory.setButton(mapInventoryButton);
        medallionUsed = false;
        crystalUsed = false;
        initialPuzzleRewardGiven = false;
    };

    auto createSelectedMapRoom = [&]() {
        if (!gameMap.hasSelection()) return;
        NodeType type = gameMap.selectedType();
        int variant = gameMap.selectedVariant();
        gameMap.enterSelected();
        currentMapPuzzleRewardGiven = false;
        if (type == NodeType::FIGHT || type == NodeType::BOSS) {
            unique_ptr<FightRoom> fight;
            if (type == NodeType::BOSS) fight = make_unique<BossFightRoom>(variant);
            else fight = make_unique<FightRoom>(variant);
            fight->setMedallion(medallionUsed);
            fight->setCrystal(crystalUsed);
            currentRoom = move(fight);
            inventory.setButton({535, 625, 190, 65});
            screen = ScreenState::FIGHT;
        } else if (type == NodeType::PUZZLE) {
            currentRoom = make_unique<PuzzleRoom>(variant);
            screen = ScreenState::PUZZLE;
        }
    };

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        if (slimeAnimation.data != nullptr && slimeFrameCount > 1 && texSlime.id != 0) {
            slimeFrameTimer += dt;
            if (slimeFrameTimer >= SLIME_FRAME_DURATION) {
                slimeFrameTimer = 0.0f;
                slimeCurrentFrame = (slimeCurrentFrame + 1) % slimeFrameCount;
                unsigned char* pixels = (unsigned char*)slimeAnimation.data
                    + (size_t)slimeCurrentFrame * slimeAnimation.width * slimeAnimation.height * 4;
                UpdateTexture(texSlime, pixels);
            }
        }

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
                        screen = ScreenState::PUZZLE;
                    } else if (PointInRect(mouse, exitButton)) {
                        break;
                    }
                }
            } else if (screen == ScreenState::PUZZLE) {
                inventory.update();
                if (!inventory.isOpen()) currentRoom->update();
                if (currentRoom->isCompleted()) {
                    if (!initialPuzzleRewardGiven && !currentMapPuzzleRewardGiven) {
                        inventory.addItem(puzzleVariants[0].rewardName, puzzleVariants[0].rewardDescription);
                        initialPuzzleRewardGiven = true;
                    } else if (!currentMapPuzzleRewardGiven) {
                        int completedPuzzleVariant = gameMap.getCurrentVariant();
                        if (completedPuzzleVariant < 1 ||
                            completedPuzzleVariant >= (int)puzzleVariants.size()) {
                            completedPuzzleVariant = 1;
                        }
                        inventory.addItem(puzzleVariants[completedPuzzleVariant].rewardName,
                            puzzleVariants[completedPuzzleVariant].rewardDescription);
                        currentMapPuzzleRewardGiven = true;
                    }
                    if (initialPuzzleRewardGiven && screen == ScreenState::PUZZLE && gameMap.getCurrentNode() == 0 && !gameMap.runFinished()) {
                        inventory.setButton(mapInventoryButton);
                        beginTransition(ScreenState::MAP);
                    } else {
                        gameMap.completeCurrent();
                        if (gameMap.runFinished()) beginTransition(ScreenState::VICTORY);
                        else {
                            inventory.setButton(mapInventoryButton);
                            beginTransition(ScreenState::MAP);
                        }
                    }
                }
            } else if (screen == ScreenState::MAP) {
                inventory.update();
                if (!inventory.isOpen()) {
                    gameMap.update();
                    if (gameMap.hasSelection()) {
                        createSelectedMapRoom();
                    }
                }
            } else if (screen == ScreenState::FIGHT) {
                inventory.update();
                FightRoom* fight = dynamic_cast<FightRoom*>(currentRoom.get());
                if (fight) fight->setInventoryOpen(inventory.isOpen());
                int usedIdx = inventory.takeUsedItem();
                if (fight && usedIdx >= 0 && usedIdx < inventory.itemCount()) {
                    if (fight->useItem(inventory.itemName(usedIdx))) {
                        string nm = inventory.itemName(usedIdx);
                        if (nm == "Медальон единицы") medallionUsed = true;
                        if (nm == "Синий двоичный кристалл") crystalUsed = true;
                        inventory.removeAt(usedIdx);
                    }
                }
                if (!inventory.isOpen()) currentRoom->update();
                if (currentRoom->isCompleted()) {
                    if (fight && fight->isSpecialVictory()) {
                        beginTransition(ScreenState::CAT_FRIEND);
                    } else {
                        gameMap.completeCurrent();
                        if (gameMap.runFinished()) beginTransition(ScreenState::VICTORY);
                        else {
                            inventory.setButton(mapInventoryButton);
                            beginTransition(ScreenState::MAP);
                        }
                    }
                }
            } else if (screen == ScreenState::VICTORY) {
                if (IsKeyPressed(KEY_ENTER)) {
                    resetRun();
                    beginTransition(ScreenState::MENU);
                }
            } else if (screen == ScreenState::CAT_FRIEND) {
                if (IsKeyPressed(KEY_ENTER)) {
                    resetRun();
                    beginTransition(ScreenState::MENU);
                }
            }
        }

        BeginDrawing();
        ClearBackground(BACKGROUND);

        if (screen == ScreenState::MENU) {
            DrawRectangleGradientV(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {75, 78, 105, 255}, {35, 38, 55, 255});
            DrawCenteredTextRU("ЗАДАЧКИ И ДРАЧКИ", SCREEN_WIDTH / 2.0f, 185, 43, WHITE);
            DrawCenteredTextRU("СРАЖАЙСЯ-РЕШИЙ-СОБИРАЙ БИТЫ.", SCREEN_WIDTH / 2.0f, 245, 19, {220, 220, 230, 255});
            DrawRectangleRounded(startButton, 0.16f, 10, GREEN_ROOM);
            DrawRectangleRoundedLines(startButton, 0.16f, 10, WHITE);
            DrawCenteredTextRU("НАЧАТЬ", SCREEN_WIDTH / 2.0f, startButton.y + 20, 28, WHITE);
            DrawRectangleRounded(exitButton, 0.16f, 10, RED_ROOM);
            DrawRectangleRoundedLines(exitButton, 0.16f, 10, WHITE);
            DrawCenteredTextRU("ВЫЙТИ", SCREEN_WIDTH / 2.0f, exitButton.y + 20, 28, WHITE);
        } else if (screen == ScreenState::PUZZLE) {
            if (currentRoom) currentRoom->draw();
            inventory.setButton({540, 662, 175, 52});
            inventory.drawButton();
            inventory.drawOverlay();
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
            DrawCenteredTextRU("ЗАДАЧКИ И ДРАЧКИ ЗАВЕРШЕНО!", SCREEN_WIDTH / 2.0f, 260, 38, WHITE);
            DrawCenteredTextRU("Вы прошли все комнаты этого подземелья.", SCREEN_WIDTH / 2.0f, 330, 22, WHITE);
            DrawCenteredTextRU("Нажмите ENTER, чтобы вернуться в меню", SCREEN_WIDTH / 2.0f, 420, 19, {220, 220, 220, 255});
        } else if (screen == ScreenState::CAT_FRIEND) {
            DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {58, 50, 62, 255});
            DrawCenteredTextRU("КОТ ТЕПЕРЬ С ВАМИ", SCREEN_WIDTH / 2.0f, 240, 40, WHITE);
            DrawCenteredTextRU("Вы отдали подозрительному коту корм.", SCREEN_WIDTH / 2.0f, 310, 22, {225, 220, 210, 255});
            DrawCenteredTextRU("Он больше не подозревает. Он идёт с вами.", SCREEN_WIDTH / 2.0f, 345, 22, {225, 220, 210, 255});
            DrawCircle(375, 490, 45, {150, 120, 85, 255});
            DrawTriangle({340, 465}, {355, 425}, {370, 460}, {150, 120, 85, 255});
            DrawTriangle({410, 465}, {395, 425}, {380, 460}, {150, 120, 85, 255});
            DrawCircle(358, 485, 7, WHITE);
            DrawCircle(392, 485, 7, WHITE);
            DrawCircle(358, 485, 3, BLACK);
            DrawCircle(392, 485, 3, BLACK);
            DrawCenteredTextRU("Нажмите ENTER, чтобы вернуться в меню", SCREEN_WIDTH / 2.0f, 590, 19, {220, 220, 220, 255});
        }

        if (fading) {
            DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {0, 0, 0, (unsigned char)fadeAlpha});
        }

        EndDrawing();
    }

    currentRoom.reset();
    if (russianFont.texture.id != 0) UnloadFont(russianFont);
    // Выгрузка текстур
    UnloadTexture(texLeverBase);
    UnloadTexture(texLeverOff);
    UnloadTexture(texLeverOn);
    UnloadTexture(texSlime);
    if (slimeAnimation.data != nullptr) MemFree(slimeAnimation.data);
    UnloadTexture(texStoneGuard);
    CloseWindow();
    return 0;
}