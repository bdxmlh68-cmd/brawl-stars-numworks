#include "game.h"
#include "eadkpp.h"
#include <stdlib.h>

namespace {
constexpr int W=320,H=240, WORLD=900, BOT_N=8, POLY_N=34, SHOT_N=48;
const EADK::Color BG(0xCDCDCD), GRID(0xBDBDBD), BLUE(0x00AEEF), RED(0xE34B4B), DARK(0x555555), WHITE(0xFFFFFF), YELLOW(0xFFE869), TRI(0xFC7677), PENTA(0x768DFC), GREEN(0x56D66B), PANEL(0x333333), BAR(0x555555);
enum Screen { TITLE, PLAY, PAUSE, DEAD };
enum Class { TANK, TWIN, SNIPER, MACHINE_GUN, DESTROYER };
struct Tank { int x,y,hp,maxHp,level,xp,score,skill[8],points,kind,team,alive,cooldown,respawn,moveDir,regenWait; };
struct Shot {int x,y,vx,vy,damage,life,owner,active,penetration;};
struct Poly {int x,y,hp,maxHp,type,active,spin;};
Tank me, bots[BOT_N];
Shot shots[SHOT_N];
Poly polys[POLY_N];
Screen screen=TITLE;
int selectedMode=0,mode=0,frame=0,kills=0,seconds=0,autoFire=1,autoSpin=0,aimX=1,aimY=0,respawnLevel=1,shiftWasDown=0;
unsigned int rng=0x9E3779B9u;
int rnd(int n){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return n>0?(int)(rng%(unsigned)n):0;}
int clampi(int v,int a,int b){return v<a?a:(v>b?b:v);}
void rect(int x,int y,int w,int h,EADK::Color c){if(x<0){w+=x;x=0;}if(y<0){h+=y;y=0;}if(x+w>W)w=W-x;if(y+h>H)h=H-y;if(w>0&&h>0)EADK::Display::pushRectUniform(EADK::Rect(x,y,w,h),c);}
void txt(const char*s,int x,int y,EADK::Color c=WHITE,EADK::Color b=PANEL){EADK::Display::drawString(s,EADK::Point(x,y),false,c,b);}
void bar(int x,int y,int w,int h,int v,int m,EADK::Color c){rect(x,y,w,h,DARK);if(m>0&&v>0)rect(x+1,y+1,(w-2)*clampi(v,0,m)/m,h-2,c);}
int absI(int v){return v<0?-v:v;}
int dist2(int x,int y,int a,int b){int dx=x-a,dy=y-b;return dx*dx+dy*dy;}
int xpNeed(int level){return 35+level*level*3;}
void spawnPoly(int i){Poly&p=polys[i];p.type=(i%11==0)?2:((i%4==0)?1:0);p.x=30+rnd(WORLD-60);p.y=30+rnd(WORLD-60);p.maxHp=p.hp=(p.type==2?100:(p.type==1?34:12));p.active=1;p.spin=rnd(360);}
void spawnBot(int i){Tank&t=bots[i];t.x=40+rnd(WORLD-80);t.y=40+rnd(WORLD-80);t.maxHp=70+(i%4)*15;t.hp=t.maxHp;t.level=1+i%5;t.kind=(i%5==0)?SNIPER:TANK;t.team=1;t.alive=1;t.cooldown=15+rnd(40);t.respawn=0;t.regenWait=0;for(int s=0;s<8;s++)t.skill[s]=0;}
void resetGame(){me={WORLD/2,WORLD/2,100,100,1,0,0,{0,0,0,0,0,0,0,0},0,TANK,0,1,0,0,0,0};for(int i=0;i<8;i++)spawnBot(i);for(int i=0;i<POLY_N;i++)spawnPoly(i);for(int i=0;i<SHOT_N;i++)shots[i].active=0;kills=0;frame=0;seconds=0;aimX=1;aimY=0;screen=PLAY;}
int stat(int i){return me.skill[i];}
int maxHealth(){return 100+stat(1)*18;}
int shotDamage(){return 9+stat(5)*4;}
int shotSpeed(){return 5+stat(3);}
int reloadFrames(){int v=13-stat(6);return v<3?3:v;}
int moveSpeed(){return 2+stat(7)/2;}
void fire(int owner,int x,int y,int dx,int dy,int dmg){for(int i=0;i<SHOT_N;i++)if(!shots[i].active){int sp=owner==0?shotSpeed():4;shots[i]={x+7,y+7,dx*sp,dy*sp,dmg,48,owner,1,1+stat(4)};return;}}
void addXP(int n){me.xp+=n;me.score+=n;while(me.level<45&&me.xp>=xpNeed(me.level)){me.xp-=xpNeed(me.level);me.level++;if(me.level<=28||me.level%3==0)me.points++;if(me.level==15||me.level==30||me.level==45){/* class selection is a separate next milestone */}}}
void drawTank(int x,int y,bool player,int kind,int hp,int mh){EADK::Color body=player?BLUE:RED;rect(x-9,y-9,18,18,DARK);rect(x-7,y-7,14,14,body);if(kind==TWIN){rect(x-7,y-3,13,6,DARK);rect(x-7,y-2,14,4,EADK::Color(0x999999));rect(x-5,y-6,5,12,DARK);}else if(kind==SNIPER){rect(x-2,y-13,5,15,DARK);rect(x-1,y-14,3,14,EADK::Color(0xAAAAAA));}else if(kind==MACHINE_GUN){rect(x-3,y-12,7,13,DARK);rect(x-2,y-12,5,12,EADK::Color(0xAAAAAA));}else{rect(x-3,y-13,7,15,DARK);rect(x-2,y-14,5,14,EADK::Color(0xAAAAAA));}if(hp<mh)bar(x-9,y-15,18,3,hp,mh,GREEN);}
void drawPoly(const Poly&p,int sx,int sy){if(!p.active)return;EADK::Color c=p.type==0?YELLOW:(p.type==1?TRI:PENTA);int x=p.x-sx,y=p.y-sy;if(x<-20||x>340||y<-20||y>260)return;if(p.type==0){rect(x-6,y-6,12,12,DARK);rect(x-5,y-5,10,10,c);}else if(p.type==1){rect(x-2,y-8,5,16,DARK);rect(x-5,y-3,11,10,DARK);rect(x-1,y-7,3,13,c);rect(x-4,y-2,9,8,c);}else{rect(x-8,y-5,16,10,DARK);rect(x-5,y-8,10,16,DARK);rect(x-7,y-4,14,8,c);rect(x-4,y-7,8,14,c);}if(p.hp<p.maxHp)bar(x-8,y+9,16,2,p.hp,p.maxHp,GREEN);}
void drawArena(){rect(0,0,W,H,BG);int camX=clampi(me.x-W/2,0,WORLD-W),camY=clampi(me.y-104,0,WORLD-200);for(int x=-(camX%20);x<W;x+=20)rect(x,0,1,216,GRID);for(int y=-(camY%20);y<216;y+=20)rect(0,y,W,1,GRID);for(int i=0;i<POLY_N;i++)drawPoly(polys[i],camX,camY);for(int i=0;i<BOT_N;i++)if(bots[i].alive)drawTank(bots[i].x-camX,bots[i].y-camY,false,bots[i].kind,bots[i].hp,bots[i].maxHp);for(int i=0;i<SHOT_N;i++)if(shots[i].active){int x=shots[i].x-camX,y=shots[i].y-camY;rect(x-2,y-2,5,5,shots[i].owner==0?BLUE:RED);}drawTank(me.x-camX,me.y-camY,true,me.kind,me.hp,me.maxHp);}
void updateBots(){for(int i=0;i<BOT_N;i++){Tank&t=bots[i];if(!t.alive){if(t.respawn>0)t.respawn--;else spawnBot(i);continue;}int dx=me.x-t.x,dy=me.y-t.y;int adx=absI(dx),ady=absI(dy);if(adx+ady>45){if(adx>ady)t.x+=(dx>0?1:-1);else t.y+=(dy>0?1:-1);}if(t.cooldown>0)t.cooldown--;if(t.cooldown==0&&adx+ady<260){int ax=adx>=ady?(dx>0?1:-1):0,ay=ady>adx?(dy>0?1:-1):0;fire(i+1,t.x,t.y,ax,ay,6+t.level);t.cooldown=25+(i%4)*8;}}}
void updateShots(){for(int i=0;i<SHOT_N;i++){Shot&s=shots[i];if(!s.active)continue;s.x+=s.vx;s.y+=s.vy;if(--s.life<=0||s.x<0||s.y<0||s.x>WORLD||s.y>WORLD){s.active=0;continue;}if(s.owner==0){for(int p=0;p<POLY_N;p++){Poly&q=polys[p];if(q.active&&dist2(s.x,s.y,q.x,q.y)<100){q.hp-=s.damage;s.active=0;if(q.hp<=0){int xp=q.type==0?10:(q.type==1?25:130);addXP(xp);spawnPoly(p);}break;}}if(!s.active)continue;for(int b=0;b<BOT_N;b++){Tank&t=bots[b];if(t.alive&&dist2(s.x,s.y,t.x,t.y)<170){t.hp-=s.damage;s.active=0;if(t.hp<=0){t.alive=0;t.respawn=100;addXP(80+t.level*20);kills++;}break;}}}else if(dist2(s.x,s.y,me.x,me.y)<170){me.hp-=s.damage;s.active=0;me.regenWait=0;if(me.hp<=0){me.hp=0;respawnLevel=me.level;screen=DEAD;}}}}
void drawHud(){rect(0,0,W,17,PANEL);txt("DIEP.IO",5,3,YELLOW,PANEL);char a[12];a[0]='L';a[1]='V';a[2]='L';a[3]=' ';a[4]='0'+me.level/10;a[5]='0'+me.level%10;a[6]=0;txt(a,83,3,WHITE,PANEL);txt("BACK:PAUSE",230,3,WHITE,PANEL);rect(0,216,W,24,PANEL);txt("HP",4,222,WHITE,PANEL);bar(24,222,58,8,me.hp,me.maxHp,GREEN);txt("XP",91,222,WHITE,PANEL);bar(111,222,82,8,me.xp,xpNeed(me.level),YELLOW);txt("PTS",205,222,WHITE,PANEL);a[0]='0'+me.points/10;a[1]='0'+me.points%10;a[2]=0;txt(a,231,222,YELLOW,PANEL);txt("K",270,222,WHITE,PANEL);a[0]='0'+kills/10;a[1]='0'+kills%10;a[2]=0;txt(a,286,222,WHITE,PANEL);}
void drawStats(){rect(3,27,73,112,EADK::Color(0xEEEEEE));const char*names[8]={"1 REGEN","2 HEALTH","3 BODY","4 SPEED","5 PEN","6 DAMAGE","7 RELOAD","8 MOVE"};for(int i=0;i<8;i++){txt(names[i],6,29+i*13,DARK,EADK::Color(0xEEEEEE));bar(50,31+i*13,22,6,me.skill[i],7,BLUE);}}
void drawBoard(){rect(244,23,73,57,EADK::Color(0xEEEEEE));txt("SCORE",250,26,DARK,EADK::Color(0xEEEEEE));for(int i=0;i<4;i++){int best=0;for(int b=1;b<BOT_N;b++)if(bots[b].level>bots[best].level)best=b;char n[8]={'B','O','T',' ',(char)('1'+i),0};txt(n,250,39+i*9,RED,EADK::Color(0xEEEEEE));}}
void drawTitle(){rect(0,0,W,H,BG);for(int x=0;x<W;x+=20)rect(x,0,1,H,GRID);for(int y=0;y<H;y+=20)rect(0,y,W,1,GRID);txt("DIEP.IO",100,35,YELLOW,BG);txt("NUMWORKS EDITION",91,58,DARK,BG);for(int i=0;i<5;i++){int x=42+i*52;rect(x-7,115,14,14,DARK);rect(x-6,116,12,12,i%2?PENTA:YELLOW);}txt("ARROWS: MOVE / AIM",80,155,DARK,BG);txt("OK: FIRE   SHIFT: AUTO FIRE",55,173,DARK,BG);txt("OK: PLAY",125,207,BLUE,BG);}
void drawDead(){rect(0,0,W,H,BG);txt("TANK DESTROYED",85,48,RED,BG);txt("SCORE / XP",100,90,DARK,BG);char n[8];int v=me.score;n[0]='0'+(v/10000)%10;n[1]='0'+(v/1000)%10;n[2]='0'+(v/100)%10;n[3]='0'+(v/10)%10;n[4]='0'+v%10;n[5]=0;txt(n,139,110,YELLOW,BG);txt("OK: RESPAWN",104,166,BLUE,BG);txt("BACK: MENU",110,190,DARK,BG);}
void upgrade(int i){if(me.points>0&&me.skill[i]<7){me.skill[i]++;me.points--;if(i==1){me.maxHp=maxHealth();me.hp=me.maxHp;}}}
}
void arenaGameMain(){screen=TITLE;while(true){EADK::Keyboard::State k=EADK::Keyboard::scan();if(screen==TITLE){drawTitle();if(k.keyDown(EADK::Keyboard::Key::OK)){resetGame();}}else if(screen==PLAY){if(k.keyDown(EADK::Keyboard::Key::Back)){screen=PAUSE;}else{int dx=0,dy=0;if(k.keyDown(EADK::Keyboard::Key::Left)){dx=-moveSpeed();aimX=-1;aimY=0;}if(k.keyDown(EADK::Keyboard::Key::Right)){dx=moveSpeed();aimX=1;aimY=0;}if(k.keyDown(EADK::Keyboard::Key::Up)){dy=-moveSpeed();aimX=0;aimY=-1;}if(k.keyDown(EADK::Keyboard::Key::Down)){dy=moveSpeed();aimX=0;aimY=1;}me.x=clampi(me.x+dx,10,WORLD-10);me.y=clampi(me.y+dy,10,WORLD-10);if(me.cooldown>0)me.cooldown--;if((k.keyDown(EADK::Keyboard::Key::OK)||autoFire)&&me.cooldown==0){fire(0,me.x,me.y,aimX,aimY,shotDamage());me.cooldown=reloadFrames();}if(k.keyDown(EADK::Keyboard::Key::Shift)&&!shiftWasDown)autoFire=!autoFire;shiftWasDown=k.keyDown(EADK::Keyboard::Key::Shift);
if(k.keyDown(EADK::Keyboard::Key::One))upgrade(0);if(k.keyDown(EADK::Keyboard::Key::Two))upgrade(1);if(k.keyDown(EADK::Keyboard::Key::Three))upgrade(2);if(k.keyDown(EADK::Keyboard::Key::Four))upgrade(3);if(k.keyDown(EADK::Keyboard::Key::Five))upgrade(4);if(k.keyDown(EADK::Keyboard::Key::Six))upgrade(5);if(k.keyDown(EADK::Keyboard::Key::Seven))upgrade(6);if(k.keyDown(EADK::Keyboard::Key::Eight))upgrade(7);
updateBots();updateShots();if(frame%50==0&&me.hp<me.maxHp)me.hp++;frame++;if(frame%50==0)seconds++;drawArena();drawHud();drawStats();drawBoard();}}
else if(screen==PAUSE){drawArena();drawHud();rect(66,72,188,86,PANEL);txt("PAUSE",133,84,YELLOW,PANEL);txt("OK: RESUME",112,111,WHITE,PANEL);txt("BACK: TITLE",111,133,WHITE,PANEL);if(k.keyDown(EADK::Keyboard::Key::OK))screen=PLAY;if(k.keyDown(EADK::Keyboard::Key::Back))screen=TITLE;}
else if(screen==DEAD){drawDead();if(k.keyDown(EADK::Keyboard::Key::OK)){int keep=respawnLevel/2;if(keep>22)keep=22;resetGame();me.level=keep>1?keep:1;}if(k.keyDown(EADK::Keyboard::Key::Back))screen=TITLE;}
EADK::Timing::msleep(20);}}
