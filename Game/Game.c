#include "Game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

enum { TITLE, PLAY, PAUSE, LOST };
enum { DRONE, WALKER, TANK, BOSS, BARREL, MED, AMMO, SHIELD, WAVE, NOVA };
typedef struct { int kind,hp; float x,y; int age,flash; } Unit;
static Unit units[40];
static int state,best,score,hp,ammo,gun,guard,streak,timeStep,road;
static int aimX,aimY,shot,hurt,refill,power,spawn,drop,boss,level;
static uint32_t pixels[224][184];
static const char *names[]={"PULSE","WAVE","NOVA"};
static void add(int k,int x,int y){
    for(int i=0;i<40;i++) if(!units[i].hp){
        units[i]=(Unit){k,k==BOSS?12:k==TANK?3:k==WALKER?2:1,x,y,0,0};
        return;
    }
}
static void reset(void){
    memset(units,0,sizeof units);
    hp=100; ammo=12; level=1; aimX=92; aimY=107;
    score=gun=guard=streak=timeStep=road=shot=hurt=refill=power=0;
    spawn=48; drop=100; boss=750;
    add(DRONE,102,83); add(WALKER,160,139); add(BARREL,124,145); add(WAVE,77,174);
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
        case AMMO: ammo=gun?18:12;refill=0;break;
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
    if(refill&&!--refill)ammo=12;
    if(!--spawn){
        int k=rand()%((timeStep<220)?2:3);
        add(k,199,k==DRONE?65+rand()%44:138);
        spawn=level>=7?21:48-4*level;
    }
    if(!--drop){
        static const int items[]={AMMO,MED,NOVA,SHIELD,WAVE,MED};
        add(items[(timeStep/100-1)%6],198,174);drop=100;
    }
    if(timeStep%135==55)add(BARREL,199,147);
    if(!--boss){add(BOSS,210,86);boss=750;}
    for(int i=0;i<40;i++){
        Unit *u=units+i;
        if(u->flash)u->flash--;
        if(!u->hp)continue;
        u->age++;
        if(u->kind==DRONE)u->y+=0.7f*cosf(u->age*0.12f);
        u->x-=u->kind==BOSS?(u->age<45?1.7f:0.48f):
              u->kind>=BARREL?1.3f:(u->kind==DRONE?1.65f:1.13f)+fminf(level*.09f,.7f);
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
#define ink 0x100e28
#define ice 0x56ffed
#define sun 0xffce52
#define red 0xff415d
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
static void city(void){
    box(0,0,184,224,ink);
    for(int y=30;y<148;y++)
        box(0,y,184,1,0x211748+0x10000*(y-30)+0x100*(y/5));
    for(int i=0;i<36;i++)box((i*73+184-road/12%184)%184,37+i*29%66,1+i%2,1,0xf5a7cb);
    for(int j=-31;j<=31;j++){
        int w=sqrtf(961-j*j);
        if(j<0||j%5)box(121-w,85+j,w*2,1,0xffcb58-j*0x300);
    }
    for(int l=0;l<2;l++){
        int offset=road/(l?3:7);
        for(int i=0;i<13;i++){
            int id=i+offset/18,x=i*18-offset%18,y=78+((id*71+23*l)%44)+l*20;
            int c=l?0x201836:0x523067;
            box(x,y,17,157-y,c);box(x+4,y-5,9,6,c);box(x+6,y-12,1,9,c);
            box(x+6,y-13,1,2,red);
            for(int j=y+4;j<149;j+=7)for(int a=2;a<16;a+=5)
                if((j+id+a)%3)box(x+a,j,3,3,l?0x5c3768:0xe67894);
        }
    }
    box(0,152,184,40,0x35284e);box(0,152,184,2,0xfca26b);
    for(int i=-1;i<9;i++){
        int x=i*27-road%27;
        box(x,160,14,2,0x885078);box(x,185,23,3,0x17142e);
        box(x,188,12,2,0x984b74);
    }
}
static void sprite(Unit u){
    int x=u.x,y=u.y,k=u.kind,c=u.flash?white:k==TANK?sun:red;
    if(!u.hp){
        if(u.flash)ring(x,y,(5-u.flash)*(k==BARREL?14:4),sun);
        return;
    }
    if(k>BARREL){
        c=k==MED?red:k==AMMO?sun:k==NOVA?0xff86ff:ice;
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
        if(k==DRONE||k==BOSS){
            int d=(timeStep/3%2)*3;
            for(int a=-1;a<=1;a+=2){
                box(x+a*12*b-2*b,y-6*b+d,5*b,11*b,c);
                box(x+a*12*b-1,y+6*b+d,3,5,sun);
            }
        }else for(int a=-1;a<=1;a+=2){
            box(x+a*6-3,y+5,7,9,ink);
            box(x+a*6-4,y+11+(u.age/5%2)*a,8,4,c);
        }
        box(x-11*b,y-8*b,22*b,17*b,ink);
        box(x-8*b,y-10*b,16*b,6*b,c);
        box(x-9*b,y-6*b,18*b,4*b,c);
        box(x-7*b,y,10*b,3*b,sun);box(x-6*b,y,4*b,3*b,white);
        box(x-6*b,y+6*b,13*b,3*b,c);
        for(int i=0;i<u.hp;i++)box(x-2*u.hp+i*4,y-14*b,3,2,white);
    }
}
const uint32_t *frameGame(void){
    city();
    for(int i=0;i<40;i++)sprite(units[i]);
    int y=138-timeStep/4%2;
    box(1,y-1,18,4,ice);box(7,y-5,13,4,ice);
    box(13,y-12,17,21,ink);box(15,y-14,13,6,ice);
    box(20,y-7,10,4,white);box(15,y,11,7,0x428cff);
    box(23,y,16,5,ice);box(31,y-2,9,4,white);
    int f=timeStep/4%2*4;
    box(12+f,y+8,6,8,ice);box(25-f,y+8,6,8,ice);
    if(guard)ring(21,y,20,ice);
    if(shot){
        for(int i=0;i<50;i++)box(39+(aimX-39)*i/50,y+(aimY-y)*i/50,2,2,sun);
        if(power==2)ring(aimX,aimY,43,0xff86ff);
        if(power==1)box(0,aimY,184,3,ice);
    }
    ring(aimX,aimY,10,shot?sun:white);
    box(aimX-14,aimY,8,1,white);box(aimX+7,aimY,8,1,white);
    box(aimX,aimY-14,1,8,white);box(aimX,aimY+7,1,8,white);
    char s[48];
    box(0,0,184,36,ink);
    box(16,23,4,10,ice);box(23,23,4,10,ice);
    snprintf(s,sizeof s,"%06d",score%1000000);label(38,23,s,2,white);
    snprintf(s,sizeof s,"X%d",streak);label(91,23,s,2,sun);
    box(20,196,51,7,0x583252);box(20,196,hp/2+1,7,hp>30?ice:red);
    snprintf(s,sizeof s,"%s %02d",refill?"LOAD":names[gun],ammo);
    label(84,195,s,2,gun==2?0xff86ff:sun);
    snprintf(s,sizeof s,"HP %d   LV %d",hp,level);center(210,s,1,white);
    if(hurt){box(0,38,4,153,red);box(180,38,4,153,red);}
    if(state!=PLAY){
        box(13,57,158,92,ink);box(13,57,158,2,ice);box(13,147,158,2,red);
        center(69,state==TITLE?"NEON RUN":state==PAUSE?"PAUSE":"GAME OVER",4,ice);
        snprintf(s,sizeof s,"BEST %d",best);center(99,s,2,white);
        center(123,state==PAUSE?"TAP TO RESUME":"TAP TO PLAY",2,sun);
    }
    return &pixels[0][0];
}
