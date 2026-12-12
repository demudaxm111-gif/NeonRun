#include "Game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

enum { TITLE, PLAY, PAUSE, LOST };
enum { SCOUT, WALKER, TANK, BOSS, BARREL, MED, AMMO, SHIELD, WAVE, NOVA };
typedef struct { int kind,hp; float x,y; int age,flash; } Unit;
static Unit units[40];
static int state,best,score,hp,ammo,gun,guard,streak,timeStep,road;
static int aimX,aimY,shot,hurt,refill,power,spawn,drop,boss,level;
static uint32_t pixels[224][184];
static const char *names[]={"SIX","RIFLE","BOOM"};
static void add(int k,int x,int y){
    for(int i=0;i<40;i++) if(!units[i].hp){
        units[i]=(Unit){k,k==BOSS?12:k==TANK?3:k==WALKER?2:1,x,y,0,0};
        return;
    }
}
static void reset(void){
    memset(units,0,sizeof units);
    hp=100; ammo=6; level=1; aimX=68; aimY=75;
    score=gun=guard=streak=timeStep=road=shot=hurt=refill=power=0;
    spawn=48; drop=100; boss=750;
    add(SCOUT,102,83); add(WALKER,160,139); add(BARREL,124,145); add(WAVE,77,174);
}
void startGame(int record){ best=record; reset(); state=TITLE; }
int gameState(void){return state;}
int gameBest(void){return best;}
void pauseGame(void){if(state==PLAY)state=PAUSE;}
static int dist(Unit *u,int x,int y){
    int a=(int)u->x-x,b=(int)u->y-y;
    return a*a+b*b;
}
static void hit(Unit *u,int damage){
    if(!u->hp || u->kind>BARREL)return;
    u->flash=4;
    u->hp-=damage;
    if(u->hp>0)return;
    u->hp=0;
    if(u->kind==BARREL){
        for(int i=0;i<40;i++)if(dist(&units[i],u->x,u->y)<58*58)hit(&units[i],5);
    }else{
        if(streak<5)streak++;
        score+=(u->kind==BOSS?100:10)*streak;
        if(score>best)best=score;
        if(u->kind==BOSS){level++; add(MED,172,174);}
    }
}
static void take(Unit *u){
    switch(u->kind){
        case MED: hp=hp>65?100:hp+35;break;
        case SHIELD: guard=200;break;
        case AMMO: ammo=gun?18:6;refill=0;break;
        default:gun=u->kind==WAVE?1:2; ammo=10;refill=0;
    }
    u->hp=0;
}
void tapGame(int x,int y){
    if(state!=PLAY){
        if(state==TITLE||state==LOST)reset();
        state=PLAY;return;
    }
    if(y<48&&x<43){pauseGame();return;}
    Unit *target=NULL;
    int near=9999;
    for(int i=0;i<40;i++){
        Unit *u=units+i;
        int d=dist(u,x,y),r=u->kind==BOSS?27:19;
        if(u->hp&&d<=r*r&&d<near){target=u;near=d;}
    }
    if(target&&target->kind>BARREL){take(target);return;}
    if(refill)return;
    aimX=x;aimY=y;shot=6;power=gun;
    if(!target)streak=0;
    if(gun==0){if(target)hit(target,1);}
    else for(int i=0;i<40;i++){
        Unit *u=units+i;
        if(u==target||(gun==1?fabsf(u->y-y)<19:dist(u,x,y)<43*43))
            hit(u,gun==1?2:3);
    }
    if(--ammo==0){refill=22;gun=0;}
}
void tickGame(void){
    if(state!=PLAY)return;
    timeStep++; road+=2;
    if(shot)shot--;
    if(hurt)hurt--;
    if(guard)guard--;
    if(refill&&!--refill)ammo=6;
    if(!--spawn){
        int k=rand()%((timeStep<220)?2:3);
        add(k,199,k==SCOUT?83:138);
        spawn=level>=7?21:48-4*level;
    }
    if(!--drop){
        static const int items[]={AMMO,MED,NOVA,SHIELD,WAVE,MED};
        add(items[(timeStep/100-1)%6],198,174);drop=100;
    }
    if(timeStep%135==55)add(BARREL,199,147);
    if(!--boss){add(BOSS,210,70);boss=750;}
    for(int i=0;i<40;i++){
        Unit *u=units+i;
        if(u->flash)u->flash--;
        if(!u->hp)continue;
        u->age++;
        if(u->kind==SCOUT)u->y=83-(u->age/5)%2;
        u->x-=u->kind==BOSS?(u->age<45?1.7f:0.48f):
              u->kind>=BARREL?1.3f:(u->kind==SCOUT?1.65f:1.13f)+fminf(level*.09f,.7f);
        if(u->x<=25){
            if(u->kind>BARREL)take(u);
            else if(u->kind<BARREL&&!guard){
                hp-=u->kind==BOSS?40:u->kind==TANK?24:14;
                hurt=7;streak=0;
                if(hp<=0){hp=0;state=LOST;return;}
            }
            u->hp=0;
        }
    }
}
#define ink 0x301922
#define ice 0x63dfbc
#define sun 0xffce52
#define red 0xe32d20
#define white 0xfff9df
static void box(int x,int y,int w,int h,unsigned c){
    int end=x+w<184?x+w:184,bot=y+h<224?y+h:224;
    for(int j=y<0?0:y;j<bot;j++)
        for(int i=x<0?0:x;i<end;i++)pixels[j][i]=0xff000000|c;
}
static void ring(int x,int y,int r,int c){
    for(int i=0;i<48;i++){
        float a=i*0.1309f;
        box(x+roundf(r*cosf(a)),y+roundf(r*sinf(a)),2,2,c);
    }
}
static const char alphabet[]="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ+-";
static const int glyph[]={
  075557,026227,071747,071717,055711,074717,074757,071222,075757,075717,
  025755,065656,034443,065556,074647,074644,034553,055755,072227,011152,
  055655,044447,057755,057775,025552,075744,075573,075765,034216,072222,
  055557,055552,055775,055255,055222,071247,002720,000700};
static void label(int x,int y,const char *s,int scale,int c){
    for(;*s;s++,x+=4*scale){
        const char *p=strchr(alphabet,*s);
        if(!p)continue;
        int g=glyph[p-alphabet];
        for(int j=0;j<15;j++)if(g&(1<<(14-j)))
            box(x+j%3*scale,y+j/3*scale,scale,scale,c);
    }
}
static void center(int y,const char *s,int scale,int c){
    label(92-(int)strlen(s)*2*scale+scale/2,y,s,scale,c);
}
static void town(void){
    box(0,0,184,224,ink);
    for(int y=36;y<113;y++)box(0,y,184,1,0xfa7550+(y-36)*0x101);
    for(int j=-22;j<=22;j++){
        int w=sqrtf(484-j*j);
        box(137-w,62+j,w*2,1,0xffe399);
    }
    for(int i=0;i<5;i++){
        int x=i*63-road/8%63;
        box(x,60,21,39,0xbd5340);box(x+3,55,17,11,0xbd5340);
        box(x+5,57,3,18,0xe47548);box(x+26,70,8,26,0xbd5340);
        for(int j=0;j<20;j++)box(x-j,73+j,34+2*j,1,0xab4435);
        box(x+34,48,21,2,0xffcc89);box(x+41,46,9,2,0xffcc89);
    }
    box(0,95,184,62,0x84442f);
    int d=road/2;
    const char *signs[]={"SALOON","BANK","HOTEL","SHERIFF"};
    for(int i=0;i<5;i++){
        int id=i+d/68,x=i*68-d%68;
        int wood=id%2?0xa35531:0xc57942;
        box(x,95,66,60,wood);
        for(int j=0;j<65;j+=6)box(x+j,96,1,55,0x82412d);
        box(x,95,68,4,ink);box(x,95,68,1,sun);
        box(x+4,100,59,15,0x572c26);
        const char *name=signs[id%4];
        label(x+34-4*(int)strlen(name),102,name,2,0xffdb94);
        box(x,116,66,4,0x562922);box(x+21,120,23,32,0x442128);
        for(int a=0;a<2;a++){
            box(x+5+a*44,123,12,16,0x522727);
            box(x+7+a*44,125,8,10,0xf2a652);
            box(x+10+a*44,125,2,11,0x702e21);
            box(x+22+a*11,126,10,14,wood);
            box(x+1+a*62,119,3,33,0x603228);
        }
        if(id%2){
            int t=x-6;
            box(t,121,5,31,0x386340);box(t-6,130,4,9,0x386340);
            box(t-6,136,9,4,0x386340);box(t+4,131,8,4,0x386340);
            box(t+9,125,3,9,0x386340);box(t+1,122,1,27,0x9ca653);
        }
    }
    box(0,152,184,40,0xe49b55);box(0,152,184,3,0x87432d);
    for(int i=0;i<10;i++){
        int x=i*23-road%23;
        box(x,160+i%3,10,2,0xc17b42);box(x+6,183,6,2,0xffc875);
        box(x-3,188,12,2,0xca7844);
    }
}
static void cowboy(int x,int y,int b,int hero,int coat,int step){
    int hat=hero?0xffdf8b:ink;
    int leg=step?2:0;
    box(x-10*b,y+12*b,20*b,2*b,0x743c2e);
    for(int a=-1;a<=1;a+=2){
        int l=x+(4+leg)*a*b;
        box(l-2*b,y+5*b,4*b,6*b,0x293443);
        box(l-3*b,y+10*b,7*b,3*b,ink);
    }
    box(x-8*b,y-3*b,16*b,10*b,ink);
    box(x-7*b,y-2*b,14*b,7*b,coat);
    box(x-2*b,y+5*b,4*b,2*b,sun);
    box(x-7*b,y-10*b,14*b,9*b,ink);
    box(x-6*b,y-8*b,12*b,5*b,0xffba70);
    box(x-4*b,y-8*b,2*b,3*b,ink);box(x+2*b,y-8*b,2*b,3*b,ink);
    box(x-7*b,y-4*b,14*b,4*b,red);box(x-3*b,y,6*b,2*b,red);
    box(x-7*b,y-16*b,14*b,7*b,hat);box(x-7*b,y-13*b,14*b,2*b,0xa54426);
    box(x-11*b,y-11*b,22*b,3*b,hat);
    if(hero){
        box(x-16,y-3,10,3,red);box(x-5,y+1,3,3,sun);
        box(x+6,y,10,4,0xffbd76);box(x+11,y-3,9,4,ink);
        box(x+12,y-3,8,1,white);
    }
}
static void sprite(Unit u){
    int x=u.x,y=u.y,k=u.kind,c=u.flash?white:k==TANK?sun:red;
    if(!u.hp){
        if(u.flash)ring(x,y,(5-u.flash)*(k==BARREL?14:4),sun);
        return;
    }
    if(k>BARREL){
        c=k==MED?red:k==AMMO?sun:k==NOVA?0xff8850:ice;
        box(x-12,y-11,24,22,c);box(x-10,y-9,20,18,ink);
        if(k==AMMO)for(int i=-1;i<=1;i++)box(x+i*5-1,y-5,3,11,c);
        else if(k==MED||k==SHIELD)label(x-4,y-7,k==MED?"+":"S",3,c);
        else{
            box(x-8,y-4,14,6,c);box(x+5,y-3,4,3,c);box(x-6,y,4,6,c);
            if(k==NOVA)box(x,y+1,4,4,c);
        }
    }else if(k==BARREL){
        box(x-9,y-12,18,24,ink);box(x-7,y-11,14,22,red);
        for(int j=-9;j<=9;j+=18)box(x-9,y+j,18,2,white);
        label(x-3,y-5,"X",2,sun);
    }else{
        int b=k==BOSS?2:1;
        cowboy(x,y,b,0,u.flash?white:k==TANK?sun:k==BOSS?0x982533:0x643445,u.age/5%2);
        for(int i=0;i<u.hp;i++)box(x-2*u.hp+i*4,y-19*b,3,2,white);
    }
}
const uint32_t *frameGame(void){
    town();
    for(int i=0;i<40;i++)sprite(units[i]);
    int y=138-timeStep/4%2;
    cowboy(21,y,1,1,0x248683,timeStep/4%2);
    if(guard)ring(21,y,20,ice);
    if(shot){
        for(int i=0;i<50;i++)box(39+(aimX-39)*i/50,y+(aimY-y)*i/50,2,2,sun);
        if(power==2)ring(aimX,aimY,43,0xff8850);
        if(power==1)box(0,aimY,184,2,white);
    }
    ring(aimX,aimY,10,shot?sun:white);
    box(aimX-14,aimY,8,1,white);box(aimX+7,aimY,8,1,white);
    box(aimX,aimY-14,1,8,white);box(aimX,aimY+7,1,8,white);
    char s[48];
    box(0,0,184,36,ink);
    box(16,23,4,10,ice);box(23,23,4,10,ice);
    snprintf(s,sizeof s,"%06d",score%1000000);label(38,23,s,2,white);
    snprintf(s,sizeof s,"X%d",streak);label(91,23,s,2,sun);
    box(20,196,51,7,0x793d30);box(20,196,hp/2+1,7,hp>30?ice:red);
    snprintf(s,sizeof s,"%s %02d",refill?"LOAD":names[gun],ammo);
    label(84,195,s,2,gun==2?0xff8850:sun);
    snprintf(s,sizeof s,"HP %d   LV %d",hp,level);center(210,s,1,white);
    if(hurt){box(0,38,4,153,red);box(180,38,4,153,red);}
    if(state!=PLAY){
        box(13,57,158,92,ink);box(13,57,158,2,sun);box(13,147,158,2,red);
        center(69,state==TITLE?"WILD WEST":state==PAUSE?"PAUSE":"GAME OVER",4,sun);
        snprintf(s,sizeof s,"BEST %d",best);center(99,s,2,white);
        center(123,state==PAUSE?"TAP TO RESUME":"TAP TO PLAY",2,sun);
    }
    return &pixels[0][0];
}
