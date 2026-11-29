#include "game.h"
#include "eadkpp.h"

namespace {
constexpr EADK::Color C_BG(0x14202B);
constexpr EADK::Color C_FLOOR(0x28543F);
constexpr EADK::Color C_WALL(0x604C3A);
constexpr EADK::Color C_WALL_EDGE(0xA17A4D);
constexpr EADK::Color C_PLAYER(0x36B8FF);
constexpr EADK::Color C_PLAYER_DARK(0x176A9A);
constexpr EADK::Color C_BOT(0xF04B58);
constexpr EADK::Color C_BOT_DARK(0x8E2635);
constexpr EADK::Color C_WHITE(0xFFFFFF);
constexpr EADK::Color C_YELLOW(0xFFD34E);
constexpr EADK::Color C_GREEN(0x65E572);
constexpr EADK::Color C_BLACK(0x080D12);
constexpr int kW = 320;
constexpr int kH = 240;
constexpr int kMaxShots = 12;
constexpr int kBotCount = 3;

enum Screen { Menu, Match, Pause, Result };
struct Fighter {
  int x, y, hp, maxHp, cooldown, alive;
};
struct Shot {
  int x, y, vx, vy, life, owner, active;
};
Fighter player;
Fighter bots[kBotCount];
Shot shots[kMaxShots];
int aimX = 1, aimY = 0;
int frame = 0;
int score = 0;
Screen screen = Menu;

bool overlap(int ax,int ay,int aw,int ah,int bx,int by,int bw,int bh) {
  return ax < bx+bw && ax+aw > bx && ay < by+bh && ay+ah > by;
}
void rect(int x,int y,int w,int h,EADK::Color c) {
  if (x < 0) { w += x; x = 0; }
  if (y < 0) { h += y; y = 0; }
  if (x+w > kW) w = kW-x;
  if (y+h > kH) h = kH-y;
  if (w > 0 && h > 0) EADK::Display::pushRectUniform(EADK::Rect(x,y,w,h),c);
}
void text(const char *s,int x,int y,EADK::Color fg=C_WHITE,EADK::Color bg=C_BG) {
  EADK::Display::drawString(s,EADK::Point(x,y),false,fg,bg);
}
void drawFighter(const Fighter &f,EADK::Color main,EADK::Color dark) {
  if (!f.alive) return;
  // Original block-art silhouette; later milestones replace this with animated sprites.
  rect(f.x+4,f.y,12,4,dark);
  rect(f.x+1,f.y+4,18,12,main);
  rect(f.x+4,f.y+16,5,4,dark);
  rect(f.x+12,f.y+16,5,4,dark);
  rect(f.x+5,f.y+7,3,3,C_WHITE);
  rect(f.x+12,f.y+7,3,3,C_WHITE);
  rect(f.x+6,f.y+8,1,2,C_BLACK);
  rect(f.x+13,f.y+8,1,2,C_BLACK);
  rect(f.x,f.y-5,20,3,C_BLACK);
  rect(f.x,f.y-5,20*f.hp/f.maxHp,3,C_GREEN);
}
bool hitsWall(int x,int y) {
  // Static test-arena obstacles; expanded collision margins keep fighters out.
  return overlap(x,y,20,20,72,56,28,64) ||
         overlap(x,y,20,20,220,116,28,64) ||
         overlap(x,y,20,20,132,164,56,20);
}
void drawArena() {
  rect(0,0,kW,kH,C_BG);
  rect(8,8,304,224,C_FLOOR);
  // Subtle lane markings.
  for (int x=20;x<310;x+=20) rect(x,18,1,204,EADK::Color(0x32634A));
  // Original obstacles.
  rect(72,56,28,64,C_WALL);
  rect(74,58,24,4,C_WALL_EDGE);
  rect(220,116,28,64,C_WALL);
  rect(222,118,24,4,C_WALL_EDGE);
  rect(132,164,56,20,C_WALL);
  rect(134,166,52,4,C_WALL_EDGE);
}
void resetMatch() {
  player = {150,105,100,100,0,1};
  bots[0] = {35,35,70,70,0,1};
  bots[1] = {265,35,100,100,0,1};
  bots[2] = {265,190,130,130,0,1};
  for (int i=0;i<kMaxShots;i++) shots[i].active=0;
  aimX=1; aimY=0; score=0; frame=0;
}
void fire(int owner,int x,int y,int dx,int dy) {
  for (int i=0;i<kMaxShots;i++) if (!shots[i].active) {
    shots[i] = {x+8,y+8,dx*5,dy*5,24,owner,1};
    return;
  }
}
void drawHud() {
  rect(0,0,320,18,C_BLACK);
  text("ARENA TEST",5,4,C_WHITE,C_BLACK);
  text("OK:tir SHIFT:super BACK:pause",115,4,C_WHITE,C_BLACK);
  text("PV",8,220,C_WHITE,C_BLACK);
  rect(28,222,72,6,C_BLACK);
  rect(28,222,72*player.hp/player.maxHp,6,C_GREEN);
  text("KOs",120,220,C_WHITE,C_BLACK);
  char n[8] = {'0'+(score/100)%10,'0'+(score/10)%10,'0'+score%10,0};
  text(n,150,220,C_YELLOW,C_BLACK);
}
void drawMatch() {
  drawArena();
  for (int i=0;i<kBotCount;i++) drawFighter(bots[i],C_BOT,C_BOT_DARK);
  drawFighter(player,C_PLAYER,C_PLAYER_DARK);
  for (int i=0;i<kMaxShots;i++) if (shots[i].active)
    rect(shots[i].x,shots[i].y,4,4,shots[i].owner ? C_YELLOW : C_WHITE);
  drawHud();
}
void updateShots() {
  for (int i=0;i<kMaxShots;i++) {
    Shot &s=shots[i]; if (!s.active) continue;
    s.x+=s.vx; s.y+=s.vy; s.life--;
    if (s.life<=0 || s.x<8 || s.x>308 || s.y<8 || s.y>228) {s.active=0;continue;}
    if (s.owner==0) {
      for (int b=0;b<kBotCount;b++) if (bots[b].alive && overlap(s.x,s.y,4,4,bots[b].x,bots[b].y,20,20)) {
        bots[b].hp-=20; s.active=0;
        if (bots[b].hp<=0) {bots[b].alive=0;score++;}
        break;
      }
    } else if (player.alive && overlap(s.x,s.y,4,4,player.x,player.y,20,20)) {
      player.hp-=10; s.active=0;
      if (player.hp<0) player.hp=0;
    }
  }
}
void updateMatch(EADK::Keyboard::State k) {
  int dx=0,dy=0;
  if (k.keyDown(EADK::Keyboard::Key::Left)) dx=-2;
  if (k.keyDown(EADK::Keyboard::Key::Right)) dx=2;
  if (k.keyDown(EADK::Keyboard::Key::Up)) dy=-2;
  if (k.keyDown(EADK::Keyboard::Key::Down)) dy=2;
  if (dx || dy) { if (dx) {aimX=dx>0?1:-1;aimY=0;} else {aimY=dy>0?1:-1;aimX=0;} }
  int nx=player.x+dx, ny=player.y+dy;
  if (nx>=10 && nx<=290 && !hitsWall(nx,player.y)) player.x=nx;
  if (ny>=20 && ny<=208 && !hitsWall(player.x,ny)) player.y=ny;
  if (player.cooldown>0) player.cooldown--;
  if (k.keyDown(EADK::Keyboard::Key::OK) && player.cooldown==0) {
    fire(0,player.x,player.y,aimX,aimY); player.cooldown=9;
  }
  if (k.keyDown(EADK::Keyboard::Key::Shift) && player.cooldown==0) {
    fire(0,player.x,player.y,aimX,aimY); fire(0,player.x+aimY*8,player.y-aimX*8,aimX,aimY);
    player.cooldown=18;
  }
  for (int b=0;b<kBotCount;b++) {
    Fighter &f=bots[b]; if (!f.alive) continue;
    if (f.cooldown>0) f.cooldown--;
    int bx=(player.x>f.x)?1:-1, by=(player.y>f.y)?1:-1;
    int tx=f.x+(frame%100<55?bx:0), ty=f.y+(frame%100>=55?by:0);
    if (!hitsWall(tx,f.y) && tx>10 && tx<290) f.x=tx;
    if (!hitsWall(f.x,ty) && ty>20 && ty<208) f.y=ty;
    if (f.cooldown==0 && (frame%24==0)) {
      int sx=(player.x>f.x)?1:-1, sy=0;
      if (player.y-f.y>18) {sy=1;sx=0;} else if (f.y-player.y>18) {sy=-1;sx=0;}
      fire(1,f.x,f.y,sx,sy); f.cooldown=24;
    }
  }
  updateShots();
  int alive=0; for(int i=0;i<kBotCount;i++) if(bots[i].alive) alive++;
  if (player.hp<=0 || alive==0) screen=Result;
  frame++;
}
void drawMenu() {
  rect(0,0,kW,kH,C_BG);
  text("ARENA BRAWL",92,40,C_YELLOW,C_BG);
  text("Prototype de combat - N120",72,72,C_WHITE,C_BG);
  text("Un combattant original contre 3 bots",34,104,C_WHITE,C_BG);
  text("FLECHES : bouger / viser",70,145,C_GREEN,C_BG);
  text("OK : tirer   SHIFT : tir special",49,164,C_GREEN,C_BG);
  text("OK POUR JOUER",105,204,C_YELLOW,C_BG);
}
void drawPause() {
  rect(54,62,212,116,C_BLACK);
  rect(56,64,208,112,C_BG);
  text("PAUSE",137,82,C_YELLOW,C_BG);
  text("OK : reprendre",102,112,C_WHITE,C_BG);
  text("BACK : lobby",108,136,C_WHITE,C_BG);
}
void drawResult() {
  rect(0,0,kW,kH,C_BG);
  text("FIN DE PARTIE",104,62,C_YELLOW,C_BG);
  text("Eliminations :",80,104,C_WHITE,C_BG);
  char n[4]={'0'+(score/100)%10,'0'+(score/10)%10,'0'+score%10,0};
  text(n,190,104,C_GREEN,C_BG);
  text("OK : rejouer",105,160,C_WHITE,C_BG);
  text("BACK : lobby",105,182,C_WHITE,C_BG);
}
}

void arenaGameMain() {
  screen=Menu;
  while (true) {
    EADK::Keyboard::State k=EADK::Keyboard::scan();
    if (screen==Menu) {
      drawMenu();
      if (k.keyDown(EADK::Keyboard::Key::OK)) {resetMatch();screen=Match;}
    } else if (screen==Match) {
      if (k.keyDown(EADK::Keyboard::Key::Back)) screen=Pause;
      else {updateMatch(k);drawMatch();}
    } else if (screen==Pause) {
      drawMatch(); drawPause();
      if (k.keyDown(EADK::Keyboard::Key::OK)) screen=Match;
      if (k.keyDown(EADK::Keyboard::Key::Back)) screen=Menu;
    } else {
      drawResult();
      if (k.keyDown(EADK::Keyboard::Key::OK)) {resetMatch();screen=Match;}
      if (k.keyDown(EADK::Keyboard::Key::Back)) screen=Menu;
    }
    EADK::Timing::msleep(20);
  }
}
