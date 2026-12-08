#include <iostream>
#include <string>
#define N 4
using namespace std;
#include <random>

class gamer { // игрок
  protected:
  int hp, point, atack, count_heal, lvl, max_point;
  string name;
  public:
  gamer();
  gamer(int _hp, int _point, int _atack, int _c_heal,int _lvl, string _name);
  int attack(); // атака врага +
  int evasion(); // возвращает значение которое будет срезано +
  int heal_g(); // если c_heal==0 вернет 0, иначе количество хилок +
  int alive();
  void get_damage(int dam); // получит урон +
  int lvl_up(int p_enemy); // повышение уровня +
  void write_name(); // Ввод пользователя своего имени 
};
class interact { // взаимодействие
  protected:
  int attempts; // попытки
  bool lever[N];
  public:
  interact(); //
  interact(int _attempts, bool _lev[]); //
  void change_l(int n);//
};
class enemy { // враг 
  int hp, atc, point, i_script; // хп атака опыт индекс 
  string name, script;
  public:
  enemy(int _hp, int _atc, int _point, int _i_script, string _script, string _name);//
  // enemy(const enemy& other); // конструктор копирования +
  void get_damage(int damage);
  int attack(); // атака на гг+
  int super_attack(); // атака на гг+
  int evasion();
  void show_info(); // показать инфу
  int alive();
  char get_script();
};

class room { // комната абстрактный класс
  static int count_r; // общее количество комнат
  string script; // условие что надо сделать
  protected:
  bool complete;
  int num_r; // номер комнаты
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

int gamer::attack() {
  return atack;
}
void gamer::get_damage(int damage) {
  hp -= damage;
}
int gamer::evasion() {
  return atack*0.5;
}
int gamer::lvl_up(int p_enemy) {
  if (p_enemy <=0) return 0;
  point +=p_enemy;
  if (max_point <=point) {
    lvl++;
    point -= max_point;
    max_point *= 10;
  }
  return 1;
}
int gamer::heal_g() {
  if (count_heal == 0) return 0;
  hp += (max_point*0.2);
  count_heal--;
  return count_heal;
}
int gamer::alive() {
  if (hp <=0) return 0;
  return 1;
}

// методы класса room
room::room() {
  script = "";
  num_r = 1;
  complete = false;
  count_r++;
}
room::room(string _script, int _num_r, bool _compl) {
  script = _script;
  num_r = _num_r;
  complete = _compl;
  count_r++;
}
room::~room() {
  count_r--;
}
bool room::get_status() {
  return complete;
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
int enemy::alive() {
  if (hp <=0) return 0;
  return 1;
}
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
    complete = true;
  }
}
int get_ind() {} // какую кнопку нажал
bool fight::fight_b(enemy &en, gamer &gm) {
  int ev_en = 0, ev_gm=0;
  while (en.alive()) {
    while (1) {
      if(get_ind()==1) { // gamer
        en.get_damage(gm.attack()-ev_en);
        ev_en=0;
        break;
      }
      if(get_ind()==2) {
        ev_gm = gm.evasion();
        ev_en=0;
      }
      if(get_ind()== 3) {
        if (gm.heal_g()!=0) {
          ev_en=0;
          break;
        }
        else cout << "хилок нет";
      }
    }
    switch (en.get_script()) { // enemy
    case 'a':
      gm.get_damage(en.attack()-ev_gm);
      ev_gm = 0;
      break;
    case 'e':
      ev_en= en.evasion();
      ev_gm = 0;
      break;
    case 's':
      gm.get_damage(en.super_attack()-ev_gm);
      ev_gm=0;
      break;
    default:
      break;
    }
    if (gm.alive()==0) return 0;
  }
  return 1;
}

