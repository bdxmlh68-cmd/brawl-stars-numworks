#include "game.h"
#include "eadkpp.h"

namespace {
constexpr int W=320, H=240, BOT_COUNT=12, SHOT_COUNT=40, BUSH_COUNT=6, CRATE_COUNT=8;
constexpr EADK::Color C_BG(0x101923), C_FLOOR(0x477A50), C_FLOOR2(0x4D8255);
constexpr EADK::Color C_DARK(0x111923), C_WHITE(0xFFFFFF), C_GOLD(0xFFD34E);
constexpr EADK::Color C_BLUE(0x35B9FF), C_BLUE2(0x176A9A), C_RED(0xF04B58);
constexpr EADK::Color C_RED2(0x8E2635), C_GREEN(0x62E879), C_BUSH(0x237B42);
constexpr EADK::Color C_BUSH2(0x45B95A), C_WOOD(0x93603A), C_WOOD2(0xD29A58);
constexpr EADK::Color C_PURPLE(0xB67CFF), C_CYAN(0x67E8E8);

enum Screen { MENU, MODE, MATCH, PAUSE, RESULT };
enum Mode { SHOWDOWN, GEM_GRAB, BRAWL_BALL, HEIST };
struct Fighter {
 int x,y,hp,maxHp,damage,speed,cooldown,respawn,alive,level,kind,ai,think,dir,anim,shotsFired,hidden;
};
struct Shot {int x,y,vx,vy,life,owner,damage,active;};
struct Bush {int x,y,w,h;};
struct Crate {int x,y,hp,active;};
struct Cube {int x,y,active;};
Fighter player, bots[BOT_COUNT];
Shot shots[SHOT_COUNT];
Bush bushes[BUSH_COUNT]={{35,42,38,28},{128,36,48,30},{244,42,40,30},{48,166,48,28},{142,174,42,28},{244,158,42,34}};
Crate crates[CRATE_COUNT];
Cube cubes[16];
Screen screen=MENU;
Mode mode=SHOWDOWN;
int frame=0,score=0,matchTime=0,selectedMode=0,aimX=1,aimY=0,superCharge=0,power=0;
int cameraX=0,cameraY=0,playerWins=0,gemCount=0,crateCount=0;
unsigned int rng=0x5A17C3u;

int rnd(int n){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return n>0?(int)(rng%(unsigned)n):0;}
int clampi(int v,int lo,int hi){return v<lo?lo:(v>hi?hi:v);}
bool overlap(int ax,int ay,int aw,int ah,int bx,int by,int bw,int bh){return ax<bx+bw&&ax+aw>bx&&ay<by+bh&&ay+ah>by;}
void rect(int x,int y,int w,int h,EADK::Color c){
 if(x<0){w+=x;x=0;} if(y<0){h+=y;y=0;} if(x+w>W)w=W-x;if(y+h>H)h=H-y;
 if(w>0&&h>0)EADK::Display::pushRectUniform(EADK::Rect(x,y,w,h),c);
}
void txt(const char*s,int x,int y,EADK::Color fg=C_WHITE,EADK::Color bg=C_DARK){EADK::Display::drawString(s,EADK::Point(x,y),false,fg,bg);}
void bar(int x,int y,int w,int h,int v,int max,EADK::Color c){
 rect(x,y,w,h,C_DARK);if(max>0&&v>0)rect(x+1,y+1,(w-2)*clampi(v,0,max)/max,h-2,c);
}
bool inBush(int x,int y){
 for(int i=0;i<BUSH_COUNT;i++)if(overlap(x,y,18,18,bushes[i].x,bushes[i].y,bushes[i].w,bushes[i].h))return true;
 return false;
}
bool sameBush(int ax,int ay,int bx,int by){
 for(int i=0;i<BUSH_COUNT;i++)if(overlap(ax,ay,18,18,bushes[i].x,bushes[i].y,bushes[i].w,bushes[i].h)&&overlap(bx,by,18,18,bushes[i].x,bushes[i].y,bushes[i].w,bushes[i].h))return true;
 return false;
}
bool wallAt(int x,int y){
 return overlap(x,y,18,18,88,70,26,54)||overlap(x,y,18,18,206,70,26,54)||
        overlap(x,y,18,18,136,142,48,18);
}
bool crateAt(int x,int y){
 for(int i=0;i<CRATE_COUNT;i++)if(crates[i].active&&overlap(x,y,18,18,crates[i].x,crates[i].y,16,16))return true;
 return false;
}
bool blocked(int x,int y){return x<10||x>292||y<22||y>202||wallAt(x,y)||crateAt(x,y);}
void drawBush(const Bush&b){
 rect(b.x+3,b.y+b.h-3,b.w-6,5,EADK::Color(0x194B31));
 for(int i=0;i<b.w;i+=7){int h=b.h-(i%3)*3;rect(b.x+i,b.y+(b.h-h)/2,8,h,C_BUSH);}
 for(int i=0;i<b.w;i+=13)rect(b.x+i+2,b.y+4,4,5,C_BUSH2);
}
void drawCrate(const Crate&c){
 if(!c.active)return;
 rect(c.x+2,c.y+3,16,15,EADK::Color(0x563A27));rect(c.x,c.y,16,15,C_WOOD);
 rect(c.x+2,c.y+2,12,3,C_WOOD2);rect(c.x+6,c.y+1,3,13,EADK::Color(0x6C452C));
 rect(c.x+1,c.y+6,14,2,EADK::Color(0x6C452C));
}
void drawFighter(const Fighter&f,bool isPlayer,bool visible){
 if(!f.alive||!visible)return;
 int x=f.x,y=f.y, bob=(f.anim/4)%2;
 rect(x+3,y+17,14,3,EADK::Color(0x24352C));
 // feet and body, with small frame-based movement
 rect(x+4,y+14+bob,5,5,isPlayer?C_BLUE2:C_RED2);
 rect(x+12,y+14-bob,5,5,isPlayer?C_BLUE2:C_RED2);
 rect(x+2,y+5,16,12,isPlayer?C_BLUE:C_RED);
 rect(x+4,y+2,12,7,isPlayer?C_BLUE2:C_RED2);
 rect(x+5,y+5,3,3,C_WHITE);rect(x+12,y+5,3,3,C_WHITE);
 rect(x+6,y+6,2,2,C_DARK);rect(x+13,y+6,2,2,C_DARK);
 // unique class accents
 if(f.kind==1){rect(x+1,y+1,5,3,C_GOLD);rect(x+14,y+1,5,3,C_GOLD);}
 else if(f.kind==2){rect(x+7,y-2,5,5,C_PURPLE);rect(x+3,y+10,3,3,C_CYAN);}
 else {rect(x+8,y+1,4,3,C_GOLD);}
 if(f.hp<f.maxHp)bar(x,y-5,20,3,f.hp,f.maxHp,C_GREEN);
}
void drawArena(){
 rect(0,0,W,H,C_BG);rect(6,20,308,194,C_FLOOR);
 for(int y=24;y<212;y+=16)for(int x=8;x<312;x+=16)
  if(((x/16+y/16)&1)==0)rect(x,y,8,8,C_FLOOR2);
 // stone walls with highlights and dark sides
 rect(88,70,26,54,EADK::Color(0x493D35));rect(90,70,22,4,EADK::Color(0xB58A58));
 rect(206,70,26,54,EADK::Color(0x493D35));rect(208,70,22,4,EADK::Color(0xB58A58));
 rect(136,142,48,18,EADK::Color(0x493D35));rect(138,142,44,4,EADK::Color(0xB58A58));
 for(int i=0;i<CRATE_COUNT;i++)drawCrate(crates[i]);
 for(int i=0;i<BUSH_COUNT;i++)drawBush(bushes[i]);
}
void spawnBot(int i,bool initial){
 Fighter&f=bots[i];
 int tries=0,x=20,y=28;
 do{x=18+rnd(278);y=28+rnd(170);tries++;}
 while(tries<40&&(blocked(x,y)||overlap(x,y,18,18,player.x,player.y,50,50)));
 f.x=x;f.y=y;f.level=(i%4==0)?3:((i%3==0)?2:1);
 f.maxHp=70+f.level*20;f.hp=f.maxHp;f.damage=7+f.level*2;f.speed=(i%4==0)?2:1;
 f.cooldown=20+rnd(25);f.alive=1;f.respawn=0;f.ai=i%4;f.think=0;f.dir=rnd(4);f.anim=0;f.hidden=0;
 if(initial)f.kind=i%3;
}
void resetMatch(){
 player={150,104,120,120,12,2,0,0,1,1,0,0,0,0,0,0};
 for(int i=0;i<BOT_COUNT;i++)spawnBot(i,true);
 for(int i=0;i<SHOT_COUNT;i++)shots[i].active=0;
 for(int i=0;i<CRATE_COUNT;i++)crates[i]={24+(i%4)*88,38+(i/4)*126,65,1};
 for(int i=0;i<16;i++)cubes[i].active=0;
 aimX=1;aimY=0;score=0;frame=0;matchTime=0;superCharge=0;power=0;gemCount=0;crateCount=0;
}
void addShot(int owner,int x,int y,int dx,int dy,int damage){
 for(int i=0;i<SHOT_COUNT;i++)if(!shots[i].active){
  int speed=owner==0?6:4;
  shots[i]={x+8,y+8,dx*speed,dy*speed,30,owner,damage,1};return;
 }
}
void dropCube(int x,int y){
 for(int i=0;i<16;i++)if(!cubes[i].active){cubes[i]={x,y,1};return;}
}
void updateShots(){
 for(int i=0;i<SHOT_COUNT;i++){
  Shot&s=shots[i];if(!s.active)continue;
  s.x+=s.vx;s.y+=s.vy;s.life--;
  if(s.life<=0||s.x<7||s.x>311||s.y<20||s.y>214||wallAt(s.x,s.y)){s.active=0;continue;}
  bool hit=false;
  for(int c=0;c<CRATE_COUNT;c++)if(crates[c].active&&overlap(s.x,s.y,4,4,crates[c].x,crates[c].y,16,16)){
   crates[c].hp-=s.damage;s.active=0;hit=true;
   if(crates[c].hp<=0){crates[c].active=0;dropCube(crates[c].x,crates[c].y);crateCount++;}
   break;
  }
  if(hit)continue;
  if(s.owner==0){
   for(int b=0;b<BOT_COUNT;b++)if(bots[b].alive&&overlap(s.x,s.y,4,4,bots[b].x,bots[b].y,18,18)){
    bots[b].hp-=s.damage;s.active=0;superCharge=clampi(superCharge+5,0,100);
    if(bots[b].hp<=0){bots[b].alive=0;bots[b].respawn=100+ b*5;score++;dropCube(bots[b].x,bots[b].y);}
    break;
   }
  }else if(overlap(s.x,s.y,4,4,player.x,player.y,18,18)){
   player.hp-=s.damage;s.active=0;if(player.hp<0)player.hp=0;
  }
 }
}
void moveFighter(Fighter&f,int dx,int dy){
 int nx=f.x+dx,ny=f.y+dy;
 if(dx&&!blocked(nx,f.y))f.x=nx;
 if(dy&&!blocked(f.x,ny))f.y=ny;
 f.x=clampi(f.x,10,292);f.y=clampi(f.y,22,202);
}
void botThink(Fighter&f,int index){
 if(!f.alive)return;
 if(f.cooldown>0)f.cooldown--;if(f.think>0)f.think--;
 f.anim++;
 int dx=0,dy=0;
 int px=player.x-f.x,py=player.y-f.y;
 bool targetVisible=!inBush(player.x,player.y)||sameBush(f.x,f.y,player.x,player.y)||!inBush(f.x,f.y);
 int dist=px*px+py*py;
 if(f.think==0){
  f.think=(f.ai==0)?22:((f.ai==1)?13:((f.ai==2)?8:5));
  if(!targetVisible||dist>17000){
   int d=rnd(4);dx=(d==0?1:(d==1?-1:0));dy=(d==2?1:(d==3?-1:0));
  }else{
   int preferred=(f.ai==0?48:(f.ai==1?66:(f.ai==2?82:100)));
   if(dist>preferred*preferred){dx=(px>0?1:-1);dy=(py>0?1:-1);}
   else if(dist<25*25){dx=(px>0?-1:1);dy=(py>0?-1:1);}
   else if(f.ai>=2){dx=(py>0?1:-1);dy=(px>0?-1:1);}
   else if(rnd(4)==0){dx=(rnd(3)-1);dy=(rnd(3)-1);}
  }
 }
 // Difficulty affects accuracy, aggression and movement frequency.
 if(dx||dy){if(dx&&dy){if(rnd(2))dy=0;else dx=0;}moveFighter(f,dx*f.speed,dy*f.speed);}
 if(targetVisible&&dist<21000&&f.cooldown==0){
  bool accurate=f.ai>=2||rnd(5)!=(int)0;
  if(accurate){
   int sx=(px>0)?1:-1,sy=0;
   if(py>abs(px)/2) {sy=1;sx=0;} else if(-py>abs(px)/2){sy=-1;sx=0;}
   addShot(index+1,f.x,f.y,sx,sy,f.damage);
  }
  f.cooldown=(f.ai==0?48:(f.ai==1?34:(f.ai==2?25:19)));
 }
 if(inBush(f.x,f.y))f.hidden=1;else f.hidden=0;
}
void updateMatch(EADK::Keyboard::State k){
 int dx=0,dy=0;
 if(k.keyDown(EADK::Keyboard::Key::Left))dx=-player.speed;
 if(k.keyDown(EADK::Keyboard::Key::Right))dx=player.speed;
 if(k.keyDown(EADK::Keyboard::Key::Up))dy=-player.speed;
 if(k.keyDown(EADK::Keyboard::Key::Down))dy=player.speed;
 if(dx||dy){if(dx){aimX=dx>0?1:-1;aimY=0;}else{aimY=dy>0?1:-1;aimX=0;}player.anim++;}
 moveFighter(player,dx,dy);
 if(player.cooldown>0)player.cooldown--;
 if(k.keyDown(EADK::Keyboard::Key::OK)&&player.cooldown==0){
  addShot(0,player.x,player.y,aimX,aimY,player.damage+power*2);player.cooldown=10;
 }
 if(k.keyDown(EADK::Keyboard::Key::Shift)&&superCharge>=100&&player.cooldown==0){
  addShot(0,player.x,player.y,aimX,aimY,player.damage*3);
  addShot(0,player.x+aimY*9,player.y-aimX*9,aimX,aimY,player.damage*3);
  superCharge=0;player.cooldown=20;
 }
 for(int b=0;b<BOT_COUNT;b++){
  if(!bots[b].alive){if(bots[b].respawn>0)bots[b].respawn--;else spawnBot(b,false);}
  else botThink(bots[b],b);
 }
 updateShots();
 // Collect power cubes.
 for(int i=0;i<16;i++)if(cubes[i].active&&overlap(player.x,player.y,18,18,cubes[i].x,cubes[i].y,12,12)){
  cubes[i].active=0;power++;player.maxHp+=8;player.hp=clampi(player.hp+8,0,player.maxHp);player.damage+=1;
 }
 // Passive regeneration after a short period without damage.
 if(frame%100==0&&player.hp<player.maxHp)player.hp++;
 frame++;matchTime++;
 if(player.hp<=0)screen=RESULT;
}
void drawWorld(){
 drawArena();
 for(int i=0;i<16;i++)if(cubes[i].active){rect(cubes[i].x+3,cubes[i].y+3,8,8,C_GOLD);rect(cubes[i].x+5,cubes[i].y+1,4,12,C_WHITE);}
 for(int i=0;i<BOT_COUNT;i++){
  bool visible=!bots[i].hidden||!inBush(player.x,player.y)||sameBush(player.x,player.y,bots[i].x,bots[i].y);
  if(bots[i].alive)drawFighter(bots[i],false,visible);
  if(bots[i].alive&&visible&&bots[i].level>=3)rect(bots[i].x+7,bots[i].y-8,5,2,C_GOLD);
 }
 drawFighter(player,true,true);
 for(int i=0;i<SHOT_COUNT;i++)if(shots[i].active){
  rect(shots[i].x-1,shots[i].y-1,6,6,shots[i].owner?C_RED:C_GOLD);
  rect(shots[i].x,shots[i].y,3,3,C_WHITE);
 }
}
void drawHud(){
 rect(0,0,W,18,C_DARK);txt("SHOWDOWN",5,4,C_GOLD,C_DARK);
 char n[8];n[0]='K';n[1]='O';n[2]=':';n[3]='0'+(score/10)%10;n[4]='0'+score%10;n[5]=0;txt(n,91,4,C_WHITE,C_DARK);
 n[0]='B';n[1]='O';n[2]='T';n[3]='S';n[4]=':';n[5]='1'+(BOT_COUNT-1)/10;n[6]='0'+(BOT_COUNT-1)%10;n[7]=0;txt(n,143,4,C_WHITE,C_DARK);
 txt("BACK:PAUSE",246,4,C_WHITE,C_DARK);
 rect(0,216,320,24,C_DARK);txt("PV",5,222,C_WHITE,C_DARK);bar(27,222,72,8,player.hp,player.maxHp,C_GREEN);
 txt("SUPER",108,222,C_WHITE,C_DARK);bar(151,222,65,8,superCharge,100,C_PURPLE);
 txt("CUBES",228,222,C_WHITE,C_DARK);n[0]='0'+(power/10)%10;n[1]='0'+power%10;n[2]=0;txt(n,276,222,C_GOLD,C_DARK);
}
void drawMenu(){
 rect(0,0,W,H,C_BG);
 rect(0,0,W,72,EADK::Color(0x172D42));txt("BRAWL",91,19,C_GOLD,EADK::Color(0x172D42));
 txt("ARENA",171,19,C_WHITE,EADK::Color(0x172D42));
 // decorative fighter silhouettes
 for(int i=0;i<5;i++){int x=36+i*54;rect(x+3,105,18,18,i%2?C_RED:C_BLUE);rect(x+6,98,12,9,C_DARK);rect(x+7,102,3,3,C_WHITE);rect(x+15,102,3,3,C_WHITE);}
 txt("FAN GAME - NUMWORKS N120",60,145,C_WHITE,C_BG);
 txt("12 BOTS - ARENE VIVANTE - RESPAWN",24,166,C_GREEN,C_BG);
 txt("OK : CONTINUER",99,205,C_GOLD,C_BG);
}
void drawMode(){
 rect(0,0,W,H,C_BG);txt("CHOISIR UN MODE",92,22,C_GOLD,C_BG);
 const char* names[4]={"SURVIVANT","RAZZIA DE GEMMES","BRAWL BALL","BRAQUAGE"};
 for(int i=0;i<4;i++){int y=61+i*34;if(i==selectedMode)rect(55,y-5,210,25,EADK::Color(0x24577A));txt(names[i],76,y,i==selectedMode?C_GOLD:C_WHITE,i==selectedMode?EADK::Color(0x24577A):C_BG);}
 txt("HAUT/BAS : CHOISIR",70,207,C_WHITE,C_BG);txt("OK : JOUER",205,207,C_GREEN,C_BG);
}
void drawPause(){
 rect(52,60,216,120,C_DARK);rect(55,63,210,114,EADK::Color(0x26394A));
 txt("PAUSE",136,80,C_GOLD,EADK::Color(0x26394A));
 txt("OK : REPRENDRE",100,111,C_WHITE,EADK::Color(0x26394A));
 txt("BACK : LOBBY",106,138,C_WHITE,EADK::Color(0x26394A));
}
void drawResult(){
 rect(0,0,W,H,C_BG);rect(0,0,W,66,EADK::Color(0x172D42));
 txt("FIN DE PARTIE",105,25,C_GOLD,EADK::Color(0x172D42));
 txt("ELIMINATIONS",80,94,C_WHITE,C_BG);
 char n[4]={'0'+(score/100)%10,'0'+(score/10)%10,'0'+score%10,0};txt(n,207,94,C_GREEN,C_BG);
 txt("CUBES DE PUISSANCE",55,122,C_WHITE,C_BG);
 n[0]='0'+(power/10)%10;n[1]='0'+power%10;n[2]=0;txt(n,232,122,C_GOLD,C_BG);
 txt("OK : REJOUER",102,170,C_WHITE,C_BG);txt("BACK : LOBBY",104,193,C_WHITE,C_BG);
}
}

void arenaGameMain(){
 screen=MENU;
 while(true){
  EADK::Keyboard::State k=EADK::Keyboard::scan();
  if(screen==MENU){drawMenu();if(k.keyDown(EADK::Keyboard::Key::OK))screen=MODE;}
  else if(screen==MODE){
   drawMode();
   if(k.keyDown(EADK::Keyboard::Key::Up))selectedMode=(selectedMode+3)%4;
   if(k.keyDown(EADK::Keyboard::Key::Down))selectedMode=(selectedMode+1)%4;
   if(k.keyDown(EADK::Keyboard::Key::OK)){mode=(Mode)selectedMode;resetMatch();screen=MATCH;}
   if(k.keyDown(EADK::Keyboard::Key::Back))screen=MENU;
  }else if(screen==MATCH){
   if(k.keyDown(EADK::Keyboard::Key::Back))screen=PAUSE;
   else{updateMatch(k);drawWorld();drawHud();}
  }else if(screen==PAUSE){
   drawWorld();drawHud();drawPause();
   if(k.keyDown(EADK::Keyboard::Key::OK))screen=MATCH;
   if(k.keyDown(EADK::Keyboard::Key::Back))screen=MENU;
  }else{
   drawResult();
   if(k.keyDown(EADK::Keyboard::Key::OK)){resetMatch();screen=MATCH;}
   if(k.keyDown(EADK::Keyboard::Key::Back))screen=MENU;
  }
  EADK::Timing::msleep(20);
 }
}
