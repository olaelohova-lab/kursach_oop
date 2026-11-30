#include <iostream>
#include <string>
#define N 4
using namespace std;
#include <random>

class gamer { // игрок
  protected:
  int hp, point, atack, def;
  public:
  int attack(int def_en); // атака врага 
  void evasion();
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

class riddle : public room { // задача
  int max_attempts; // попытки
  int ans; //ответ
  string body; // тело функции
  public:
  riddle();//
  riddle();//
  virtual bool check_answer();
  void show_task(); // показать задачу
  void complite();  
  void reset_attempts();
  protected:
  bool massiv[N]; //ответ в двоичном
  void show_task();
};
//
class device : public riddle{ // устройство
  bool castle; // Замок (закрыт или открыт)
  int attempts; // кол-во попыток
  public:
  device();//
  device();//
  void complite();
  bool get_castle(); // получить состояние замка
};