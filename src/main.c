#include <eadk.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Shape Arena Ultimate - EADK / NumWorks N0120
 * A non-violent arena game focused on collecting, evasion and zone control.
 * Rendering is deliberately immediate-mode: clear once, draw the complete
 * frame, then sleep for a fixed 20 ms cadence. No partial-frame flashing.
 */

const char eadk_app_name[] __attribute__((section(".rodata.eadk_app_name"))) = "Shape Arena";
const uint32_t eadk_api_level __attribute__((section(".rodata.eadk_api_level"))) = 0;

#define SW 320
#define SH 240
#define WORLD 1200
#define BOT_COUNT 12
#define SHAPE_COUNT 58
#define MAX_LEVEL 45
#define FRAME_MS 20
#define PI2 6.2831853f

typedef uint16_t Color;
#define RGB(r,g,b) ((Color)((((r)&248)<<8)|(((g)&252)<<3)|((b)>>3)))
#define BG RGB(14,20,34)
#define GRID RGB(26,36,55)
#define PANEL RGB(22,31,49)
#define WHITE RGB(239,245,255)
#define MUTED RGB(145,162,185)
#define BLUE RGB(48,151,255)
#define CYAN RGB(55,220,220)
#define RED RGB(245,91,108)
#define GREEN RGB(70,210,137)
#define YELLOW RGB(255,208,82)
#define PURPLE RGB(171,123,255)
#define ORANGE RGB(255,151,75)
#define DARK RGB(6,10,19)
#define LINE RGB(65,83,111)

enum { MODE_FREE, MODE_DUO, MODE_SQUAD, MODE_CONTROL, MODE_MAZE, MODE_ZEN, MODE_COUNT };
enum { ROLE_RUNNER, ROLE_SCOUT, ROLE_MAGNET, ROLE_GUARDIAN, ROLE_RANGER, ROLE_COLLECTOR, ROLE_NOMAD, ROLE_MASTER, ROLE_COUNT };
enum { SC_MENU, SC_GAME, SC_PAUSE, SC_OVER, SC_LEVEL };
enum { SH_SQUARE, SH_TRIANGLE, SH_PENTAGON, SH_RARE };

typedef struct { int x,y,type,value,active,phase; } Shape;
typedef struct {
  int x,y,vx,vy,level,xp,score,team,role,alive,respawn,ai,aiClock;
  int skill[8],points,streak;
} Actor;

static Actor player, bots[BOT_COUNT];
static Shape shapes[SHAPE_COUNT];
static int scene=SC_MENU, mode=MODE_FREE, menuMode=0;
static int frameNo=0, elapsed=0, captured=0, bestScore=0;
static int pendingLevel=0, menuSelection=0, lastKeys=0;
static uint32_t rng=0x9E3779B9u;
static int zoneOwner=-1, zoneProgress=0;
static const char *modeNames[MODE_COUNT]={"FREE ARENA","DUO TEAMS","SQUADS","ZONE RUSH","MAZE RUN","ZEN FARM"};
static const char *roleNames[ROLE_COUNT]={"RUNNER","SCOUT","MAGNET","GUARDIAN","RANGER","COLLECTOR","NOMAD","MASTER"};
static const char *skillNames[8]={"SPEED","MAGNET","BONUS XP","SHIELD","REGEN","VISION","STREAK","LUCK"};
static const Color teamColors[4]={BLUE,RED,GREEN,PURPLE};

static int rnd(int n){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return n>0?(int)(rng%(uint32_t)n):0;}
static int clampi(int v,int lo,int hi){return v<lo?lo:(v>hi?hi:v);}
static int abs_i(int v){return v<0?-v:v;}
static int sign_i(int v){return v<0?-1:(v>0?1:0);}
static int dist2(int x,int y,int a,int b){int dx=x-a,dy=y-b;return dx*dx+dy*dy;}
static bool down(eadk_keyboard_state_t k,eadk_key_t key){return eadk_keyboard_key_down(k,key);}
static bool pressed(eadk_keyboard_state_t k,eadk_key_t key){return down(k,key)&&!(lastKeys&(1u<<(unsigned)key));}
static Color teamColor(int t){return teamColors[t&3];}

static void rect(int x,int y,int w,int h,Color c){
  if(x<0){w+=x;x=0;} if(y<0){h+=y;y=0;}
  if(x+w>SW)w=SW-x; if(y+h>SH)h=SH-y;
  if(w>0&&h>0)eadk_display_push_rect_uniform((eadk_rect_t){(uint16_t)x,(uint16_t)y,(uint16_t)w,(uint16_t)h},c);
}
static void outline(int x,int y,int w,int h,Color c){rect(x,y,w,1,c);rect(x,y+h-1,w,1,c);rect(x,y,1,h,c);rect(x+w-1,y,1,h,c);}
static void label(const char*s,int x,int y,Color fg,Color bg){eadk_display_draw_string(s,(eadk_point_t){(uint16_t)x,(uint16_t)y},false,fg,bg);}
static void heading(const char*s,int x,int y,Color fg,Color bg){eadk_display_draw_string(s,(eadk_point_t){(uint16_t)x,(uint16_t)y},true,fg,bg);}
static void bar(int x,int y,int w,int h,int v,int max,Color c){
  rect(x,y,w,h,DARK); if(max>0&&v>0){int fillw=(w-2)*clampi(v,0,max)/max;if(fillw>0)rect(x+1,y+1,fillw,h-2,c);}
}
static int xpNeed(int level){return 22+level*level*2;}
static int speedStat(void){return 2+player.skill[0]/2+(player.role==ROLE_RUNNER?1:0);}
static int magnetRange(void){int r=24+player.skill[1]*9;return player.role==ROLE_MAGNET?r+35:r;}
static int xpBonus(void){return player.skill[2]+(player.role==ROLE_COLLECTOR?2:0);}
static int botCountTeams(void){return mode==MODE_DUO?2:((mode==MODE_SQUAD||mode==MODE_CONTROL)?4:1);}
static bool friendly(int team){return (mode==MODE_DUO||mode==MODE_SQUAD||mode==MODE_CONTROL)&&team==player.team;}
static void award(int amount){
  if(amount<1)return;
  amount+=amount*xpBonus()/10;
  player.xp+=amount;player.score+=amount;
  while(player.level<MAX_LEVEL&&player.xp>=xpNeed(player.level)){
    player.xp-=xpNeed(player.level);player.level++;
    if(player.level<=33)player.points++;
    if(player.level==15||player.level==30||player.level==45){pendingLevel=player.level;scene=SC_LEVEL;break;}
  }
}
static void spawnShape(int i){
  Shape*s=&shapes[i];int roll=rnd(100);
  s->type=roll<3?SH_RARE:(roll<22?SH_PENTAGON:(roll<53?SH_TRIANGLE:SH_SQUARE));
  s->value=s->type==SH_RARE?250:(s->type==SH_PENTAGON?70:(s->type==SH_TRIANGLE?22:8));
  s->x=24+rnd(WORLD-48);s->y=24+rnd(WORLD-48);s->active=1;s->phase=rnd(60);
}
static void spawnBot(int i){
  Actor*b=&bots[i];b->x=35+rnd(WORLD-70);b->y=35+rnd(WORLD-70);b->vx=0;b->vy=0;
  b->team=botCountTeams()>1?i%botCountTeams():i%4;b->level=1+rnd(16);
  b->xp=0;b->score=0;b->alive=1;b->respawn=0;b->ai=i%5;b->aiClock=rnd(80);
  b->role=i%ROLE_COUNT;
}
static void resetGame(void){
  memset(&player,0,sizeof(player));player.x=WORLD/2;player.y=WORLD/2;player.level=1;player.alive=1;player.role=ROLE_RUNNER;player.team=0;
  for(int i=0;i<BOT_COUNT;i++)spawnBot(i);
  for(int i=0;i<SHAPE_COUNT;i++)spawnShape(i);
  frameNo=0;elapsed=0;captured=0;zoneOwner=-1;zoneProgress=0;scene=SC_GAME;
}
static void moveActor(Actor*a,int dx,int dy,int maxSpeed){
  a->vx=(a->vx*3+dx*maxSpeed)/4;a->vy=(a->vy*3+dy*maxSpeed)/4;
  a->x=clampi(a->x+a->vx,12,WORLD-12);a->y=clampi(a->y+a->vy,12,WORLD-12);
}
static void updateBots(void){
  for(int i=0;i<BOT_COUNT;i++){
    Actor*b=&bots[i];
    if(!b->alive){if(b->respawn>0)b->respawn--;else spawnBot(i);continue;}
    int tx=b->x,ty=b->y,best=0x7fffffff;
    for(int s=0;s<SHAPE_COUNT;s++)if(shapes[s].active){
      int d=dist2(b->x,b->y,shapes[s].x,shapes[s].y);
      if(d<best){best=d;tx=shapes[s].x;ty=shapes[s].y;}
    }
    int dx=tx-b->x,dy=ty-b->y;
    if(b->ai==0&&dist2(b->x,b->y,player.x,player.y)<18000){dx=b->x-player.x;dy=b->y-player.y;}
    else if(b->ai==1&&dist2(b->x,b->y,player.x,player.y)<40000){dx=player.x-b->x;dy=player.y-b->y;}
    else if(b->ai==2){dx+=((i*37+frameNo*3)%81)-40;dy+=((i*19+frameNo*2)%81)-40;}
    else if(b->ai==3&&dist2(b->x,b->y,WORLD/2,WORLD/2)<95000){dx=b->x-WORLD/2;dy=b->y-WORLD/2;}
    int norm=abs_i(dx)+abs_i(dy);int step=norm>0?1:0;
    int mx=norm>90?sign_i(dx)*step:0,my=norm>90?sign_i(dy)*step:0;
    if(b->ai==4&&norm<120){mx=sign_i(-dy);my=sign_i(dx);}
    moveActor(b,mx,my,1+(b->level>12));
    for(int s=0;s<SHAPE_COUNT;s++)if(shapes[s].active&&dist2(b->x,b->y,shapes[s].x,shapes[s].y)<250){
      b->score+=shapes[s].value;b->xp+=shapes[s].value;shapes[s].active=0;shapes[s].phase=1;break;
    }
    if(dist2(b->x,b->y,player.x,player.y)<260&&!friendly(b->team)&&mode!=MODE_ZEN){
      if(player.skill[3]<3){player.score=player.score>5?player.score-5:0;player.streak=0;}
      b->vx=-b->vx;b->vy=-b->vy;
      b->x=clampi(b->x+sign_i(b->x-player.x)*5,12,WORLD-12);
      b->y=clampi(b->y+sign_i(b->y-player.y)*5,12,WORLD-12);
    }
    b->aiClock++;
  }
}
static void updateShapes(void){
  for(int i=0;i<SHAPE_COUNT;i++){
    Shape*s=&shapes[i];
    if(!s->active){if(s->phase>0)s->phase--;if(s->phase==0)spawnShape(i);continue;}
    if(dist2(player.x,player.y,s->x,s->y)<magnetRange()*magnetRange()){
      int dx=player.x-s->x,dy=player.y-s->y;
      if(abs_i(dx)+abs_i(dy)>4){s->x+=sign_i(dx)*2;s->y+=sign_i(dy)*2;}
    }
    if(dist2(player.x,player.y,s->x,s->y)<210){
      award(s->value);player.streak++;captured++;s->active=0;s->phase=18;
    }
  }
}
static void updateZone(void){
  if(mode!=MODE_CONTROL)return;
  int d=dist2(player.x,player.y,WORLD/2,WORLD/2);
  if(d<15000){zoneProgress=clampi(zoneProgress+1,0,100);if(zoneProgress>=100)zoneOwner=0;}
  for(int i=0;i<BOT_COUNT;i++)if(bots[i].alive&&dist2(bots[i].x,bots[i].y,WORLD/2,WORLD/2)<15000){
    zoneProgress=clampi(zoneProgress-1,0,100);if(zoneProgress==0)zoneOwner=bots[i].team;
  }
}
static void updateGame(eadk_keyboard_state_t k){
  int dx=(down(k,eadk_key_right)?1:0)-(down(k,eadk_key_left)?1:0);
  int dy=(down(k,eadk_key_down)?1:0)-(down(k,eadk_key_up)?1:0);
  if(dx&&dy){dx=dx*3/4;dy=dy*3/4;}
  moveActor(&player,dx,dy,speedStat());
  if(pressed(k,eadk_key_one)&&player.points>0&&player.skill[0]<7){player.skill[0]++;player.points--;}
  if(pressed(k,eadk_key_two)&&player.points>0&&player.skill[1]<7){player.skill[1]++;player.points--;}
  if(pressed(k,eadk_key_three)&&player.points>0&&player.skill[2]<7){player.skill[2]++;player.points--;}
  if(pressed(k,eadk_key_four)&&player.points>0&&player.skill[3]<7){player.skill[3]++;player.points--;}
  if(pressed(k,eadk_key_five)&&player.points>0&&player.skill[4]<7){player.skill[4]++;player.points--;}
  if(pressed(k,eadk_key_six)&&player.points>0&&player.skill[5]<7){player.skill[5]++;player.points--;}
  if(pressed(k,eadk_key_seven)&&player.points>0&&player.skill[6]<7){player.skill[6]++;player.points--;}
  if(pressed(k,eadk_key_eight)&&player.points>0&&player.skill[7]<7){player.skill[7]++;player.points--;}
  updateBots();updateShapes();updateZone();frameNo++;
  if(frameNo%50==0){elapsed++;if(player.skill[4]>0&&player.streak>0)player.streak=clampi(player.streak+1,0,99);}
}
static void drawShape(const Shape*s,int cx,int cy){
  if(!s->active)return;int x=s->x-cx,y=s->y-cy;if(x<-12||x>SW+12||y<18||y>SH-24)return;
  Color c=s->type==SH_RARE?CYAN:(s->type==SH_PENTAGON?PURPLE:(s->type==SH_TRIANGLE?RED:YELLOW));
  int pulse=(s->phase/10)&1;
  if(s->type==SH_SQUARE){rect(x-5,y-5,11,11,c);rect(x-3,y-3,7,7,WHITE);}
  else if(s->type==SH_TRIANGLE){rect(x-2,y-7,5,14,c);rect(x-5,y+1,11,4,c);rect(x-1,y-4,3,7,WHITE);}
  else {rect(x-7,y-4,15,9,c);rect(x-4,y-7,9,15,c);rect(x-2,y-2,5,5,WHITE);}
  if(s->type==SH_RARE&&pulse)outline(x-9,y-9,19,19,CYAN);
}
static void drawActor(const Actor*a,int x,int y,bool isPlayer){
  Color c=isPlayer?BLUE:teamColor(a->team);
  rect(x-7,y-8,15,16,DARK);rect(x-6,y-7,13,14,c);
  rect(x-3,y-4,7,8,WHITE);rect(x-2,y-2,5,4,c);
  if(!isPlayer){rect(x-8,y-12,17,2,DARK);rect(x-7,y-11,15,1,GREEN);}
  else {rect(x-9,y+9,19,2,CYAN);}
}
static void drawMiniMap(void){
  rect(270,23,43,43,PANEL);outline(270,23,43,43,LINE);
  for(int i=0;i<BOT_COUNT;i++)if(bots[i].alive){int x=271+bots[i].x*41/WORLD,y=24+bots[i].y*41/WORLD;rect(x,y,2,2,teamColor(bots[i].team));}
  rect(271+player.x*41/WORLD,24+player.y*41/WORLD,3,3,CYAN);
}
static void drawStats(void){
  rect(4,23,91,100,PANEL);outline(4,23,91,100,LINE);
  for(int i=0;i<8;i++){int y=27+i*11;label(skillNames[i],7,y,MUTED,PANEL);bar(64,y+2,26,6,player.skill[i],7,BLUE);}
}
static void drawTop(void){
  rect(235,73,79,59,PANEL);outline(235,73,79,59,LINE);label("TOP SCORES",241,77,CYAN,PANEL);
  int shown=0,used[BOT_COUNT]={0};
  for(int rank=0;rank<3;rank++){
    int best=-1;
    for(int i=0;i<BOT_COUNT;i++)if(!used[i]&&bots[i].alive&&(best<0||bots[i].score>bots[best].score))best=i;
    if(best>=0){used[best]=1;char b[18];snprintf(b,sizeof(b),"BOT %02d %d",best+1,bots[best].score);label(b,241,91+rank*11,teamColor(bots[best].team),PANEL);shown++;}
  }
  if(!shown)label("FIND SHAPES",241,96,MUTED,PANEL);
}
static void drawHud(void){
  rect(0,0,SW,17,PANEL);label("SHAPE ARENA",5,3,CYAN,PANEL);
  char b[30];snprintf(b,sizeof(b),"LV %02d  %s",player.level,roleNames[player.role]);label(b,102,3,WHITE,PANEL);
  label(modeNames[mode],250,3,MUTED,PANEL);
  rect(0,218,SW,22,PANEL);label("XP",5,225,MUTED,PANEL);bar(22,224,91,8,player.xp,xpNeed(player.level),YELLOW);
  label("PTS",121,225,MUTED,PANEL);snprintf(b,sizeof(b),"%02d",player.points);label(b,145,225,WHITE,PANEL);
  snprintf(b,sizeof(b),"SCORE %d",player.score);label(b,190,225,WHITE,PANEL);
}
static void drawArena(void){
  rect(0,0,SW,SH,BG);
  int cx=clampi(player.x-SW/2,0,WORLD-SW),cy=clampi(player.y-105,0,WORLD-210);
  for(int x=-(cx%24);x<SW;x+=24)rect(x,18,1,199,GRID);
  for(int y=18-(cy%24);y<218;y+=24)rect(0,y,SW,1,GRID);
  if(mode==MODE_MAZE){for(int x=130-(cx%180);x<SW;x+=180){rect(x,42,7,55,LINE);rect(x,135,7,52,LINE);}}
  if(mode==MODE_CONTROL){int zx=WORLD/2-cx,zy=WORLD/2-cy;outline(zx-20,zy-20,41,41,zoneOwner==0?GREEN:LINE);rect(zx-2,zy-2,5,5,YELLOW);}
  for(int i=0;i<SHAPE_COUNT;i++)drawShape(&shapes[i],cx,cy);
  for(int i=0;i<BOT_COUNT;i++)if(bots[i].alive)drawActor(&bots[i],bots[i].x-cx,bots[i].y-cy,false);
  drawActor(&player,player.x-cx,player.y-cy,true);
  drawMiniMap();drawStats();drawTop();drawHud();
}
static void drawMenu(void){
  rect(0,0,SW,SH,BG);
  for(int x=0;x<SW;x+=24)rect(x,0,1,SH,GRID);
  for(int y=0;y<SH;y+=24)rect(0,y,SW,1,GRID);
  heading("SHAPE ARENA",72,26,CYAN,BG);label("ULTIMATE  /  NUMWORKS EDITION",65,53,MUTED,BG);
  for(int i=0;i<8;i++){int x=35+(i%4)*82,y=91+(i/4)*34;Color c=i%4==0?YELLOW:(i%4==1?RED:(i%4==2?PURPLE:CYAN));rect(x,y,13,13,c);rect(x+3,y+3,7,7,WHITE);}
  label("SELECT MODE",111,157,MUTED,BG);
  rect(54,174,212,27,PANEL);outline(54,174,212,27,BLUE);label(modeNames[menuMode],103,183,WHITE,PANEL);
  label("<  LEFT / RIGHT  >",95,207,MUTED,BG);label("OK PLAY   |   BACK MENU",81,225,CYAN,BG);
}
static void drawPause(void){
  drawArena();rect(66,75,188,82,PANEL);outline(66,75,188,82,CYAN);
  heading("PAUSED",121,88,CYAN,PANEL);label("OK  RESUME",119,119,WHITE,PANEL);label("BACK  MENU",119,138,MUTED,PANEL);
}
static void drawOver(void){
  rect(0,0,SW,SH,BG);heading("SESSION COMPLETE",66,43,CYAN,BG);
  char b[32];snprintf(b,sizeof(b),"SCORE  %d",player.score);label(b,119,92,WHITE,BG);
  snprintf(b,sizeof(b),"LEVEL  %d",player.level);label(b,123,111,WHITE,BG);
  snprintf(b,sizeof(b),"SHAPES  %d",captured);label(b,116,130,WHITE,BG);
  label("OK  PLAY AGAIN",102,171,CYAN,BG);label("BACK  MENU",111,193,MUTED,BG);
}
static void drawLevel(void){
  rect(0,0,SW,SH,BG);heading("NEW EVOLUTION",79,23,CYAN,BG);
  char b[32];snprintf(b,sizeof(b),"LEVEL %d - CHOOSE ROLE",pendingLevel);label(b,78,52,WHITE,BG);
  for(int i=0;i<3;i++){int idx=(player.role+i+1)%ROLE_COUNT;rect(31,79+i*39,258,30,PANEL);outline(31,79+i*39,258,30,LINE);char n[24];snprintf(n,sizeof(n),"%d   %s",i+1,roleNames[idx]);label(n,49,89+i*39,CYAN,PANEL);}
  label("PRESS 1, 2 OR 3",104,213,MUTED,BG);
}
static void chooseRole(int n){player.role=(player.role+n+1)%ROLE_COUNT;scene=SC_GAME;}
int main(int argc,char*argv[]){
  (void)argc;(void)argv;lastKeys=0;scene=SC_MENU;
  for(;;){
    eadk_keyboard_state_t k=eadk_keyboard_scan();
    if(scene==SC_MENU){
      if(pressed(k,eadk_key_left))menuMode=(menuMode+MODE_COUNT-1)%MODE_COUNT;
      if(pressed(k,eadk_key_right))menuMode=(menuMode+1)%MODE_COUNT;
      if(pressed(k,eadk_key_ok)){mode=menuMode;resetGame();}
      drawMenu();
    }else if(scene==SC_GAME){
      if(pressed(k,eadk_key_back))scene=SC_PAUSE;
      else {updateGame(k);if(scene==SC_GAME)drawArena();}
    }else if(scene==SC_PAUSE){
      drawPause();if(pressed(k,eadk_key_ok))scene=SC_GAME;if(pressed(k,eadk_key_back))scene=SC_MENU;
    }else if(scene==SC_OVER){
      drawOver();if(pressed(k,eadk_key_ok))resetGame();if(pressed(k,eadk_key_back))scene=SC_MENU;
    }else if(scene==SC_LEVEL){
      drawLevel();if(pressed(k,eadk_key_one))chooseRole(0);if(pressed(k,eadk_key_two))chooseRole(1);if(pressed(k,eadk_key_three))chooseRole(2);
    }
    lastKeys=(int)k;
    eadk_timing_msleep(FRAME_MS);
  }
  return 0;
}
