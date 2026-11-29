#include <eadk.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char eadk_app_name[] __attribute__((section(".rodata.eadk_app_name"))) = "Diep.io";
const uint32_t eadk_api_level __attribute__((section(".rodata.eadk_api_level"))) = 0;

#define SW 320
#define SH 240
#define WORLD 1200
#define BOT_COUNT 12
#define SHAPE_COUNT 58
#define BULLET_COUNT 84
#define MAX_LEVEL 45
#define PI2 6.2831853f

typedef uint16_t Color;
#define RGB(r,g,b) ((Color)((((r)&248)<<8)|(((g)&252)<<3)|((b)>>3)))
#define C_BG RGB(238,242,248)
#define C_GRID RGB(219,226,236)
#define C_PANEL RGB(25,34,52)
#define C_WHITE RGB(255,255,255)
#define C_BLUE RGB(42,139,239)
#define C_RED RGB(231,76,80)
#define C_GREEN RGB(55,190,115)
#define C_YELLOW RGB(250,203,65)
#define C_PURPLE RGB(147,102,220)
#define C_ORANGE RGB(242,145,54)
#define C_DARK RGB(65,78,99)
#define C_GREY RGB(160,172,190)

enum { MODE_FFA, MODE_2TEAMS, MODE_4TEAMS, MODE_DOMINATION, MODE_MAZE, MODE_SANDBOX, MODE_COUNT };
enum { CLS_TANK, CLS_TWIN, CLS_SNIPER, CLS_MACHINE, CLS_TRIPLE, CLS_DESTROYER, CLS_OVERSEER, CLS_TRAPPER, CLS_COUNT };
enum { SC_TITLE, SC_PLAY, SC_PAUSE, SC_DEAD, SC_CLASS };
enum { SH_SQUARE, SH_TRIANGLE, SH_PENTAGON, SH_ALPHA, SH_GREEN, SH_CRASHER };

typedef struct { int x,y,hp,maxhp,type,active,respawn; } Shape;
typedef struct { int x,y,vx,vy,damage,life,owner,active,kind; } Bullet;
typedef struct {
  int x,y,hp,maxhp,level,xp,score,points,team,cls,alive,respawn,cooldown;
  int skill[8],regen,ai,aiTimer,strafe;
} Tank;

static Tank player, bots[BOT_COUNT];
static Shape shapes[SHAPE_COUNT];
static Bullet bullets[BULLET_COUNT];
static int scene=SC_TITLE, mode=MODE_FFA, menuMode=0, frameNo=0, kills=0;
static int autoFire=1, autoSpin=0, wasShift=0, wasAlpha=0, aimX=1, aimY=0;
static int pendingClass=0, deathLevel=1, matchSeconds=0, bestScore=0;
static uint32_t rng=0x8F31A5D7u;
static const char *modeNames[MODE_COUNT]={"FFA","2 TEAMS","4 TEAMS","DOMINATION","MAZE","SANDBOX"};
static const char *classNames[CLS_COUNT]={"TANK","TWIN","SNIPER","MACHINE GUN","TRIPLE SHOT","DESTROYER","OVERSEER","TRAPPER"};
static const char *skillNames[8]={"REGEN","MAX HP","BODY","BULLET SPD","PENET.","DAMAGE","RELOAD","MOVE"};

static int rnd(int n){ rng^=rng<<13; rng^=rng>>17; rng^=rng<<5; return n>0?(int)(rng%(uint32_t)n):0; }
static int clampi(int v,int lo,int hi){return v<lo?lo:(v>hi?hi:v);}
static int absi(int v){return v<0?-v:v;}
static int dist2(int x,int y,int a,int b){int dx=x-a,dy=y-b;return dx*dx+dy*dy;}
static int signi(int v){return v<0?-1:(v>0?1:0);}
static Color teamColor(int t){static Color c[4]={C_BLUE,C_RED,C_GREEN,C_PURPLE};return c[t&3];}
static void fill(int x,int y,int w,int h,Color c){
  if(x<0){w+=x;x=0;} if(y<0){h+=y;y=0;}
  if(x+w>SW)w=SW-x; if(y+h>SH)h=SH-y;
  if(w>0&&h>0)eadk_display_push_rect_uniform((eadk_rect_t){(uint16_t)x,(uint16_t)y,(uint16_t)w,(uint16_t)h},c);
}
static void text(const char*s,int x,int y,Color fg,Color bg){eadk_display_draw_string(s,(eadk_point_t){(uint16_t)x,(uint16_t)y},false,fg,bg);}
static void bigText(const char*s,int x,int y,Color fg,Color bg){eadk_display_draw_string(s,(eadk_point_t){(uint16_t)x,(uint16_t)y},true,fg,bg);}
static void outline(int x,int y,int w,int h,Color c){fill(x,y,w,1,c);fill(x,y+h-1,w,1,c);fill(x,y,1,h,c);fill(x+w-1,y,1,h,c);}
static void bar(int x,int y,int w,int h,int v,int max,Color c){fill(x,y,w,h,C_DARK);if(max>0&&v>0)fill(x+1,y+1,(w-2)*clampi(v,0,max)/max,h-2,c);}
static int xpFor(int level){return 30+level*level*3;}
static int maxHp(void){return 100+player.skill[1]*20;}
static int moveSpeed(void){return 2+player.skill[7]/2;}
static int reloadRate(void){return clampi(12-player.skill[6],3,12);}
static int bulletDamage(void){return 8+player.skill[5]*4;}
static int bulletSpeed(void){return 5+player.skill[3];}
static int teamCount(void){return mode==MODE_2TEAMS?2:(mode==MODE_4TEAMS?4:1);}
static bool isEnemy(int team){return mode==MODE_FFA||mode==MODE_SANDBOX||team!=player.team;}
static void addXp(int value){
  player.xp+=value;player.score+=value;
  while(player.level<MAX_LEVEL&&player.xp>=xpFor(player.level)){
    player.xp-=xpFor(player.level);player.level++;
    if(player.level<=33)player.points++;
    if(player.level==15||player.level==30||player.level==45){pendingClass=player.level;scene=SC_CLASS;break;}
  }
}
static void spawnShape(int i){
  Shape*s=&shapes[i];s->type=(i%23==0)?SH_ALPHA:((i%13==0)?SH_GREEN:((i%7==0)?SH_PENTAGON:((i%3==0)?SH_TRIANGLE:SH_SQUARE)));
  s->x=24+rnd(WORLD-48);s->y=24+rnd(WORLD-48);s->active=1;s->respawn=0;
  s->maxhp=s->hp=s->type==SH_ALPHA?650:(s->type==SH_GREEN?70:(s->type==SH_PENTAGON?125:(s->type==SH_TRIANGLE?30:12)));
}
static void spawnBot(int i){
  Tank*t=&bots[i];t->x=35+rnd(WORLD-70);t->y=35+rnd(WORLD-70);t->team=teamCount()>1?i%teamCount():((i%5)==0?1:0);
  t->level=1+rnd(12);t->cls=(i%7==0)?CLS_SNIPER:((i%5==0)?CLS_TWIN:CLS_TANK);
  t->maxhp=85+t->level*5;t->hp=t->maxhp;t->alive=1;t->respawn=0;t->cooldown=10+rnd(35);
  t->ai=i%4;t->aiTimer=0;t->strafe=(i%2)?1:-1;
}
static void resetGame(void){
  memset(&player,0,sizeof(player));memset(bullets,0,sizeof(bullets));
  player.x=WORLD/2;player.y=WORLD/2;player.hp=player.maxhp=100;player.level=1;player.alive=1;player.team=0;player.cls=CLS_TANK;
  for(int i=0;i<BOT_COUNT;i++)spawnBot(i);
  for(int i=0;i<SHAPE_COUNT;i++)spawnShape(i);
  kills=0;frameNo=0;matchSeconds=0;aimX=1;aimY=0;autoFire=1;scene=SC_PLAY;
}
static void addBullet(int owner,int x,int y,int dx,int dy,int damage,int kind){
  for(int i=0;i<BULLET_COUNT;i++)if(!bullets[i].active){
    int speed=owner<0?bulletSpeed():5;
    bullets[i]=(Bullet){x,y,dx*speed,dy*speed,damage,48,owner,1,kind};return;
  }
}
static void shootPlayer(void){
  int dx=aimX,dy=aimY;
  if(player.cls==CLS_TWIN){addBullet(-1,player.x-5,player.y,dx,dy,bulletDamage(),0);addBullet(-1,player.x+5,player.y,dx,dy,bulletDamage(),0);}
  else if(player.cls==CLS_TRIPLE){addBullet(-1,player.x,player.y,dx,dy,bulletDamage(),0);addBullet(-1,player.x,player.y,dy,-dx,bulletDamage(),0);addBullet(-1,player.x,player.y,-dy,dx,bulletDamage(),0);}
  else if(player.cls==CLS_DESTROYER){addBullet(-1,player.x,player.y,dx,dy,bulletDamage()*2,1);}
  else if(player.cls==CLS_OVERSEER){addBullet(-1,player.x,player.y,dx,dy,bulletDamage(),2);}
  else if(player.cls==CLS_TRAPPER){addBullet(-1,player.x,player.y,dx,dy,bulletDamage(),3);}
  else {addBullet(-1,player.x,player.y,dx,dy,bulletDamage(),0);}
}
static void updateBots(void){
  for(int i=0;i<BOT_COUNT;i++){
    Tank*t=&bots[i];
    if(!t->alive){if(t->respawn>0)t->respawn--;else spawnBot(i);continue;}
    int targetX=player.x,targetY=player.y;
    if(!isEnemy(t->team)){targetX=WORLD/2+(i%3)*45;targetY=WORLD/2+(i%4)*35;}
    int dx=targetX-t->x,dy=targetY-t->y,ad=absi(dx)+absi(dy);
    if(t->ai==0){if(ad>145){t->x+=signi(dx);t->y+=signi(dy);}else{t->x+=signi(-dy)*t->strafe;t->y+=signi(dx)*t->strafe;}}
    else if(t->ai==1){if(ad>240){t->x+=signi(dx)*2;t->y+=signi(dy)*2;}else if(ad<120){t->x-=signi(dx);t->y-=signi(dy);}}
    else if(t->ai==2){if(ad>210){t->x+=signi(dx);t->y+=signi(dy);}else if(ad<160){t->x-=signi(dx);t->y-=signi(dy);}}
    else {t->x+=signi(-dy);t->y+=signi(dx);}
    t->x=clampi(t->x,12,WORLD-12);t->y=clampi(t->y,12,WORLD-12);
    if(t->cooldown>0)t->cooldown--;
    if(t->cooldown==0&&ad<370&&isEnemy(t->team)){
      int ax=absi(dx)>absi(dy)?signi(dx):0,ay=absi(dy)>=absi(dx)?signi(dy):0;
      addBullet(i,t->x,t->y,ax,ay,5+t->level/2,0);t->cooldown=26+(i%5)*8;
    }
    if(t->hp<t->maxhp&&frameNo%45==0)t->hp++;
  }
}
static void updateBullets(void){
  for(int i=0;i<BULLET_COUNT;i++){
    Bullet*b=&bullets[i];if(!b->active)continue;
    b->x+=b->vx;b->y+=b->vy;if(--b->life<=0||b->x<0||b->y<0||b->x>WORLD||b->y>WORLD){b->active=0;continue;}
    if(b->owner<0){
      for(int s=0;s<SHAPE_COUNT;s++){Shape*q=&shapes[s];if(q->active&&dist2(b->x,b->y,q->x,q->y)<150){
        q->hp-=b->damage;b->active=0;if(q->hp<=0){int xp=q->type==SH_ALPHA?3000:(q->type==SH_GREEN?250:(q->type==SH_PENTAGON?130:(q->type==SH_TRIANGLE?25:10)));addXp(xp);q->active=0;q->respawn=1;}
        break;
      }}
      if(!b->active)continue;
      for(int j=0;j<BOT_COUNT;j++){Tank*t=&bots[j];if(t->alive&&isEnemy(t->team)&&dist2(b->x,b->y,t->x,t->y)<210){
        t->hp-=b->damage;b->active=0;if(t->hp<=0){t->alive=0;t->respawn=100+(j%4)*35;addXp(100+t->level*25);kills++;}break;
      }}
    }else if(dist2(b->x,b->y,player.x,player.y)<210){
      player.hp-=b->damage;b->active=0;if(player.hp<=0){player.hp=0;deathLevel=player.level;bestScore=player.score;scene=SC_DEAD;}
    }
  }
  for(int i=0;i<SHAPE_COUNT;i++)if(!shapes[i].active&&shapes[i].respawn){shapes[i].respawn=0;spawnShape(i);}
}
static void drawShape(const Shape*s,int cx,int cy){
  if(!s->active)return;int x=s->x-cx,y=s->y-cy;if(x<-18||x>SW+18||y<15||y>SH-15)return;
  Color c=s->type==SH_ALPHA?C_ORANGE:(s->type==SH_GREEN?C_GREEN:(s->type==SH_PENTAGON?C_PURPLE:(s->type==SH_TRIANGLE?C_RED:C_YELLOW)));
  if(s->type==SH_SQUARE){fill(x-6,y-6,13,13,C_DARK);fill(x-5,y-5,11,11,c);}
  else if(s->type==SH_TRIANGLE){fill(x-2,y-8,5,16,C_DARK);fill(x-6,y+1,13,5,C_DARK);fill(x-1,y-6,3,13,c);fill(x-4,y+2,9,3,c);}
  else {fill(x-8,y-5,17,11,C_DARK);fill(x-5,y-8,11,17,C_DARK);fill(x-7,y-4,15,9,c);fill(x-4,y-7,9,15,c);}
  if(s->hp<s->maxhp)bar(x-8,y+10,16,3,s->hp,s->maxhp,C_GREEN);
}
static void drawTank(const Tank*t,int x,int y,bool isPlayer){
  Color c=isPlayer?C_BLUE:teamColor(t->team);fill(x-9,y-9,19,19,C_DARK);
  if(t->cls==CLS_TWIN){fill(x-3,y-15,7,17,C_DARK);fill(x-8,y-12,5,14,C_DARK);fill(x-2,y-14,5,15,RGB(190,201,216));fill(x-7,y-11,3,12,RGB(190,201,216));}
  else if(t->cls==CLS_SNIPER){fill(x-2,y-18,5,20,C_DARK);fill(x-1,y-17,3,18,RGB(195,205,220));}
  else if(t->cls==CLS_DESTROYER){fill(x-4,y-18,9,20,C_DARK);fill(x-3,y-17,7,18,RGB(190,201,216));}
  else if(t->cls==CLS_TRIPLE){fill(x-2,y-16,5,18,C_DARK);fill(x-8,y-12,5,14,C_DARK);fill(x+4,y-12,5,14,C_DARK);}
  else {fill(x-3,y-15,7,17,C_DARK);fill(x-2,y-14,5,15,RGB(190,201,216));}
  fill(x-7,y-7,15,15,c);fill(x-4,y-4,9,9,RGB(235,241,249));
  if(!isPlayer)bar(x-9,y-14,19,3,t->hp,t->maxhp,C_GREEN);
}
static void drawMinimap(void){
  fill(270,25,43,43,RGB(226,233,243));outline(270,25,43,43,C_DARK);
  for(int i=0;i<BOT_COUNT;i++)if(bots[i].alive){int x=271+bots[i].x*41/WORLD,y=26+bots[i].y*41/WORLD;fill(x,y,2,2,teamColor(bots[i].team));}
  fill(290+player.x*21/WORLD,45+player.y*21/WORLD,3,3,C_BLUE);
}
static void drawHud(void){
  fill(0,0,SW,17,C_PANEL);text("DIEP.IO",5,3,C_YELLOW,C_PANEL);
  char b[28];snprintf(b,sizeof(b),"LV %02d  %s",player.level,classNames[player.cls]);text(b,72,3,C_WHITE,C_PANEL);
  text(modeNames[mode],246,3,C_GREY,C_PANEL);
  fill(0,218,SW,22,C_PANEL);text("HP",4,225,C_WHITE,C_PANEL);bar(22,224,66,8,player.hp,player.maxhp,C_GREEN);
  text("XP",94,225,C_WHITE,C_PANEL);bar(111,224,80,8,player.xp,xpFor(player.level),C_YELLOW);
  snprintf(b,sizeof(b),"PTS %02d",player.points);text(b,202,225,C_WHITE,C_PANEL);
}
static void drawSkillPanel(void){
  fill(3,25,91,104,RGB(246,248,252));outline(3,25,91,104,C_GREY);
  for(int i=0;i<8;i++){int y=28+i*12;text(skillNames[i],6,y,C_DARK,RGB(246,248,252));bar(62,y+2,27,6,player.skill[i],7,C_BLUE);}
}
static void drawScoreboard(void){
  fill(237,74,80,56,RGB(246,248,252));outline(237,74,80,56,RGB(170,183,201));text("TOP TANKS",243,78,C_DARK,RGB(246,248,252));
  for(int i=0;i<4;i++){int best=-1;for(int j=0;j<BOT_COUNT;j++)if(bots[j].alive&&(best<0||bots[j].score>bots[best].score))best=j;
    if(best>=0){char b[16];snprintf(b,sizeof(b),"BOT %02d",best+1);text(b,243,91+i*9,teamColor(bots[best].team),RGB(246,248,252));}
  }
}
static void drawArena(void){
  fill(0,0,SW,SH,C_BG);int cx=clampi(player.x-SW/2,0,WORLD-SW),cy=clampi(player.y-105,0,WORLD-210);
  for(int x=-(cx%24);x<SW;x+=24)fill(x,17,1,201,C_GRID);
  for(int y=17-(cy%24);y<218;y+=24)fill(0,y,SW,1,C_GRID);
  if(mode==MODE_MAZE){for(int x=150-(cx%190);x<SW;x+=190){fill(x,42,8,48,C_DARK);fill(x,132,8,55,C_DARK);}}
  for(int i=0;i<SHAPE_COUNT;i++)drawShape(&shapes[i],cx,cy);
  for(int i=0;i<BOT_COUNT;i++)if(bots[i].alive)drawTank(&bots[i],bots[i].x-cx,bots[i].y-cy,false);
  for(int i=0;i<BULLET_COUNT;i++)if(bullets[i].active){int x=bullets[i].x-cx,y=bullets[i].y-cy;fill(x-2,y-2,5,5,bullets[i].owner<0?C_BLUE:C_RED);}
  drawTank(&player,player.x-cx,player.y-cy,true);drawMinimap();drawSkillPanel();drawHud();drawScoreboard();
}
static void drawTitle(void){
  fill(0,0,SW,SH,C_BG);for(int x=0;x<SW;x+=22)fill(x,0,1,SH,C_GRID);for(int y=0;y<SH;y+=22)fill(0,y,SW,1,C_GRID);
  bigText("DIEP.IO",106,28,C_BLUE,C_BG);text("NUMWORKS ARENA EDITION",79,55,C_DARK,C_BG);
  for(int i=0;i<6;i++){int x=36+i*49;Color c=i%3==0?C_YELLOW:(i%3==1?C_RED:C_PURPLE);fill(x-6,102,14,14,C_DARK);fill(x-5,103,12,12,c);}
  text("MODE",28,137,C_DARK,C_BG);text(modeNames[menuMode],86,137,C_BLUE,C_BG);
  text("<  LEFT / RIGHT  >",88,153,C_GREY,C_BG);
  fill(74,178,172,29,C_BLUE);text("OK  -  PLAY",123,188,C_WHITE,C_BLUE);
  text("ARROWS MOVE  |  SHIFT AUTO",72,215,C_DARK,C_BG);
}
static void drawClass(void){
  fill(0,0,SW,SH,C_BG);bigText("LEVEL UP!",104,22,C_BLUE,C_BG);
  char b[32];snprintf(b,sizeof(b),"LEVEL %d - CHOOSE CLASS",pendingClass);text(b,72,50,C_DARK,C_BG);
  for(int i=0;i<3;i++){int idx=(player.cls+i+1)%CLS_COUNT;fill(24,78+i*43,272,34,RGB(249,250,253));outline(24,78+i*43,272,34,C_GREY);char n[32];snprintf(n,sizeof(n),"%d  %s",i+1,classNames[idx]);text(n,36,90+i*43,C_BLUE,RGB(249,250,253));}
  text("PRESS 1, 2 OR 3",100,218,C_DARK,C_BG);
}
static void drawPause(void){
  drawArena();fill(65,75,190,88,C_PANEL);outline(65,75,190,88,C_WHITE);bigText("PAUSED",126,87,C_YELLOW,C_PANEL);text("OK  RESUME",119,117,C_WHITE,C_PANEL);text("BACK  MENU",119,137,C_WHITE,C_PANEL);
}
static void drawDead(void){
  fill(0,0,SW,SH,C_BG);bigText("TANK DESTROYED",66,40,C_RED,C_BG);
  char b[32];snprintf(b,sizeof(b),"SCORE : %d",bestScore);text(b,112,86,C_DARK,C_BG);
  snprintf(b,sizeof(b),"LEVEL : %d",deathLevel);text(b,120,105,C_DARK,C_BG);
  text("OK  -  RESPAWN",101,154,C_BLUE,C_BG);text("BACK  -  MENU",106,177,C_DARK,C_BG);
}
static void upgrade(int i){if(player.points>0&&player.skill[i]<7){player.skill[i]++;player.points--;if(i==1){player.maxhp=maxHp();player.hp=player.maxhp;}}}
static void chooseClass(int n){int idx=(player.cls+n+1)%CLS_COUNT;player.cls=idx;player.hp=player.maxhp;scene=SC_PLAY;}
static void tickGame(eadk_keyboard_state_t k){
  int dx=0,dy=0;
  if(eadk_keyboard_key_down(k,eadk_key_left)){dx=-moveSpeed();aimX=-1;aimY=0;}
  if(eadk_keyboard_key_down(k,eadk_key_right)){dx=moveSpeed();aimX=1;aimY=0;}
  if(eadk_keyboard_key_down(k,eadk_key_up)){dy=-moveSpeed();aimX=0;aimY=-1;}
  if(eadk_keyboard_key_down(k,eadk_key_down)){dy=moveSpeed();aimX=0;aimY=1;}
  player.x=clampi(player.x+dx,10,WORLD-10);player.y=clampi(player.y+dy,10,WORLD-10);
  if(eadk_keyboard_key_down(k,eadk_key_shift)&&!wasShift)autoFire=!autoFire;wasShift=eadk_keyboard_key_down(k,eadk_key_shift);
  if(eadk_keyboard_key_down(k,eadk_key_alpha)&&!wasAlpha)autoSpin=!autoSpin;wasAlpha=eadk_keyboard_key_down(k,eadk_key_alpha);
  if(player.cooldown>0)player.cooldown--;
  if((autoFire||eadk_keyboard_key_down(k,eadk_key_ok))&&player.cooldown==0){shootPlayer();player.cooldown=reloadRate();}
  if(eadk_keyboard_key_down(k,eadk_key_one))upgrade(0);if(eadk_keyboard_key_down(k,eadk_key_two))upgrade(1);
  if(eadk_keyboard_key_down(k,eadk_key_three))upgrade(2);if(eadk_keyboard_key_down(k,eadk_key_four))upgrade(3);
  if(eadk_keyboard_key_down(k,eadk_key_five))upgrade(4);if(eadk_keyboard_key_down(k,eadk_key_six))upgrade(5);
  if(eadk_keyboard_key_down(k,eadk_key_seven))upgrade(6);if(eadk_keyboard_key_down(k,eadk_key_eight))upgrade(7);
  updateBots();updateBullets();frameNo++;
  if(frameNo%50==0){matchSeconds++;if(player.hp<player.maxhp&&player.skill[0]>0)player.hp=clampi(player.hp+player.skill[0],0,player.maxhp);}
}
int main(int argc,char*argv[]){
  (void)argc;(void)argv;scene=SC_TITLE;
  for(;;){
    eadk_keyboard_state_t k=eadk_keyboard_scan();
    if(scene==SC_TITLE){
      if(eadk_keyboard_key_down(k,eadk_key_left))menuMode=(menuMode+MODE_COUNT-1)%MODE_COUNT;
      if(eadk_keyboard_key_down(k,eadk_key_right))menuMode=(menuMode+1)%MODE_COUNT;
      if(eadk_keyboard_key_down(k,eadk_key_ok)){mode=menuMode;resetGame();}
      drawTitle();
    }else if(scene==SC_PLAY){
      if(eadk_keyboard_key_down(k,eadk_key_back))scene=SC_PAUSE;
      else {tickGame(k);if(scene==SC_PLAY)drawArena();}
    }else if(scene==SC_PAUSE){
      drawPause();if(eadk_keyboard_key_down(k,eadk_key_ok))scene=SC_PLAY;
      if(eadk_keyboard_key_down(k,eadk_key_back))scene=SC_TITLE;
    }else if(scene==SC_DEAD){
      drawDead();if(eadk_keyboard_key_down(k,eadk_key_ok)){int keep=deathLevel/2;resetGame();player.level=keep>1?keep:1;}
      if(eadk_keyboard_key_down(k,eadk_key_back))scene=SC_TITLE;
    }else if(scene==SC_CLASS){
      drawClass();if(eadk_keyboard_key_down(k,eadk_key_one))chooseClass(0);
      if(eadk_keyboard_key_down(k,eadk_key_two))chooseClass(1);
      if(eadk_keyboard_key_down(k,eadk_key_three))chooseClass(2);
    }
    eadk_timing_msleep(20);
  }
  return 0;
}
