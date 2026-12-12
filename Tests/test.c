#include "../Game/Game.c"
#include <assert.h>
int main(void){
    startGame(80); assert(state==TITLE);
    tapGame(92,100); assert(state==PLAY);
    FILE *f=fopen("scene.bgra","wb");assert(f);fwrite(frameGame(),4,184*224,f);fclose(f);
    tapGame(124,145);assert(!units[1].hp && !units[2].hp && score==10);
    tapGame(77,174);assert(gun==1 && ammo==10);
    tapGame(102,83);assert(!units[0].hp);
    pauseGame();tickGame();assert(!timeStep);
    tapGame(100,100);
    for(int i=0;i<9;i++)tapGame(170,50);
    assert(refill==22);
    for(int i=0;i<22;i++)tickGame();
    assert(ammo==12 && !gun);
    for(int i=0;i<2000;i++)tickGame();
    assert(state==LOST);
    for(int i=0;i<10000;i++){
        if(state==LOST)tapGame(100,100);
        tickGame();
        if(i%4==0)tapGame(rand()%184,50+rand()%140);
        if(i%10==0)frameGame();
    }
    puts("NeonRun tests passed");
}
