#include <iostream>
#include <string>
#define N 4
using namespace std;
#include <random>

class gamer {
  int hp, point, atack;
  public:
  
};
class room { // комната абстрактный класс
  static int count_r; // общее количество комнат
  string script; // условие что надо сделать
  protected:
  int num_r; // номер комнаты
  bool compl;
  virtual void complite() = 0;
  public:
  room(); //+
  room(string _script, int _num_r, bool _compl); // +
  virtual ~room(); //+
  bool get_status(); //+
  int get_num(); //+
};
class fight : public room { // боевой
  int all_enemy; // общее количество врагов
  enemy* enemies; // массив врагов
  int cur_enemy; // количество побеждённых врагов
  void complite(); // вызываем get_count_e, если 0, true
  public:
  fight(); // +
  fight(string _script, int _num_r, bool _compl, int _all_e, enemy* _enemies);// +
  void add_enemy(enemy e);
  void remove_enemy(int index);
  void show_enemies();
  int get_count_e();
};
class enemy { // враг 
  string name;
  int hp, max_hp, atc, def, point;
  bool alive;
  static int c_enemy; // для подсчета, если хп в ноль значит и общее кол-во уменьшается
  public:
  enemy();//+
  enemy(int _hp, int _max_hp, int _atc,int _def, bool _alive);//+
  ~enemy();//+
  enemy(const enemy& other); // конструктор копирования +
  void take_damage(int damage);
  int attack(); // атака на гг+
  bool is_alive(); // проверка на жизнеспособность +
  void show_info(); // показать инфу
  static int get_count(); // +
};
class action : public fight { // действие
  string name;
  int damage, heal, mana_cost;
  public:
  action();//+
  action(string _name, int _damage, int _heal, int _mana_cost);//+
  void use(enemy& target); // применить действие к врагу
  int get_damage(); // получить урон
  string get_name(); // получить название действия
};

class riddle : public room { // задача
  int attempts, max_attempts; // попытки
  bool solved;
  public:
  riddle();//
  riddle();//
  virtual bool check_answer();
  void show_task(); // показать задачу
  void complite();  
  void reset_attempts();
};

class equat : virtual public riddle { // уравнение
  string body; // тело функции
  int ans; //ответ
  protected:
  bool massiv[N]; //ответ в двоичном
  public:
  equat();//
  equat();//
  void show_task();
  int get_answer();
};

class interact : virtual public riddle { // взаимодействие
  protected:
  bool lever[N];
  public:
  interact();//
  interact();//
  void change_l(int n);//
};

class device : public equat, public interact{ // устройство
  bool castle; // Замок (закрыт или открыт)
  int attempts;
  public:
  device();//
  device();//
  void complite();
  bool get_castle(); // получить состояние замка
};

// методы класса room
room::room() {
  script = "";
  num_r = 1;
  compl = false;
  count_r++;
}
room::room(string _script, int _num_r, bool _compl) {
  script = _script;
  num_r = _num_r;
  compl = _compl;
  count_r++;
}
room::~room() {
  count_r--;
}
bool room::get_status() {
  return compl;
}
int room::get_num() {
  return num_r;
}
// методы класса fight
fight::fight() {
  all_enemy = 1;
}
fight::fight(string _script, int _num_r, bool _compl, int _all_e, enemy* _enemies) : room(_script, _num_r, _compl) {
  all_enemy = _all_e;
  cur_enemy = all_enemy;
  enemies = new enemy[all_enemy];
  for (int i = 0; i<all_enemy; i++) {
    enemies[i] = _enemies[i];
  }
}
void fight::complite() {
  if (get_count_e() == 0) {
    compl = true;
  }
}
// методы класса enemy
enemy::enemy() {
  hp = 10;
  atc = 2;
  def = 12;
  c_enemy +=1;
}
enemy::enemy( int _hp, int _max_hp, int _atc,int _def, bool _alive) {
  hp = _hp;
  atc = _atc;
  def = _def;
  c_enemy++;
}
enemy::~enemy() {
  c_enemy--;
}
enemy::enemy(const enemy& other) {
  name = other.name;
  hp = other.hp;
  atc = other.atc;
  def = other.def;
}
int enemy::get_count() {
  return c_enemy;
}
void enemy::take_damage(int damage) {
  int result = damage - def;
  if (result < 0)
    result = 0;
  hp -= result;
  if (hp <= 0) {
    hp = 0;
    alive = false;
    c_enemy--;
  }
}
int enemy::attack() {
  static random_device rd;
  static mt19937 gen(rd());
  uniform_int_distribution<> dist(atc - 2, atc + 2);
  return dist(gen);
}
bool enemy::is_alive() {
  if (hp <=0) return false;
  return true;
}
void show_info() {} // после посмотра про юнити
// методы класса action
action::action() {
  name = "";
  damage = 0;
  heal = 0;
  mana_cost = 0;
}
action::action(string _name, int _damage, int _heal, int _mana_cost) {
  name = _name;
  damage = _damage;
  heal = _heal;
  mana_cost = _mana_cost;
}
void use(enemy& target) {
  ;
}
int get_damage() {} 
string get_name() {}
// методы класса riddle
riddle::riddle() {}
riddle::riddle() {}
// методы класса equat
equat::equat() {}
equat::equat() {}
// методы класса interact
interact::interact() {
  for (int i = 0; i < N; i++) lever[i] = false;
}
interact::interact() {}
void interact::change_l(int n) {
  if (n>=N && n <0) return;
  lever[n] !=lever[n];
}
// методы класса device
device::device() {
  castle = false;
}
device::device() {}
void device::complite() {
  if (lever[0] == massiv[0] &&lever[1] == massiv[1] && lever[2] == massiv[2] && lever[3] == massiv[3]) {
    castle = true;
    compl = true;
  }
}