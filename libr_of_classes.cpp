#include <iostream>
#include <string>
#define N 4
using namespace std;
#include <random>

class gamer { // игрок
  protected:
  int hp, point, atack, c_heal, lvl;
  string name;
  public:
  gamer();
  gamer(int _hp, int _point, int _atack, int _c_heal,int _lvl, string _name);
  int attack(int def_en); // атака врага 
  int evasion(); // возвращает значение которое будет срезано
  int heal(); // если c_heal==0 вернет 0, иначе 1
  void get_damage(int dam);
  int lvl_up(int p_enemy);
  void write_name();
};
class interact { // взаимодействие
  protected:
  int attempts; // попытки
  bool lever[N];
  public:
  interact(); //
  interact(); //
  void change_l(int n);//
};
class enemy { // враг 
  int hp, atc, point, c_combin;
  string name, script;
  public:
  enemy(int _hp, int _atc, int _point, int _c_combin, string _script, string _name);//
  // enemy(const enemy& other); // конструктор копирования +
  void get_damage(int damage);
  int attack(); // атака на гг+
  int super_attack(); // атака на гг+
  int evasion();
  void show_info(); // показать инфу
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
  bool win; // проиграл или нет
  void complite(); // вызываем get_count_e, если 0, true
  public:
  fight(); // +
  fight(string _script, int _num_r, bool _compl, bool _win);// +
  bool fight_b(enemy &a, gamer &b);
};

class riddle : public room { // задача
  int ans; //ответ
  int max_attempts;
  string body; // тело функции
  protected:
  bool massiv[N]; //ответ в двоичном
  public:
  riddle();//
  riddle();//
  virtual bool check_answer();
  void show_task(); // показать задачу
  void complite();  
};

class device : public riddle, public interact { // устройство
  bool castle; // Замок (закрыт или открыт)
  int attempts; // кол-во попыток
  public:
  device();//
  device();//
  void complite();
  bool get_castle(); // получить состояние замка
  void reset_attempts();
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



// методы класса enemy
enemy::enemy(int _hp, int _atc, int _point, int _c_combin, string _script, string _name) {
  hp = _hp;
  atc = _atc;
  script = _script;
  name = _name;
}
enemy::enemy(const enemy& other) {
  name = other.name;
  hp = other.hp;
  atc = other.atc;
}
void enemy::get_damage(int damage) {
  hp -= damage;
}
int enemy::attack() {
  return atc;
}
void show_info() {} // после посмотра про юнити

void use(enemy& target) {
  ;
}
int get_damage() {} 
string get_name() {}
// методы класса riddle
riddle::riddle() {}
riddle::riddle() {}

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