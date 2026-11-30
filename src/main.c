#include <eadk.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* DIEP.IO - NumWorks N0120
 * Native EADK C implementation. Fixed-size pools, integer-only simulation,
 * clipped immediate-mode rendering and a fixed 20 ms frame cadence.
 */
const char eadk_app_name[] __attribute__((section(".rodata.eadk_app_name"))) = "Diep.io";
const uint32_t eadk_api_level __attribute__((section(".rodata.eadk_api_level"))) = 0;

#define SW 320
#define SH 240
#define WORLD 1800
#define BOT_N 14
#define SHAPE_N 56
#define BULLET_N 88
#define TRAP_N 12
#define MAX_LEVEL 45
#define FRAME_MS 20
#define PI2 6.2831853f

typedef uint16_t Color;
#define RGB(r,g,b) ((Color)((((r)&248)<<8)|(((g)&252)<<3)|((b)>>3)))
#define BG RGB(12,17,29)
#define GRID RGB(25,34,51)
#define PANEL RGB(20,29,46)
#define WHITE RGB(239,245,255)
#define MUTED RGB(139,157,181)
#define BLUE RGB(48,151,255)
#define CYAN RGB(55,220,220)
#define RED RGB(244,82,99)
#define GREEN RGB(75,211,137)
#define YELLOW RGB(255,207,75)
#define PURPLE RGB(173,125,255)
#define ORANGE RGB(255,148,69)
#define DARK RGB(5,8,15)
#define LINE RGB(63,82,111)

enum { M_FFA, M_DUO, M_SQUAD, M_DOM, M_MAZE, M_SANDBOX, M_BOSS_RUSH, M_HARDCORE, M_COUNT };
enum { C_BASIC, C_TWIN, C_SNIPER, C_MACHINE, C_FLANK, C_TRIPLE, C_DESTROYER, C_OVERSEER, C_OCTO, C_QUAD, C_ASSASSIN, C_HUNTER, C_GUNNER, C_BOOSTER, C_FIGHTER, C_PENTA, C_TRIPLET, C_ANNIHILATOR, C_TRAPPER, C_OVERLORD, C_NECROMANCER, C_FACTORY, C_PREDATOR, C_STREAMLINER, C_COUNT };
enum { S_REGEN, S_MAXHP, S_BODY, S_BULLET_SPEED, S_PEN, S_DAMAGE, S_RELOAD, S_MOVE, S_COUNT };
enum { SH_SQUARE, SH_TRIANGLE, SH_PENTAGON, SH_ALPHA };
enum { SC_MENU, SC_PLAY, SC_PAUSE, SC_CLASS, SC_OVER };

typedef struct { int x,y,hp,maxhp,type,active,respawn; } Shape;
typedef struct { int x,y,vx,vy,hp,maxhp,team,level,score,alive,respawn,cls,ai,fire,flash; } Tank;
typedef struct { int x,y,vx,vy,damage,life,owner,team,active,penetration; } Bullet;
typedef struct { int x,y,cooldown; } Drone;
typedef struct { int x,y,hp,maxhp,active,phase,fire,flash; } Boss;
typedef struct { int x,y,life,damage,team,active; } Trap;
typedef struct { int x,y,vx,vy,life,active; Color color; } Particle;

static Tank player, bots[BOT_N];
static Shape shapes[SHAPE_N];
static Bullet bullets[BULLET_N];
static Drone drones[4];
static Boss boss;
static Trap traps[TRAP_N];
static Particle particles[36];
static int bossKills=0, kills=0, deaths=0, shapesDestroyed=0, shotsFired=0, damageDealt=0, damageTaken=0, matchFrames=0;
static int scene=SC_MENU, mode=M_FFA, menuMode=0, frameNo=0;
static int cls=C_BASIC, pendingClass=0, level=1, xp=0, score=0, points=0;
static int stats[S_COUNT]={0}, hp=100, maxhp=100, invuln=0, streak=0;
static int cameraX=0,cameraY=0,zone=0,zoneOwner=-1;
static int fireAuto=1;
static uint64_t lastKeys=0;
static uint32_t rng=0xA341316Cu;
static const char *modeNames[M_COUNT]={"FFA","2 TEAMS","4 TEAMS","DOMINATION","MAZE","SANDBOX","BOSS RUSH","HARDCORE"};
static const char *classNames[C_COUNT]={"TANK","TWIN","SNIPER","MACHINE GUN","FLANK GUARD","TRIPLE SHOT","DESTROYER","OVERSEER","OCTO TANK","QUAD TANK","ASSASSIN","HUNTER","GUNNER","BOOSTER","FIGHTER","PENTA SHOT","TRIPLET","ANNIHILATOR","TRAPPER","OVERLORD","NECROMANCER","FACTORY","PREDATOR","STREAMLINER"};
static const char *statNames[S_COUNT]={"REGEN","MAX HP","BODY DMG","BULLET SPD","BULLET PEN","BULLET DMG","RELOAD","MOVE SPD"};
static const Color teamColors[4]={BLUE,RED,GREEN,PURPLE};

static int rnd(int n){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return n>0?(int)(rng%(uint32_t)n):0;}
static int clampi(int v,int lo,int hi){return v<lo?lo:(v>hi?hi:v);}
static int absi(int v){return v<0?-v:v;}
static int signi(int v){return v<0?-1:(v>0?1:0);}
static int dist2(int x,int y,int a,int b){int dx=x-a,dy=y-b;return dx*dx+dy*dy;}
static bool down(eadk_keyboard_state_t k,eadk_key_t key){return eadk_keyboard_key_down(k,key);}
static bool pressed(eadk_keyboard_state_t k,eadk_key_t key){return down(k,key)&&!(lastKeys&((uint64_t)1<<(unsigned)key));}
static Color teamColor(int t){return teamColors[t&3];}
static void rect(int x,int y,int w,int h,Color c){
  if(x<0){w+=x;x=0;} if(y<0){h+=y;y=0;}
  if(x+w>SW)w=SW-x;
  if(y+h>SH)h=SH-y;
  if(w>0&&h>0)eadk_display_push_rect_uniform((eadk_rect_t){(uint16_t)x,(uint16_t)y,(uint16_t)w,(uint16_t)h},c);
}
static void outline(int x,int y,int w,int h,Color c){rect(x,y,w,1,c);rect(x,y+h-1,w,1,c);rect(x,y,1,h,c);rect(x+w-1,y,1,h,c);}
static void label(const char*s,int x,int y,Color fg,Color bg){eadk_display_draw_string(s,(eadk_point_t){(uint16_t)x,(uint16_t)y},false,fg,bg);}
static void heading(const char*s,int x,int y,Color fg,Color bg){eadk_display_draw_string(s,(eadk_point_t){(uint16_t)x,(uint16_t)y},true,fg,bg);}
static void bar(int x,int y,int w,int h,int v,int m,Color c){rect(x,y,w,h,DARK);if(m>0&&v>0)rect(x+1,y+1,(w-2)*clampi(v,0,m)/m,h-2,c);}
static int xpNeed(int l){return 35+l*l*3;}
static int classDamage(int c){static const int d[C_COUNT]={10,8,17,6,9,8,27,7,6,7,16,15,8,9,9,7,8,31,9,7,8,8,18,8};return d[c];}
static int classReload(int c){static const int r[C_COUNT]={13,15,28,5,14,15,36,16,19,17,27,24,7,13,12,15,14,40,18,12,17,16,30,4};return r[c];}
static int classSpeed(int c){static const int s[C_COUNT]={6,6,5,6,6,5,4,5,5,5,5,5,6,7,7,5,5,4,5,5,5,5,5,6};return s[c];}
static int classChoices(int out[3]){
  static const int tree[C_COUNT][3]={
    {C_TWIN,C_SNIPER,C_MACHINE},
    {C_TRIPLE,C_QUAD,C_FLANK},
    {C_ASSASSIN,C_HUNTER,C_TRAPPER},
    {C_GUNNER,C_DESTROYER,C_HUNTER},
    {C_BOOSTER,C_FIGHTER,C_OCTO},
    {C_TRIPLET,C_PENTA,C_OCTO},
    {C_ANNIHILATOR,C_GUNNER,C_BOOSTER},
    {C_OVERLORD,C_NECROMANCER,C_FACTORY},
    {C_PENTA,C_FIGHTER,C_BOOSTER},
    {C_OCTO,C_PENTA,C_TRIPLET},
    {C_ASSASSIN,C_HUNTER,C_ANNIHILATOR},
    {C_HUNTER,C_ASSASSIN,C_PENTA},
    {C_GUNNER,C_DESTROYER,C_ANNIHILATOR},
    {C_BOOSTER,C_FIGHTER,C_OCTO},
    {C_FIGHTER,C_BOOSTER,C_TRIPLET},
    {C_PENTA,C_TRIPLET,C_OCTO},
    {C_TRIPLET,C_PENTA,C_OCTO},
    {C_ANNIHILATOR,C_DESTROYER,C_GUNNER},
    {C_TRAPPER,C_PREDATOR,C_STREAMLINER},
    {C_OVERLORD,C_NECROMANCER,C_FACTORY},
    {C_NECROMANCER,C_FACTORY,C_OVERLORD},
    {C_FACTORY,C_OVERLORD,C_NECROMANCER},
    {C_PREDATOR,C_ASSASSIN,C_HUNTER},
    {C_STREAMLINER,C_GUNNER,C_HUNTER}
  };
  for(int i=0;i<3;i++)out[i]=tree[cls][i];
  return 3;
}
static int teamCount(void){return mode==M_DUO?2:((mode==M_SQUAD||mode==M_DOM)?4:1);}
static bool isFriendly(int t){return mode!=M_FFA&&mode!=M_MAZE&&mode!=M_SANDBOX&&mode!=M_BOSS_RUSH&&mode!=M_HARDCORE&&t==player.team;}
static bool hostileTeams(int a,int b){return mode==M_FFA||mode==M_MAZE||mode==M_SANDBOX||mode==M_BOSS_RUSH||mode==M_HARDCORE||a!=b;}
static int mazeGapV(int wall){return 150+(wall*173)%1450;}
static int mazeGapH(int wall){return 140+(wall*239)%1520;}
static bool mazeBlocked(int x,int y,int radius){
  if(mode!=M_MAZE)return false;
  for(int wx=300;wx<WORLD;wx+=300){
    int gap=mazeGapV(wx/300);
    if(absi(x-wx)<radius+8 && (y<gap-65||y>gap+65))return true;
  }
  for(int wy=300;wy<WORLD;wy+=300){
    int gap=mazeGapH(wy/300);
    if(absi(y-wy)<radius+8 && (x<gap-65||x>gap+65))return true;
  }
  return false;
}
static void drawMazeWalls(void){
  if(mode!=M_MAZE)return;
  for(int wx=300;wx<WORLD;wx+=300){
    int sx=wx-cameraX,g=mazeGapV(wx/300)-cameraY;
    rect(sx-8,18,16,g-65-18,LINE);
    rect(sx-8,g+65,16,218-(g+65),LINE);
  }
  for(int wy=300;wy<WORLD;wy+=300){
    int sy=wy-cameraY,g=mazeGapH(wy/300)-cameraX;
    rect(0,sy-8,g-65,16,LINE);
    rect(g+65,sy-8,SW-(g+65),16,LINE);
  }
}
static void giveXP(int v){
  xp+=v;score+=v;
  while(level<MAX_LEVEL&&xp>=xpNeed(level)){
    xp-=xpNeed(level);level++;points++;
    if(level==15||level==30||level==45){scene=SC_CLASS;pendingClass=level;break;}
  }
}
static void botAward(int i,int amount){
  if(i<0||i>=BOT_N)return;
  Tank*b=&bots[i];b->score+=amount;
  while(b->level<MAX_LEVEL&&b->score>=b->level*b->level*5){
    b->score-=b->level*b->level*5;b->level++;b->maxhp+=3;b->hp=clampi(b->hp+3,0,b->maxhp);
  }
}
static void spawnShape(int i){
  Shape*s=&shapes[i];int q=rnd(100);
  s->type=q<2?SH_ALPHA:(q<18?SH_PENTAGON:(q<48?SH_TRIANGLE:SH_SQUARE));
  s->maxhp=s->type==SH_ALPHA?220:(s->type==SH_PENTAGON?90:(s->type==SH_TRIANGLE?34:15));
  s->hp=s->maxhp;s->x=30+rnd(WORLD-60);s->y=30+rnd(WORLD-60);s->active=1;s->respawn=0;
}
static void spawnTank(Tank*t,int bot){
  t->x=40+rnd(WORLD-80);t->y=40+rnd(WORLD-80);t->vx=t->vy=0;
  t->team=bot?(teamCount()>1?(bot-1)%teamCount():bot%4):0;
  int roll=rnd(100);t->level=bot?(roll<25?1+rnd(6):(roll<85?7+rnd(14):21+rnd(15))):level;
  if(bot&&mode==M_HARDCORE)t->level=clampi(t->level+8,1,MAX_LEVEL);
  t->score=0;t->alive=1;t->respawn=0;
  t->cls=bot?rnd(C_COUNT):cls;t->ai=bot?bot%5:0;t->fire=rnd(30);t->flash=0;
  t->maxhp=100+t->level*3+(bot&&mode==M_HARDCORE?70:0);t->hp=t->maxhp;
}
static void resetGame(void){
  memset(bullets,0,sizeof(bullets));memset(drones,0,sizeof(drones));memset(traps,0,sizeof(traps));memset(particles,0,sizeof(particles));memset(stats,0,sizeof(stats));memset(&boss,0,sizeof(boss));
  bossKills=kills=deaths=shapesDestroyed=shotsFired=damageDealt=damageTaken=matchFrames=0;
  level=1;xp=score=points=streak=0;maxhp=100;hp=maxhp;invuln=0;cls=C_BASIC;
  spawnTank(&player,0);
  for(int i=0;i<4;i++){drones[i].x=player.x+(i-1)*12;drones[i].y=player.y+(i%2?12:-12);drones[i].cooldown=8+i*3;}
  for(int i=0;i<BOT_N;i++)spawnTank(&bots[i],i+1);
  for(int i=0;i<SHAPE_N;i++)spawnShape(i);
  zone=0;zoneOwner=-1;frameNo=0;scene=SC_PLAY;
}
static void moveTank(Tank*t,int dx,int dy,int speed){
  if(dx&&dy){dx=dx*3/4;dy=dy*3/4;}
  t->vx=(t->vx*2+dx*speed)/3;t->vy=(t->vy*2+dy*speed)/3;
  int nx=clampi(t->x+t->vx,12,WORLD-12),ny=clampi(t->y+t->vy,12,WORLD-12);
  if(!mazeBlocked(nx,t->y,10))t->x=nx;else t->vx=0;
  if(!mazeBlocked(t->x,ny,10))t->y=ny;else t->vy=0;
}
static void addBullet(int x,int y,int vx,int vy,int owner,int team,int dmg,int pen){
  for(int i=0;i<BULLET_N;i++)if(!bullets[i].active){
    Bullet*b=&bullets[i];b->x=x;b->y=y;b->vx=vx;b->vy=vy;b->owner=owner;b->team=team;
    b->damage=dmg;b->life=48+stats[S_BULLET_SPEED]*3;b->penetration=pen;b->active=1;return;
  }
}
static void deployTrap(int x,int y,int team);
static void makeBurst(int x,int y,Color c){
  for(int n=0;n<12;n++)for(int i=0;i<36;i++)if(!particles[i].active){
    Particle*p=&particles[i];p->x=x;p->y=y;p->vx=rnd(9)-4;p->vy=rnd(9)-4;p->life=12+rnd(10);p->color=c;p->active=1;break;
  }
}
static void updateParticles(void){
  for(int i=0;i<36;i++)if(particles[i].active){Particle*p=&particles[i];p->x+=p->vx;p->y+=p->vy;p->vx=p->vx*7/8;p->vy=p->vy*7/8;if(--p->life<=0)p->active=0;}
}
static void drawParticles(void){
  for(int i=0;i<36;i++)if(particles[i].active){int x=particles[i].x-cameraX,y=particles[i].y-cameraY;if(x>=0&&x<SW&&y>=18&&y<218)rect(x-1,y-1,3,3,particles[i].color);}
}
static void shootTank(Tank*t,int owner,int dx,int dy){
  int speed=3+stats[S_BULLET_SPEED]/2;
  if(owner<0)speed=3+t->level/8;
  int norm=absi(dx)+absi(dy);if(norm<1)return;
  int vx=dx*speed/norm,vy=dy*speed/norm;
  int dmg=classDamage(t->cls)+(owner>=0?stats[S_DAMAGE]*3:t->level/3);
  int pen=1+(owner>=0?stats[S_PEN]/2:t->level/12);
  int x=t->x+dx*12/norm,y=t->y+dy*12/norm;
  if(t->cls==C_TWIN||t->cls==C_TRIPLE||t->cls==C_OCTO||t->cls==C_FLANK||t->cls==C_QUAD||t->cls==C_PENTA||t->cls==C_TRIPLET||t->cls==C_FIGHTER||t->cls==C_BOOSTER||t->cls==C_STREAMLINER){
    addBullet(x,y,vx,vy,owner,t->team,dmg,pen);
    if(t->cls==C_TWIN||t->cls==C_TRIPLE||t->cls==C_OCTO||t->cls==C_QUAD||t->cls==C_PENTA||t->cls==C_TRIPLET||t->cls==C_FIGHTER||t->cls==C_BOOSTER||t->cls==C_STREAMLINER){
      addBullet(x+(-vy),y+vx,vx,vy,owner,t->team,dmg,pen);
      if(t->cls==C_TRIPLE||t->cls==C_OCTO||t->cls==C_PENTA||t->cls==C_TRIPLET||t->cls==C_FIGHTER)addBullet(x+vy,y-vx,vx,vy,owner,t->team,dmg,pen);
      if(t->cls==C_QUAD||t->cls==C_OCTO||t->cls==C_PENTA){addBullet(x+vx,y+vy,-vy,vx,owner,t->team,dmg,pen);addBullet(x-vx,y-vy,vy,-vx,owner,t->team,dmg,pen);}
      if(t->cls==C_TRIPLET){addBullet(x-vy*2,y+vx*2,vx,vy,owner,t->team,dmg,pen);addBullet(x+vy*2,y-vx*2,vx,vy,owner,t->team,dmg,pen);}
      if(t->cls==C_OCTO){addBullet(x+vx,y+vy,-vy,vx,owner,t->team,dmg,pen);addBullet(x-vx,y-vy,vy,-vx,owner,t->team,dmg,pen);}
    }
    if(t->cls==C_FLANK)addBullet(x-vx,y-vy,-vx,-vy,owner,t->team,dmg,pen);
  }else if(t->cls==C_DESTROYER||t->cls==C_ANNIHILATOR){
    addBullet(x,y,vx*2,vy*2,owner,t->team,dmg*2,pen+2);
  }else if(t->cls==C_OVERSEER||t->cls==C_OVERLORD||t->cls==C_NECROMANCER||t->cls==C_FACTORY){
    if(owner>=0)return;
    addBullet(x,y,vx,vy,owner,t->team,dmg/2,pen);
    addBullet(x-vy*3,y+vx*3,vx,vy,owner,t->team,dmg/2,pen);
  }else if(t->cls==C_TRAPPER){
    if(owner>=0)deployTrap(t->x+dx*18/norm,t->y+dy*18/norm,t->team);
    addBullet(x,y,vx/2,vy/2,owner,t->team,dmg,pen);
  }else if(t->cls==C_ASSASSIN||t->cls==C_HUNTER){addBullet(x,y,vx*2,vy*2,owner,t->team,dmg+5,pen+1);}
  else if(t->cls==C_GUNNER){addBullet(x,y,vx,vy,owner,t->team,dmg,pen);addBullet(x-vy*2,y+vx*2,vx,vy,owner,t->team,dmg,pen);}
  else addBullet(x,y,vx,vy,owner,t->team,dmg,pen);
}
static void firePlayer(eadk_keyboard_state_t k){
  int dx=0,dy=0;
  if(down(k,eadk_key_left))dx=-1;
  if(down(k,eadk_key_right))dx=1;
  if(down(k,eadk_key_up))dy=-1;
  if(down(k,eadk_key_down))dy=1;
  if(dx==0&&dy==0){
    int best=0x7fffffff,tx=player.x+1,ty=player.y;
    for(int i=0;i<BOT_N;i++)if(bots[i].alive&&hostileTeams(player.team,bots[i].team)){
      int d=dist2(player.x,player.y,bots[i].x,bots[i].y);
      if(d<best){best=d;tx=bots[i].x;ty=bots[i].y;}
    }
    dx=tx-player.x;dy=ty-player.y;
    if(best==0x7fffffff){dx=1;dy=0;}
  }
  static int cooldown=0;if(cooldown>0)cooldown--;
  if((fireAuto||down(k,eadk_key_ok))&&cooldown==0){
    shootTank(&player,0,dx,dy);shotsFired++;cooldown=classReload(cls)-stats[S_RELOAD];if(cooldown<2)cooldown=2;
  }
}
static void damagePlayer(int dmg){
  if(invuln>0||mode==M_SANDBOX)return;
  hp-=dmg;invuln=18;streak=0;
  if(hp<=0){hp=0;player.alive=0;deaths++;scene=SC_OVER;}
}
static void updateBots(void){
  for(int i=0;i<BOT_N;i++){
    Tank*b=&bots[i];
    if(!b->alive){if(b->respawn>0)b->respawn--;else spawnTank(b,i+1);continue;}
    if(b->flash>0)b->flash--;
    int tx=b->x,ty=b->y,best=0x7fffffff,target=-1;
    if(mode!=M_SANDBOX&&mode!=M_MAZE&&player.alive&&hostileTeams(b->team,player.team)){
      best=dist2(b->x,b->y,player.x,player.y);tx=player.x;ty=player.y;target=-1;
    }
    if(mode!=M_SANDBOX&&mode!=M_MAZE){
      for(int j=0;j<BOT_N;j++)if(j!=i&&bots[j].alive&&hostileTeams(b->team,bots[j].team)){
        int d=dist2(b->x,b->y,bots[j].x,bots[j].y);
        if(d<best){best=d;tx=bots[j].x;ty=bots[j].y;target=j;}
      }
    }
    if(mode==M_SANDBOX||mode==M_MAZE||best>360000){
      int shapeTarget=-1,shapeBest=0x7fffffff;
      for(int sh=0;sh<SHAPE_N;sh++)if(shapes[sh].active){
        int sd=dist2(b->x,b->y,shapes[sh].x,shapes[sh].y);
        if(sd<shapeBest){shapeBest=sd;shapeTarget=sh;}
      }
      if(shapeTarget>=0){tx=shapes[shapeTarget].x;ty=shapes[shapeTarget].y;best=shapeBest;target=-3;}
      else {tx=180+(i%4)*430;ty=180+(i%3)*510;best=dist2(b->x,b->y,tx,ty);target=-2;}
    }
    int dx=tx-b->x,dy=ty-b->y;
    if(b->hp<b->maxhp/3&&target>=-1){dx=-dx;dy=-dy;}
    else if((b->ai==0||b->cls==C_SNIPER||b->cls==C_PREDATOR)&&best<150000){dx=-dx;dy=-dy;}
    else if((b->cls==C_DESTROYER||b->cls==C_ANNIHILATOR)&&best>65000){dx*=2;dy*=2;}
    if(b->ai==2){dx+=((frameNo+i*17)%90)-45;dy+=((frameNo*2+i*11)%90)-45;}
    if(b->ai==3&&best<90000){dx=tx-b->x;dy=ty-b->y;}
    int n=absi(dx)+absi(dy),mx=0,my=0;
    if(n>0){mx=signi(dx);my=signi(dy);}
    if(b->ai==4){int z=mx;mx=-my;my=z;}
    moveTank(b,mx,my,2+b->level/12);
    if(target!=-2&&best<490000&&mode!=M_SANDBOX&&mode!=M_MAZE){
      if(b->fire<=0){shootTank(b,-(i+1),tx-b->x,ty-b->y);b->fire=classReload(b->cls)+8-rnd(7);}
      else b->fire--;
    }else if(b->fire>0)b->fire--;
    if(b->hp<b->maxhp&&frameNo%35==0)b->hp++;
  }
}
static void deployTrap(int x,int y,int team){
  for(int i=0;i<TRAP_N;i++)if(!traps[i].active){traps[i].x=x;traps[i].y=y;traps[i].life=500;traps[i].damage=12;traps[i].team=team;traps[i].active=1;return;}
}
static void updateTraps(void){
  for(int i=0;i<TRAP_N;i++)if(traps[i].active){Trap*t=&traps[i];if(--t->life<=0){t->active=0;continue;}
    for(int j=0;j<BOT_N;j++)if(bots[j].alive&&hostileTeams(t->team,bots[j].team)&&dist2(t->x,t->y,bots[j].x,bots[j].y)<400){bots[j].hp-=t->damage;if(bots[j].hp<=0){bots[j].alive=0;bots[j].respawn=50;giveXP(40+bots[j].level*3);kills++;}t->active=0;break;}
  }
}
static void drawTraps(void){for(int i=0;i<TRAP_N;i++)if(traps[i].active){int x=traps[i].x-cameraX,y=traps[i].y-cameraY;if(x>=0&&x<SW&&y>=18&&y<218){rect(x-5,y-5,11,11,ORANGE);outline(x-6,y-6,13,13,YELLOW);}}}
static void updateDrones(void){
  static const int ox[4]={0,18,0,-18},oy[4]={-18,0,18,0};
  if(cls!=C_OVERSEER&&cls!=C_OVERLORD&&cls!=C_NECROMANCER&&cls!=C_FACTORY)return;
  for(int i=0;i<4;i++){
    Drone*d=&drones[i];
    int tx=player.x+ox[(i+frameNo/7)%4],ty=player.y+oy[(i+frameNo/7)%4];
    int best=0x7fffffff,target=-1;
    for(int j=0;j<BOT_N;j++)if(bots[j].alive&&hostileTeams(player.team,bots[j].team)){
      int px=d->x?d->x:tx,py=d->y?d->y:ty;
      int dist=dist2(px,py,bots[j].x,bots[j].y);
      if(dist<best){best=dist;target=j;}
    }
    if(target>=0&&best<250000){
      tx=bots[target].x;ty=bots[target].y;
      int dx=tx-d->x,dy=ty-d->y,n=absi(dx)+absi(dy);
      if(n>0){d->x+=dx*3/n;d->y+=dy*3/n;}
      if(d->cooldown>0)d->cooldown--;
      else{
        addBullet(d->x,d->y,signi(dx)*4,signi(dy)*4,0,player.team,7+stats[S_DAMAGE],1+stats[S_PEN]/3);
        d->cooldown=22-stats[S_RELOAD];if(d->cooldown<5)d->cooldown=5;
      }
    }else{
      d->x+=(tx-d->x)/3;d->y+=(ty-d->y)/3;
      if(d->cooldown>0)d->cooldown--;
    }
  }
}
static void drawDrones(void){
  if(cls!=C_OVERSEER&&cls!=C_OVERLORD&&cls!=C_NECROMANCER&&cls!=C_FACTORY)return;
  for(int i=0;i<4;i++){
    int x=drones[i].x-cameraX,y=drones[i].y-cameraY;
    if(x>=0&&x<SW&&y>=18&&y<218){rect(x-4,y-4,9,9,PURPLE);rect(x-2,y-2,5,5,WHITE);}
  }
}
static void updateBoss(void){
  if(!boss.active){if(frameNo>0&&frameNo%(mode==M_BOSS_RUSH?600:1800)==0){boss.active=1;boss.x=clampi(player.x+260,80,WORLD-80);boss.y=clampi(player.y-180,80,WORLD-80);boss.maxhp=boss.hp=900;boss.phase=0;boss.fire=30;boss.flash=0;}return;}
  if(boss.flash>0)boss.flash--;
  int dx=player.x-boss.x,dy=player.y-boss.y,n=absi(dx)+absi(dy);if(n>0){boss.x=clampi(boss.x+signi(dx)*2,30,WORLD-30);boss.y=clampi(boss.y+signi(dy)*2,30,WORLD-30);}
  if(boss.hp<boss.maxhp/3)boss.phase=2;else if(boss.hp<boss.maxhp*2/3)boss.phase=1;else boss.phase=0;
  if(boss.fire>0)boss.fire--;else{boss.fire=boss.phase==2?13:(boss.phase==1?19:28);int vx=signi(dx)*5,vy=signi(dy)*5;if(boss.phase==2){for(int a=-2;a<=2;a++)addBullet(boss.x,boss.y,vx+a*2,vy-a*2,-(BOT_N+1),3,11,2);}else{for(int a=-1;a<=1;a++)addBullet(boss.x,boss.y,vx+a,vy-a,-(BOT_N+1),3,10,2);}}
  if(dist2(player.x,player.y,boss.x,boss.y)<700)damagePlayer(3);
}
static void drawBoss(void){
  if(!boss.active)return;
  int x=boss.x-cameraX,y=boss.y-cameraY;
  if(x<-40||x>SW+40||y<18||y>218)return;
  Color glow=boss.phase==2?RED:(boss.phase==1?ORANGE:YELLOW);
  outline(x-27,y-27,55,55,glow);outline(x-23,y-23,47,47,ORANGE);
  rect(x-19,y-19,39,39,DARK);rect(x-16,y-16,33,33,ORANGE);
  rect(x-11,y-11,23,23,RED);rect(x-6,y-6,13,13,WHITE);rect(x-3,y-3,7,7,DARK);
  rect(x-4,y-25,9,4,YELLOW);rect(x-4,y+21,9,4,YELLOW);
  bar(x-28,y-34,57,5,boss.hp,boss.maxhp,GREEN);
}
static void updateShapes(void){
  for(int i=0;i<SHAPE_N;i++){
    Shape*s=&shapes[i];if(!s->active){if(s->respawn>0)s->respawn--;else spawnShape(i);continue;}
    int d=dist2(player.x,player.y,s->x,s->y);
    int range=30+stats[S_BODY]*4;
    if(d<range*range){
      int dmg=2+stats[S_BODY]*2;
      s->hp-=dmg;player.x=clampi(player.x+signi(player.x-s->x)*2,12,WORLD-12);
      player.y=clampi(player.y+signi(player.y-s->y)*2,12,WORLD-12);
      if(s->hp<=0){makeBurst(s->x,s->y,s->type==SH_ALPHA?CYAN:(s->type==SH_PENTAGON?PURPLE:YELLOW));giveXP(s->type==SH_ALPHA?250:(s->type==SH_PENTAGON?75:(s->type==SH_TRIANGLE?24:9)));s->active=0;s->respawn=55;streak++;shapesDestroyed++;}
    }
    for(int b=0;b<BOT_N;b++)if(bots[b].alive&&dist2(bots[b].x,bots[b].y,s->x,s->y)<625){
      s->hp-=2;if(s->hp<=0){bots[b].score+=s->maxhp;s->active=0;s->respawn=60;break;}
    }
  }
}
static void updateBullets(void){
  for(int i=0;i<BULLET_N;i++){
    Bullet*b=&bullets[i];if(!b->active)continue;
    b->x+=b->vx;b->y+=b->vy;b->life--;
    if(b->life<=0||b->x<0||b->y<0||b->x>WORLD||b->y>WORLD||mazeBlocked(b->x,b->y,2)){b->active=0;continue;}
    int source=b->owner<0?-b->owner-1:-1;
    bool hit=false;
    if(b->owner==0){
      if(boss.active&&dist2(b->x,b->y,boss.x,boss.y)<900){boss.hp-=b->damage;b->penetration--;hit=true;if(boss.hp<=0){makeBurst(boss.x,boss.y,ORANGE);boss.active=0;bossKills++;giveXP(1200);score+=2500;}}
      for(int j=0;j<BOT_N;j++){Tank*t=&bots[j];if(!t->alive||!hostileTeams(b->team,t->team))continue;
        if(dist2(b->x,b->y,t->x,t->y)<190){
          t->hp-=b->damage;t->flash=5;if(b->owner==0)damageDealt+=b->damage;b->penetration--;
          if(t->hp<=0){makeBurst(t->x,t->y,teamColor(t->team));t->alive=0;t->respawn=45;giveXP(35+t->level*3);kills++;}
          hit=true;break;
        }
      }
    }else{
      if(player.alive&&hostileTeams(b->team,player.team)&&dist2(b->x,b->y,player.x,player.y)<180){
        damagePlayer(b->damage);damageTaken+=b->damage;b->penetration--;hit=true;
      }
      for(int j=0;j<BOT_N&&!hit;j++){Tank*t=&bots[j];if(j==source||!t->alive||!hostileTeams(b->team,t->team))continue;
        if(dist2(b->x,b->y,t->x,t->y)<190){
          t->hp-=b->damage;t->flash=5;b->penetration--;
          if(t->hp<=0){t->alive=0;t->respawn=45;if(source>=0)botAward(source,45+t->level*4);}
          hit=true;break;
        }
      }
    }
    if(b->active){
      for(int sh=0;sh<SHAPE_N;sh++)if(shapes[sh].active&&dist2(b->x,b->y,shapes[sh].x,shapes[sh].y)<130){
        int reward=shapes[sh].type==SH_ALPHA?250:(shapes[sh].type==SH_PENTAGON?75:(shapes[sh].type==SH_TRIANGLE?24:9));
        shapes[sh].hp-=b->damage;b->penetration--;hit=true;
        if(shapes[sh].hp<=0){
          if(b->owner==0)giveXP(reward);
          else if(source>=0)botAward(source,reward);
          shapes[sh].active=0;shapes[sh].respawn=55;
        }
        break;
      }
    }
    if(hit&&b->penetration<=0)b->active=0;
  }
}
static void updateContacts(void){
  for(int i=0;i<BOT_N;i++)if(bots[i].alive&&!isFriendly(bots[i].team)&&dist2(player.x,player.y,bots[i].x,bots[i].y)<390){
    int dmg=2+stats[S_BODY]*2;bots[i].hp-=dmg;damagePlayer(2);
    int dx=signi(player.x-bots[i].x),dy=signi(player.y-bots[i].y);
    player.x=clampi(player.x+dx*5,12,WORLD-12);player.y=clampi(player.y+dy*5,12,WORLD-12);
    bots[i].x=clampi(bots[i].x-dx*5,12,WORLD-12);bots[i].y=clampi(bots[i].y-dy*5,12,WORLD-12);
    if(bots[i].hp<=0){bots[i].alive=0;bots[i].respawn=45;giveXP(40+bots[i].level*3);}
  }
  if(invuln>0)invuln--;
  if(frameNo%20==0&&hp<maxhp&&stats[S_REGEN]>0)hp=clampi(hp+stats[S_REGEN],0,maxhp);
}
static void updateDomination(void){
  if(mode!=M_DOM)return;
  int present[4]={0,0,0,0},team=-1,teams=0;
  if(player.alive&&dist2(player.x,player.y,WORLD/2,WORLD/2)<19000)present[player.team&3]++;
  for(int i=0;i<BOT_N;i++)if(bots[i].alive&&dist2(bots[i].x,bots[i].y,WORLD/2,WORLD/2)<19000)present[bots[i].team&3]++;
  for(int i=0;i<4;i++)if(present[i]){team=i;teams++;}
  if(teams==1){
    if(zoneOwner==team)zone=clampi(zone+1,0,100);
    else{
      zone=clampi(zone-2,0,100);
      if(zone==0){zoneOwner=team;zone=1;}
    }
  }else if(teams==0&&zone>0)zone--;
  if(zoneOwner==player.team&&frameNo%20==0)giveXP(2);
}
static void upgrade(int i){if(points>0&&stats[i]<7){stats[i]++;points--;if(i==S_MAXHP){maxhp+=20;hp+=20;}}}
static void updateGame(eadk_keyboard_state_t k){
  int dx=(down(k,eadk_key_right)?1:0)-(down(k,eadk_key_left)?1:0);
  int dy=(down(k,eadk_key_down)?1:0)-(down(k,eadk_key_up)?1:0);
  moveTank(&player,dx,dy,classSpeed(cls)+stats[S_MOVE]/2);
  if(pressed(k,eadk_key_one))upgrade(0);
  if(pressed(k,eadk_key_two))upgrade(1);
  if(pressed(k,eadk_key_three))upgrade(2);
  if(pressed(k,eadk_key_four))upgrade(3);
  if(pressed(k,eadk_key_five))upgrade(4);
  if(pressed(k,eadk_key_six))upgrade(5);
  if(pressed(k,eadk_key_seven))upgrade(6);
  if(pressed(k,eadk_key_eight))upgrade(7);
  if(pressed(k,eadk_key_shift))fireAuto=!fireAuto;
  firePlayer(k);updateBots();updateDrones();updateTraps();updateBoss();updateShapes();updateBullets();updateContacts();updateDomination();updateParticles();matchFrames++;
  if(frameNo%3==0&&mode!=M_SANDBOX){/* passive XP is deliberately slow */}
  frameNo++;
}
static void drawShape(Shape*s){
  if(!s->active)return;
  int x=s->x-cameraX,y=s->y-cameraY;
  if(x<-18||x>SW+18||y<18||y>218)return;
  Color c=s->type==SH_ALPHA?CYAN:(s->type==SH_PENTAGON?PURPLE:(s->type==SH_TRIANGLE?RED:YELLOW));
  if(s->type==SH_SQUARE){
    rect(x-7,y-7,15,15,DARK);rect(x-6,y-6,13,13,c);rect(x-4,y-4,9,9,WHITE);rect(x-3,y-3,7,7,c);
    rect(x-5,y-9,11,2,c);rect(x-5,y+7,11,2,c);
  }else if(s->type==SH_TRIANGLE){
    rect(x-2,y-9,5,3,c);rect(x-4,y-6,9,3,c);rect(x-6,y-3,13,3,c);rect(x-8,y,17,5,c);
    rect(x-4,y-2,9,5,WHITE);rect(x-3,y-1,7,3,c);
  }else{
    rect(x-3,y-9,7,3,c);rect(x-7,y-6,15,4,c);rect(x-9,y-2,19,7,c);rect(x-6,y+5,13,4,c);
    rect(x-3,y-3,7,8,WHITE);rect(x-2,y-2,5,6,c);
    if(s->type==SH_ALPHA){outline(x-11,y-11,23,23,CYAN);rect(x-1,y-13,3,3,WHITE);}
  }
  if(s->hp<s->maxhp)bar(x-8,y+11,17,2,s->hp,s->maxhp,GREEN);
}
static void drawTank(Tank*t,bool me){
  if(!t->alive)return;
  int x=t->x-cameraX,y=t->y-cameraY;
  if(x<-22||x>SW+22||y<15||y>222)return;
  Color c=me?BLUE:teamColor(t->team);
  int tx=me?player.x+1:player.x,ty=me?player.y:t->y;
  int best=0x7fffffff;
  if(me){
    for(int i=0;i<BOT_N;i++)if(bots[i].alive&&hostileTeams(t->team,bots[i].team)){
      int d=dist2(t->x,t->y,bots[i].x,bots[i].y);if(d<best){best=d;tx=bots[i].x;ty=bots[i].y;}
    }
    if(boss.active&&dist2(t->x,t->y,boss.x,boss.y)<best){tx=boss.x;ty=boss.y;}
  }
  int dx=tx-t->x,dy=ty-t->y,bx=absi(dx)>=absi(dy)?signi(dx):0,by=absi(dx)>=absi(dy)?0:signi(dy);
  int length=(t->cls==C_SNIPER||t->cls==C_ASSASSIN||t->cls==C_PREDATOR)?19:14;
  int width=(t->cls==C_DESTROYER||t->cls==C_ANNIHILATOR)?7:5;
  if(t->cls==C_GUNNER||t->cls==C_STREAMLINER)width=3;
  /* barrel with metallic outline and bright inner strip */
  if(bx){rect(x+(bx>0?1:-length),y-width/2,length,width,LINE);rect(x+(bx>0?2:-length+1),y-width/2+1,length-2,width-2,WHITE);}
  else{rect(x-width/2,y+(by>0?1:-length),width,length,LINE);rect(x-width/2+1,y+(by>0?2:-length+1),width-2,length-2,WHITE);}
  if(t->cls==C_TWIN||t->cls==C_GUNNER||t->cls==C_PENTA||t->cls==C_TRIPLET){
    if(bx)rect(x+(bx>0?1:-length),y+5,length,3,LINE);else rect(x+5,y+(by>0?1:-length),3,length,LINE);
  }
  if(t->cls==C_FLANK||t->cls==C_BOOSTER||t->cls==C_FIGHTER){rect(x-12,y-2,7,4,LINE);rect(x+5,y-2,7,4,LINE);}
  if(t->cls==C_OCTO||t->cls==C_PENTA){rect(x-11,y-2,5,4,LINE);rect(x+6,y-2,5,4,LINE);rect(x-2,y-11,4,5,LINE);rect(x-2,y+6,4,5,LINE);}
  /* layered chassis, center hub and team stripe */
  rect(x-10,y-10,21,21,DARK);rect(x-9,y-9,19,19,me?CYAN:WHITE);
  rect(x-8,y-8,17,17,t->flash>0?WHITE:c);rect(x-6,y-6,13,13,WHITE);rect(x-5,y-5,11,11,t->flash>0?c: c);
  rect(x-2,y-2,5,5,WHITE);rect(x-4,y-8,9,2,me?CYAN:WHITE);
  if(me){outline(x-12,y-12,25,25,invuln>0?CYAN:LINE);if(hp<maxhp/3)rect(x-14,y-14,3,3,RED);}
  else{bar(x-9,y-15,19,3,t->hp,t->maxhp,GREEN);rect(x-2,y+11,5,2,t->level>20?PURPLE:(t->level>10?YELLOW:MUTED));}
}
static void drawBullet(Bullet*b){
  if(!b->active)return;
  int x=b->x-cameraX,y=b->y-cameraY;
  Color c=b->owner==0?YELLOW:RED;
  if(absi(b->vx)>=absi(b->vy))rect(x-b->vx/2-1,y-1,5,3,c);else rect(x-1,y-b->vy/2-1,3,5,c);
  rect(x-3,y-3,7,7,DARK);rect(x-2,y-2,5,5,c);rect(x-1,y-1,3,3,WHITE);
}
static void drawMini(void){
  rect(270,23,43,43,PANEL);outline(270,23,43,43,LINE);
  for(int i=0;i<BOT_N;i++)if(bots[i].alive)rect(271+bots[i].x*41/WORLD,24+bots[i].y*41/WORLD,2,2,teamColor(bots[i].team));
  rect(270+player.x*41/WORLD,23+player.y*41/WORLD,3,3,CYAN);
}
static void drawStats(void){
  rect(4,23,91,100,PANEL);outline(4,23,91,100,LINE);
  for(int i=0;i<S_COUNT;i++){int y=26+i*12;label(statNames[i],7,y,MUTED,PANEL);bar(69,y+2,22,6,stats[i],7,BLUE);}
}
static void drawHud(void){
  rect(0,0,SW,17,PANEL);rect(0,16,SW,1,CYAN);label("DIEP.IO",5,3,CYAN,PANEL);
  char b[30];snprintf(b,sizeof(b),"LV %02d %s",level,classNames[cls]);label(b,72,3,WHITE,PANEL);
  label(modeNames[mode],258,3,MUTED,PANEL);
  rect(0,218,SW,22,PANEL);label("HP",5,225,MUTED,PANEL);bar(22,224,70,8,hp,maxhp,GREEN);
  label("XP",98,225,MUTED,PANEL);bar(115,224,73,8,xp,xpNeed(level),YELLOW);
  snprintf(b,sizeof(b),"P:%d",points);label(b,196,225,WHITE,PANEL);
  snprintf(b,sizeof(b),"%d",score);label(b,267,225,CYAN,PANEL);
}
static void drawArena(void){
  rect(0,0,SW,SH,BG);
  cameraX=clampi(player.x-SW/2,0,WORLD-SW);cameraY=clampi(player.y-105,0,WORLD-210);
  for(int x=-(cameraX%24);x<SW;x+=24)rect(x,18,1,200,GRID);
  for(int y=18-(cameraY%24);y<218;y+=24)rect(0,y,SW,1,GRID);
  for(int x=120-(cameraX%120);x<SW;x+=120)rect(x,18,1,200,RGB(18,27,42));
  for(int y=18-(cameraY%120);y<218;y+=120)rect(0,y,SW,1,RGB(18,27,42));
  if(player.x<90||player.y<90||player.x>WORLD-90||player.y>WORLD-90)outline(1,19,SW-2,198,RED);
  drawMazeWalls();
  drawBoss();drawTraps();
  if(mode==M_DOM){int x=WORLD/2-cameraX,y=WORLD/2-cameraY;outline(x-22,y-22,45,45,zoneOwner>=0?teamColor(zoneOwner):LINE);bar(x-17,y+25,35,4,zone,100,CYAN);}
  for(int i=0;i<SHAPE_N;i++)drawShape(&shapes[i]);
  for(int i=0;i<BULLET_N;i++)drawBullet(&bullets[i]);
  for(int i=0;i<BOT_N;i++)drawTank(&bots[i],false);
  drawTank(&player,true);drawDrones();drawParticles();drawMini();drawStats();drawHud();
}
static void drawMenu(void){
  rect(0,0,SW,SH,BG);for(int x=0;x<SW;x+=24)rect(x,0,1,SH,GRID);for(int y=0;y<SH;y+=24)rect(0,y,SW,1,GRID);
  heading("DIEP.IO",117,25,CYAN,BG);label("NUMWORKS N0120 EDITION",86,49,MUTED,BG);
  rect(44,76,232,82,PANEL);outline(44,76,232,82,LINE);
  label("GAME MODE",128,86,MUTED,PANEL);heading(modeNames[menuMode],103,110,WHITE,PANEL);
  label("<  LEFT / RIGHT  >",101,137,CYAN,PANEL);
  label("OK : PLAY",126,177,WHITE,BG);label("SHIFT : AUTO FIRE",100,195,MUTED,BG);
  label("BACK : EXIT",113,220,MUTED,BG);
}
static void drawPause(void){
  drawArena();rect(35,25,250,190,PANEL);outline(35,25,250,190,CYAN);
  heading("PAUSE / LEADERBOARD",78,34,CYAN,PANEL);
  bool used[BOT_N+1]={false};char line[32];
  for(int rank=0;rank<5;rank++){
    int best=-1,bestScore=-1;
    for(int j=0;j<=BOT_N;j++)if(!used[j]){int v=j==0?score:bots[j-1].score;if(v>bestScore){bestScore=v;best=j;}}
    if(best<0)break;used[best]=true;
    snprintf(line,sizeof(line),"%d. %s %d",rank+1,best==0?"YOU":"BOT",bestScore);
    label(line,75,58+rank*20,best==0?CYAN:WHITE,PANEL);
  }
  label("OK : RESUME",112,169,GREEN,PANEL);label("BACK : MENU",112,190,MUTED,PANEL);
}
static void drawClass(void){
  rect(0,0,SW,SH,BG);heading("TANK EVOLUTION",82,20,CYAN,BG);
  char b[28];snprintf(b,sizeof(b),"LEVEL %d - CHOOSE",pendingClass);label(b,102,47,WHITE,BG);
  int choices[3];classChoices(choices);
  for(int i=0;i<3;i++){int c=choices[i];rect(25,72+i*42,270,33,PANEL);outline(25,72+i*42,270,33,LINE);char n[26];snprintf(n,sizeof(n),"%d  %s",i+1,classNames[c]);label(n,52,83+i*42,CYAN,PANEL);}
  label("PRESS 1, 2 OR 3",105,211,MUTED,BG);
}
static void drawOver(void){
  rect(0,0,SW,SH,BG);heading("TANK DESTROYED",80,39,RED,BG);
  char b[32];snprintf(b,sizeof(b),"SCORE  %d",score);label(b,122,88,WHITE,BG);
  snprintf(b,sizeof(b),"LEVEL  %d",level);label(b,127,108,WHITE,BG);
  snprintf(b,sizeof(b),"K:%d B:%d SH:%d",kills,bossKills,shapesDestroyed);label(b,105,126,CYAN,BG);snprintf(b,sizeof(b),"TIRS:%d DMG:%d",shotsFired,damageDealt);label(b,101,142,WHITE,BG);label("OK : TRY AGAIN",105,174,CYAN,BG);label("BACK : MENU",112,195,MUTED,BG);
}
static void chooseClass(int n){int choices[3];classChoices(choices);cls=choices[n%3];player.cls=cls;if(cls==C_TRAPPER)deployTrap(player.x+30,player.y,player.team);if(cls==C_OVERSEER||cls==C_OVERLORD||cls==C_NECROMANCER||cls==C_FACTORY)for(int i=0;i<4;i++){drones[i].x=player.x+(i-1)*12;drones[i].y=player.y+(i%2?12:-12);drones[i].cooldown=5+i*4;}scene=SC_PLAY;}
int main(int argc,char*argv[]){
  (void)argc;(void)argv;lastKeys=0;scene=SC_MENU;
  for(;;){
    eadk_keyboard_state_t k=eadk_keyboard_scan();
    if(scene==SC_MENU){
      if(pressed(k,eadk_key_left))menuMode=(menuMode+M_COUNT-1)%M_COUNT;
      if(pressed(k,eadk_key_right))menuMode=(menuMode+1)%M_COUNT;
      if(pressed(k,eadk_key_ok)){mode=menuMode;resetGame();}
      drawMenu();
    }else if(scene==SC_PLAY){
      if(pressed(k,eadk_key_back))scene=SC_PAUSE;
      else {updateGame(k);if(scene==SC_PLAY)drawArena();}
    }else if(scene==SC_PAUSE){
      drawPause();if(pressed(k,eadk_key_ok))scene=SC_PLAY;if(pressed(k,eadk_key_back))scene=SC_MENU;
    }else if(scene==SC_CLASS){
      drawClass();if(pressed(k,eadk_key_one))chooseClass(0);if(pressed(k,eadk_key_two))chooseClass(1);if(pressed(k,eadk_key_three))chooseClass(2);
    }else if(scene==SC_OVER){
      drawOver();if(pressed(k,eadk_key_ok))resetGame();if(pressed(k,eadk_key_back))scene=SC_MENU;
    }
    lastKeys=k;eadk_timing_msleep(FRAME_MS);
  }
  return 0;
}
