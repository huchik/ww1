#include "raylib.h"
#include "raymath.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define V(x,y,z) (Vector3){x,y,z}
#define N 168
#define H 72
#define ALL (N*N*H)
typedef struct{int x,y,z;} Cell;
unsigned char b[N][H][N],seen[N][H][N];
Cell q[ALL],list[ALL],dirs[]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
int airborne;
int n,total,left,level,score,done[10];
unsigned pal[]={0,0xe77851,0xffdb94,0x324359,0x74d9ed,0x499080,0xf5f2d8,0xda4548,0x946041,0x65ac59,0xffb629};
char *names[]={"Дачный посёлок","Грузовой порт","Близнецы","Старый форт","Виадук","Лесопилка","Рынок","Маяк","Завод","Амфитеатр"};
typedef struct{Vector3 p,v;float t;Color c;} Chip;
Chip chips[1100];int cursor;
Color color(int x,int y,int z){
 Color c=GetColor((pal[b[x][y][z]]<<8)|255);
 return ColorBrightness(c,((x*43+y*17+z*79+x*z)%11-6)*.014f);
}
void box(int x,int y,int z,int w,int h,int d,int m){
 for(int i=x;i<x+w;i++)for(int j=y;j<y+h;j++)for(int k=z;k<z+d;k++) b[i][j][k]=m;
}
void house(int x,int z,int w,int d,int h,int m){
 for(int i=0;i<w;i++)for(int k=0;k<d;k++)for(int j=0;j<h;j++)
 if(!i||!k||i==w-1||k==d-1)
 b[x+i][j][z+k]=j%5==4?3:(j%5==2||j%5==3)&&i%4!=1&&k%4!=1?4:m;
 box(x-1,h,z-1,w+2,1,d+2,3);
 box(x,h+1,z,w,1,d,m);
 box(x+w/2-1,0,z+d-1,2,3,1,0);
}
void tree(int x,int z){
 box(x,0,z,1,5,1,8);box(x-2,4,z-2,5,2,5,9);box(x-1,6,z-1,3,2,3,5);
}
int solid(int,int,int);
void indexWorld(){
 n=left=0;
 for(int x=0;x<N;x++)for(int y=0;y<H;y++)for(int z=0;z<N;z++)if(b[x][y][z]){
 left++;for(int i=0;i<6;i++)if(!solid(x+dirs[i].x,y+dirs[i].y,z+dirs[i].z)){list[n++]=(Cell){x,y,z};break;}
 }
 score=100*(total-left-airborne)/(total?total:1);
}
typedef struct {Vector3 p;float angle,time,panic;} Bot;
Bot bots[12];
int hp[12];float spark[12];
typedef struct{Cell p;unsigned char m;} Piece;
typedef struct{int start,count;float drop,speed;int steps,crushed;} Mass;
Piece parts[ALL];Mass mass[ALL];int used,groups;
float shock;
int target(Vector3 v){
 for(int j=0;j<12;j++){
 Vector3 p=bots[j].p;
 if(hp[j]&&v.y<2.35&&fabsf(v.x-p.x)<.57&&fabsf(v.z-p.z)<.57)return j;}
 return -1;
}
void zap(int j,int damage){
 hp[j]-=damage;spark[j]=.15;
 if(hp[j]<=0){hp[j]=0;for(int k=0;k<28;k++)chips[cursor++%1100]=(Chip){Vector3Add(bots[j].p,V(0,1,0)),V(rand()%9-4,rand()%10,rand()%9-4),1.2,k%2?ORANGE:DARKBLUE};}
}
int pilot;
Vector3 jet,heading;
float course,climb,bank,thrust;
void launch(){
 jet=V(28,19,68);course=PI;climb=-.21f;bank=0;thrust=16;heading=V(0,0,-1);
}
void flight(float dt,float turn,float rise,float gas){
 bank+=(turn*.65f-bank)*dt*5;
 course+=bank*dt*2.35f;
 climb+=(rise*.72f-climb)*dt*2.7f;
 thrust=Clamp(thrust+gas*dt*13,7,37);
 heading=V(sinf(course)*cosf(climb),sinf(climb),cosf(course)*cosf(climb));
 jet=Vector3Add(jet,Vector3Scale(heading,dt*thrust));
 jet.y=Clamp(jet.y,2,68);
 if(hypotf(jet.x-28,jet.z-28)>115){course=atan2f(28-jet.x,28-jet.z);bank=0;}
}
void load(int l){
 pilot=0;
 airborne=used=groups=0;shock=0;
 for(int j=0;j<12;j++){hp[j]=3+j%3;spark[j]=0;}
 level=l;memset(b,0,sizeof b);memset(chips,0,sizeof chips);
 switch(l){
 case 0:for(int i=0;i<6;i++)house(6+i%3*17,7+i/3*20,10,10,4,i%2+1);break;
 case 1:for(int i=0;i<12;i++)box(6+i%4*12,0,5+i/4*13,7,3+i%3*3,10,5+i%3);
 box(4,0,30,2,16,2,10);box(4,15,30,25,2,2,10);box(28,11,30,1,4,1,3);break;
 case 2:house(8,19,14,14,19,6);house(34,19,14,14,19,5);box(22,11,24,12,2,5,4);break;
 case 3:for(int i=0;i<4;i++){house(6+i%2*34,6+i/2*30,9,9,12,2);box(14,0,9+i%2*30,27,6,2,8);box(9+i%2*34,0,15,2,6,21,8);}box(25,0,39,6,5,2,0);break;
 case 4:for(int i=4;i<55;i+=9)box(i,0,21,2,10,9,6);box(2,10,19,52,2,13,3);for(int i=2;i<54;i+=4)box(i,12,25,2,1,1,10);break;
 case 5:house(18,9,20,15,8,8);for(int i=0;i<8;i++)tree(6+i%2*43,5+i/2*11);for(int i=0;i<3;i++)box(10+i*13,0,32,10,4,4,2);break;
 case 6:for(int i=0;i<16;i++){int x=5+i%4*13,z=5+i/4*10;for(int a=0;a<4;a++)box(x+a%2*6,0,z+a/2*4,1,4,1,8);box(x-1,4,z-1,9,1,7,i%3+5);box(x,0,z+4,7,2,1,2);}break;
 case 7:for(int y=0;y<19;y++){int r=6-y/5;box(28-r,y,20-r,2*r,1,2*r,y/4%2?7:6);}box(23,19,15,10,1,10,3);box(26,20,18,4,2,4,10);house(8,29,12,9,5,6);break;
 case 8:house(7,8,38,16,9,5);for(int i=0;i<4;i++){box(10+10*i,0,12,4,21,4,1);box(10+10*i,18,12,4,2,4,6);box(10+10*i,0,30,4,6,6,10);}break;
 case 9:for(int i=0;i<64;i++){float a=i*.098175f;if(sinf(a)>.95)continue;int x=27+19*cosf(a),z=25+19*sinf(a);box(x,0,z,2,10,2,2);box(x-1,10,z-1,4,2,4,6);if(i%2)box(x,0,z,2,7,2,0);}house(21,17,13,8,4,7);
 }
 for(int i=0;i<5;i++)tree(3+i*12,3);
 for(int x=55;x>=0;x--)for(int y=23;y>=0;y--)for(int z=55;z>=0;z--)
 box(x*3,y*3,z*3,3,3,3,b[x][y][z]);
 for(int i=0;i<12;i++)bots[i]=(Bot){V(6+i*4,0,46+i%3),i*1.7f,2,0};
 indexWorld();total=left;score=0;
}
int solid(int x,int y,int z){return x>=0&&x<N&&y>=0&&y<H&&z>=0&&z<N&&b[x][y][z];}
void erase(int x,int y,int z){
 Chip *c=&chips[cursor++%1100];*c=(Chip){V(x/3.f+.16667f,y/3.f+.16667f,z/3.f+.16667f),V(rand()%11-5,rand()%9,rand()%11-5),1.4,color(x,y,z)};b[x][y][z]=0;
}
void smash(Cell p,int r){
 int live=0;used=0;
 for(int k=0;k<groups;k++)if(mass[k].count){
 Mass m=mass[k];memmove(parts+used,parts+m.start,m.count*sizeof(Piece));
 m.start=used;used+=m.count;mass[live++]=m;}
 groups=live;
 int t=0;memset(seen,0,sizeof seen);
 for(int x=0;x<N;x++)for(int z=0;z<N;z++){
 for(int y=0;y<H;y++)if(b[x][y][z]&&(x-p.x)*(x-p.x)+(y-p.y)*(y-p.y)+(z-p.z)*(z-p.z)<=r*r)erase(x,y,z);
 if(b[x][0][z]){seen[x][0][z]=1;q[t++]=(Cell){x,0,z};}}
 for(int i=0;i<t;i++)for(int j=0;j<6;j++){
 int x=q[i].x+dirs[j].x,y=q[i].y+dirs[j].y,z=q[i].z+dirs[j].z;
 if(solid(x,y,z)&&!seen[x][y][z]){seen[x][y][z]=1;q[t++]=(Cell){x,y,z};}}
 for(int x=0;x<N;x++)for(int z=0;z<N;z++)for(int y=1;y<H;y++){
 if(!b[x][y][z]||seen[x][y][z])continue;
 int len=1;q[0]=(Cell){x,y,z};seen[x][y][z]=1;
 for(int j=0;j<len;j++){
 Cell c=q[j];parts[used++]=(Piece){c,b[c.x][c.y][c.z]};
 b[c.x][c.y][c.z]=0;
 for(int k=0;k<6;k++){
 int u=c.x+dirs[k].x,v=c.y+dirs[k].y,w=c.z+dirs[k].z;
 if(solid(u,v,w)&&!seen[u][v][w]){
 seen[u][v][w]=1;q[len++]=(Cell){u,v,w};}}}
 mass[groups++]=(Mass){used-len,len};airborne+=len;
 }
 indexWorld();if(score>=65)done[level]=1;
}
int contact(Cell c,int d){
 return c.y==d||solid(c.x,c.y-d-1,c.z);
}
void gravity(float dt){
 int changed=0;
 for(int g=0;g<groups;g++){
 Mass *m=mass+g;if(!m->count)continue;
 Piece *p=parts+m->start;
 m->speed+=29.43f*dt;m->drop+=m->speed*dt;
 while(m->count){
 int d=m->steps,touch=0;
 for(int i=0;i<m->count;i++)if(contact(p[i].p,d)){touch=1;break;}
 if(!touch){if(m->drop<d+1)break;m->steps++;continue;}
 shock=.16;
 if(!m->crushed&&d>=2){
 int keep=0;
 for(int i=0;i<m->count;i++){
 Cell c=p[i].p;
 if(!contact(c,d)){p[keep++]=p[i];continue;}
 b[c.x][c.y-d][c.z]=p[i].m;erase(c.x,c.y-d,c.z);airborne--;
 }
 m->count=keep;m->crushed=1;m->drop=d;m->speed=0;changed=1;break;
 }
 for(int i=0;i<m->count;i++){
 Cell c=p[i].p;b[c.x][c.y-d][c.z]=p[i].m;}
 airborne-=m->count;m->count=0;changed=1;
 }}
 if(changed){indexWorld();if(score>=65)done[level]=1;}
 if(!airborne)groups=used=0;
}
int blocked(Vector3 p){
 if(p.x<.4||p.z<.4||p.x>55.6||p.z>55.6||p.y<0)return 1;
 for(int i=0;i<4;i++)for(int j=0;j<10;j++)if(solid(3*(p.x+(i%2?.34:-.34)),3*(p.y+j*.29),3*(p.z+(i/2?.34:-.34))))return 1;
 return 0;
}
void patrol(float dt){
 for(int i=0;i<12;i++){
 Bot *a=bots+i;spark[i]-=dt;
 if(!hp[i])continue;
 if(blocked(a->p))a->p=V(6+i*4,0,49);

 a->panic-=dt;
 if((a->time-=dt)<0){a->angle+=(rand()%301-150)*.01f;a->time=1+rand()%4;}
 float step=dt*(a->panic>0?6:(float[]){2,3.8,1.15}[i%3]);
 Vector3 p=Vector3Add(a->p,V(step*sinf(a->angle),0,step*cosf(a->angle)));
 if(blocked(p))a->angle+=2.32f;else a->p=p;
 }
}
#ifdef TEST
#include <assert.h>
int main(){
 launch();flight(.02,0,0,0);assert(jet.z<68);
 for(int j=0;j<500;j++){flight(.02,1,1,1);assert(jet.y<=68&&thrust<=37);}
 assert(jet.y>19&&thrust==37);
 box(8,0,8,1,5,1,1);box(8,5,8,4,3,4,2);
 indexWorld();total=left;smash((Cell){8,4,8},0);
 assert(airborne==48);for(int i=0;i<100;i++)gravity(.02);
 assert(!airborne&&left==52);
 memset(b,0,sizeof b);box(8,4,8,4,3,4,2);
 smash((Cell){0,0,0},0);gravity(.1);assert(airborne==48);
 for(int i=0;i<100;i++)gravity(.02);
 assert(left==32&&b[8][0][8]&&b[8][1][8]&&!b[8][2][8]);
 memset(b,0,sizeof b);box(8,0,8,1,2,1,1);box(8,6,8,4,3,4,2);
 smash((Cell){0,0,0},0);for(int i=0;i<100;i++)gravity(.02);
 assert(left==49&&b[8][2][8]&&b[9][1][8]&&!b[8][4][8]);
 load(0);assert(target(bots[0].p)==0);zap(0,3);assert(target(bots[0].p)==-1);patrol(6.1);assert(hp[0]==0);
 for(int i=0;i<10;i++){load(i);assert(!blocked(V(28,0,50)));for(int k=0;k<600;k++){patrol(.02);for(int j=0;j<12;j++)assert(!blocked(bots[j].p));}int hits=0;while(score<65){int prev=left;smash(list[n/2],15);for(int k=0;k<200&&airborne;k++)gravity(.02);assert(!airborne&&left<prev);hits++;}printf("%d %d %d\n",i,total,hits);}}
#else
#include "rlgl.h"
void robots(void){
 for(int i=0;i<12;i++){
 if(!hp[i]){DrawCube(bots[i].p,.94,.46,.73,DARKGRAY);continue;} Bot a=bots[i];float t=GetTime()*(a.panic>0?17:8)+i;
 Color c=a.panic>0?ORANGE:(i%2?SKYBLUE:GOLD);
 if(spark[i]>0)c=RED;
 DrawCube(V(a.p.x,2.55,a.p.z),.28*hp[i],.065,.07,hp[i]==3+i%3?GREEN:RED);
 rlPushMatrix();rlTranslatef(a.p.x,0,a.p.z);rlRotatef(a.angle*RAD2DEG,0,1,0);
 if(i%3==1){
 DrawCube(V(0,1.06,0),1.15,.62,1.15,PURPLE);
 DrawCube(V(0,1.55,0),.7,.58,.7,WHITE);
 DrawCube(V(0,1.6,.38),.53,.22,.1,spark[i]>0?RED:SKYBLUE);
 for(int j=-1;j<=1;j+=2)for(int k=-1;k<=1;k+=2){
 DrawCube(V(.58*j,.53,.42*k),.35,.93,.32,DARKGRAY);
 DrawCube(V(.58*j,.15,.42*k+.13*sinf(t*j*k)),.39,.3,.56,PURPLE);}
 rlPopMatrix();continue;}
 if(i%3==2){
 DrawCube(V(0,1,0),1.34,.9,1.19,spark[i]>0?RED:ORANGE);
 DrawCube(V(0,1.7,0),.95,.62,.92,DARKGRAY);
 DrawCube(V(0,1.7,.49),.8,.12,.1,GOLD);
 for(int j=-1;j<=1;j+=2)DrawCube(V(j*.59,.35,0),.46,.69,1.64,BLACK);
 rlPopMatrix();continue;}
 DrawCube(V(0,.02,0),1,.03,.75,DARKGRAY);
 for(int j=-1;j<=1;j+=2){
 DrawCube(V(j*.19,.39+.12*j*cosf(t),j*.22*sinf(t)),.28,.68,.32,DARKBLUE);
 DrawCube(V(j*.51,1.08,-j*.24*sinf(t)),.21,.66,.28,c);}
 DrawCube(V(0,1.1,0),.78,.85,.51,c);
 DrawCube(V(0,1.82+.05*sinf(t),0),.93,.64,.72,RAYWHITE);
 DrawCube(V(0,1.82,.38),.83,.32,.07,BLACK);
 for(int j=-1;j<=1;j+=2)DrawCube(V(j*.2,1.82,.43),.12,.16,.05,c);
 DrawCube(V(0,2.22,0),.28,.2,.28,c);
 rlPopMatrix();}
}
Font font;
void label(const char*s,int x,int y,int h,Color c){DrawTextEx(font,s,(Vector2){x,y},h,1,c);}
#define ink (Color){17,27,40,239}
#define lime (Color){199,249,84,255}
int main(){
 SetConfigFlags(FLAG_WINDOW_RESIZABLE|FLAG_MSAA_4X_HINT);
 InitWindow(1280,720,"RIFT 4.0");SetWindowMinSize(960,600);SetExitKey(0);SetTargetFPS(90);
 int cp[400];for(int i=0;i<400;i++)cp[i]=i<96?32+i:1024+i-96;
 font=LoadFontEx("C:/Windows/Fonts/arialbd.ttf",64,cp,400);SetTextureFilter(font.texture,TEXTURE_FILTER_BILINEAR);
 InitAudioDevice();short data[15000];for(int i=0;i<15000;i++)data[i]=(sin(i*.019)*11000+rand()%13000-6500)*exp(-i*.00028);
 Sound pop={0};if(IsAudioDeviceReady())pop=LoadSoundFromWave((Wave){15000,44100,16,1,data});
 int mode=0;float flash=0;Vector3 end={0};
 Color neon[]={SKYBLUE,ORANGE,PINK};char *gear[]={"ЛУЧ","ИМПУЛЬС","СФЕРА"};
 int menu=1,sel=0,fly=0;float yaw=0,pitch=0,vy=0,cool=0;
 Vector3 pos=V(28,0,50);load(0);
 while(!WindowShouldClose()){
 int w=GetScreenWidth(),h=GetScreenHeight();float dt=fminf(GetFrameTime(),.033);
 if(IsKeyPressed(KEY_F11))ToggleBorderlessWindowed();
 if(IsKeyPressed(KEY_ESCAPE)){if(menu)break;menu=1;EnableCursor();}
 if(menu){
 int old=sel;sel=(sel+10+IsKeyPressed(KEY_DOWN)-IsKeyPressed(KEY_UP)-(int)GetMouseWheelMove())%10;
 int row=(GetMouseY()-125)/37;
 int hover=GetMouseX()<380&&GetMouseY()>=125&&row<10;
 if(hover&&Vector2Length(GetMouseDelta())>0)sel=row;
 int click=hover&&IsMouseButtonPressed(0);if(click)sel=row;
 if(old!=sel)load(sel);
 if(click||IsKeyPressed(KEY_ENTER)){menu=0;DisableCursor();load(sel);pos=V(28,0,50);yaw=0;pitch=.12;vy=fly=0;cool=.35;}
 }else{
 if(IsKeyPressed(KEY_R)){load(sel);pos=V(28,0,50);vy=yaw=0;pitch=.12;}
 if(IsKeyPressed(KEY_E)){pilot=!pilot;if(pilot)launch();}
 if(pilot){
 flight(dt,IsKeyDown(KEY_A)-IsKeyDown(KEY_D),IsKeyDown(KEY_SPACE)-IsKeyDown(KEY_LEFT_CONTROL),IsKeyDown(KEY_W)-IsKeyDown(KEY_S));
 for(int j=-5;j<=5;j++){
 Vector3 v=Vector3Add(jet,Vector3Scale(V(cosf(course),0,-sinf(course)),j));
 Cell c={floorf(v.x*3),floorf(v.y*3),floorf(v.z*3)};
 if(solid(c.x,c.y,c.z)){smash(c,13);shock=.3;pilot=0;break;}}
 }else{
 if(IsKeyPressed(KEY_F)){fly=!fly;vy=0;}
 Vector2 m=GetMouseDelta();yaw+=m.x*.0024;pitch=Clamp(pitch-m.y*.0024,-1.54,1.54);
 float a=IsKeyDown(KEY_W)-IsKeyDown(KEY_S),d=IsKeyDown(KEY_D)-IsKeyDown(KEY_A),speed=dt*(IsKeyDown(KEY_LEFT_SHIFT)?18:9);
 Vector3 tmp=pos;tmp.x+=speed*(a*sinf(yaw)+d*cosf(yaw));if(!blocked(tmp))pos=tmp;
 tmp=pos;tmp.z+=speed*(-a*cosf(yaw)+d*sinf(yaw));if(!blocked(tmp))pos=tmp;
 tmp=pos;tmp.y-=.06;
 if(fly)vy=10*(IsKeyDown(KEY_SPACE)-IsKeyDown(KEY_LEFT_CONTROL));
 else if(blocked(tmp)&&IsKeyDown(KEY_SPACE))vy=11;else vy=fmaxf(-24,vy-27*dt);
 for(int i=0;i<10;i++){tmp=pos;tmp.y=fminf(37,pos.y+vy*dt/10);if(!blocked(tmp))pos=tmp;else vy=0;}
 }
 }
 Vector3 eye=Vector3Add(pos,V(0,2.38,0)),dir=V(sinf(yaw)*cosf(pitch),sinf(pitch),-cosf(yaw)*cosf(pitch));
 Camera3D cam={eye,Vector3Add(eye,dir),V(0,1,0),75,CAMERA_PERSPECTIVE};
 if(menu){float t=GetTime()*.105;cam.position=V(28+43*sinf(t),29,26+43*cosf(t));cam.target=V(28-9*cosf(t),4,26+9*sinf(t));cam.fovy=54;}
 if(pilot&&!menu){
 cam.position=Vector3Add(Vector3Subtract(jet,Vector3Scale(heading,15)),V(0,5,0));
 cam.position.y=fmaxf(cam.position.y,3);
 cam.target=Vector3Add(jet,Vector3Scale(heading,6));}
 flash-=dt;
 if(!menu){shock-=dt;gravity(dt);
 if(blocked(pos)){pos=V(28,0,50);vy=0;}
 patrol(dt);for(int i=0;i<3;i++)if(IsKeyPressed(KEY_ONE+i))mode=i;
 mode=(mode+3+(int)Clamp(GetMouseWheelMove(),-1,1))%3;}
 Cell hit={-1};cool-=dt;
 if(!menu&&!pilot)for(float t=0;t<80;t+=.08){
 Vector3 v=Vector3Add(eye,Vector3Scale(dir,t));if(v.y<0)break;
 int bot=target(v);v=Vector3Scale(v,3);if(bot>=0||solid(floorf(v.x),floorf(v.y),floorf(v.z))){
 if(bot<0)hit=(Cell){v.x,v.y,v.z};if(cool<=0&&(IsMouseButtonDown(0)||IsMouseButtonDown(1))){
 int big=IsMouseButtonDown(1);int r=big?15:(int[]){2,9,19}[mode];
 cool=big?.66:(float[]){.075,.32,1.1}[mode];end=Vector3Scale(v,1.f/3);flash=.1;
 for(int i=0;i<12;i++){Vector3 delta=Vector3Subtract(bots[i].p,end);
 if(Vector3Length(delta)<14){bots[i].panic=bots[i].time=2;bots[i].angle=atan2f(delta.x,delta.z);}}
 if(bot>=0)zap(bot,big?3:mode+1);else smash(hit,r);
 if(IsAudioDeviceReady()){SetSoundPitch(pop,big?.67:1.55);PlaySound(pop);}hit.x=-1;}break;}}
 Color sky=level%3==1?GetColor(0xffcc9aff):GetColor(0x9dd8edff);
 BeginDrawing();ClearBackground(sky);DrawRectangleGradientV(0,0,w,h/2,ColorBrightness(sky,-.29),sky);
 BeginMode3D(cam);
 DrawPlane(V(28,-.06,28),(Vector2){500,500},ColorBrightness(sky,-.18));
 for(int i=0;i<56;i+=2)for(int j=0;j<56;j+=2){
 Color ground=GetColor((level==3||level==6||level==9)?0xe4b980ff:level%2?0x80939aff:0x89b66fff);
 if(j>=46||i==26||i==28)ground=GetColor(0x53616aff);
 DrawPlane(V(i+1,0,j+1),(Vector2){2,2},ColorBrightness(ground,((i*j+i+j)%7)*.007));}
 for(int i=0;i<56;i+=4)DrawCube(V(i+1,.01,49),2,.02,.17,GOLD);
 for(int i=0;i<n;i++){
 Cell p=list[i];int x=p.x,y=p.y,z=p.z;
 Color c=color(x,y,z);
 if(solid(x,y+1,z))c=ColorBrightness(c,-.16);
 if(solid(x+1,y,z)&&solid(x-1,y,z))c=ColorBrightness(c,-.09);
 if(!y)DrawPlane(V(x/3.f+.29,.025,z/3.f+.29),(Vector2){.56,.56},GetColor(0x40505aff));
 DrawCube(V(x/3.f+.16667f,y/3.f+.16667f,z/3.f+.16667f),.33334,.33334,.33334,c);}
 if(hit.x>=0)DrawCubeWires(V(hit.x/3.f+.16667f,hit.y/3.f+.16667f,hit.z/3.f+.16667f),.35,.35,.35,lime);
 for(int i=0;i<1100;i++){Chip*c=chips+i;if(c->t<=0)continue;c->t-=dt;c->v.y-=23*dt;c->p=Vector3Add(c->p,Vector3Scale(c->v,dt));if(c->p.y<.15){c->p.y=.15;c->v.y*=-.36;}float s=Clamp(c->t,.01,.34);DrawCube(c->p,s,s,s,c->c);}
 for(int g=0;g<groups;g++){
 Mass m=mass[g];
 for(int i=0;i<m.count;i++){
 Piece a=parts[m.start+i];Cell c=a.p;
 DrawCube(V(c.x/3.f+.16667f,(c.y-m.drop)/3.f+.16667f,c.z/3.f+.16667f),.33334,.33334,.33334,GetColor((pal[a.m]<<8)|255));}}
 for(int i=0;i<3;i++){
 float a=GetTime()*(.28+.05*i)+i*2.094;
 float x=28+34*sinf(a),z=28+34*cosf(a);
 rlPushMatrix();
 if(i==0&&pilot&&!menu){rlTranslatef(jet.x,jet.y,jet.z);rlRotatef(course*RAD2DEG,0,1,0);rlRotatef(-climb*RAD2DEG,1,0,0);rlRotatef(-bank*RAD2DEG,0,0,1);}
 else{rlTranslatef(x,25+i*4,z);rlRotatef(a*RAD2DEG+90,0,1,0);rlRotatef(17,0,0,1);}
 Color stripe=i==0?RED:i==1?BLUE:GOLD;
 DrawCube(V(0,0,0),1.25,1.15,8,WHITE);
 DrawCube(V(0,.61,2.2),1,.55,2,SKYBLUE);
 DrawCube(V(0,0,1),12,.32,1.6,stripe);
 DrawCube(V(0,0,-3.3),4,.3,1.2,stripe);
 DrawCube(V(0,.85,-3.4),.28,1.75,1.2,stripe);
 for(int j=-1;j<=1;j+=2){
 DrawCube(V(j*3,-.48,1),.7,.75,2,DARKGRAY);
 DrawCube(V(j*3,-.48,-4),.18,.18,8,Fade(WHITE,.55));}
 rlPopMatrix();}
 robots();
 if(!menu&&!pilot){
 Vector3 right=Vector3Normalize(Vector3CrossProduct(dir,V(0,1,0))),up=Vector3CrossProduct(right,dir);
 Vector3 orb=Vector3Add(eye,Vector3Add(Vector3Scale(dir,.47),Vector3Add(Vector3Scale(right,.25),Vector3Scale(up,-.2))));
 DrawSphere(orb,.049+mode*.009,neon[mode]);
 for(int i=0;i<6;i++){float a=i*PI/3+GetTime()*2;
 DrawCube(Vector3Add(orb,Vector3Add(Vector3Scale(right,.098*cosf(a)),Vector3Scale(up,.098*sinf(a)))),.042,.042,.042,i%2?neon[mode]:DARKGRAY);}
 if(flash>0)DrawCylinderEx(orb,end,.012,.04,8,neon[mode]);}
 EndMode3D();if(!menu&&shock>0)DrawRectangle(0,0,w,h,Fade(ORANGE,shock*.5));
 if(menu){
 DrawRectangle(0,0,380,h,ink);label("RIFT 4.0",28,16,66,lime);label("ВЫБЕРИ ПЛОЩАДКУ",32,87,18,WHITE);
 for(int i=0;i<10;i++){int y=125+i*37;if(i==sel)DrawRectangle(20,y,340,35,lime);
 label(TextFormat("%02d   %s",i+1,names[i]),32,y+5,22,i==sel?ink:WHITE);
 if(done[i])label("+",330,y+3,24,i==sel?ink:lime);}
 label("ENTER   Начать     ESC   Выход",28,h-54,19,WHITE);
 DrawRectangle(401,h-83,425,57,ink);label("ЦЕЛЬ    Снести 65% блоков",421,h-70,25,lime);
 }else{
 if(pilot){
 DrawRectangle(15,15,440,55,ink);label(TextFormat("ВЫСОТА %.0f м    СКОРОСТЬ %.0f м/с",jet.y,thrust),28,28,21,lime);
 DrawRectangle(0,h-50,w,50,ink);label("A / D   Курс    W / S   Скорость    SPACE / CTRL   Высота    E   Выйти    R   Сброс",22,h-36,19,WHITE);
 }else{
 int alive=0;for(int j=0;j<12;j++)alive+=hp[j]>0;
 DrawRectangle(15,105,330,38,ink);label(TextFormat("E   Самолёт     NPC   %d / 12",alive),29,112,19,lime);
 DrawRectangle(w-310,h-110,290,48,ink);
 label(TextFormat("1 / 2 / 3    %s",gear[mode]),w-295,h-100,22,neon[mode]);
 DrawRectangle(w-310,h-65,290*(1-Clamp(cool/1.1,0,1)),4,neon[mode]);
 DrawRectangle(15,15,330,84,ink);label(names[level],30,23,23,WHITE);
 label(score>=65?"ГОТОВО  /  Свободная игра":TextFormat("СНЕСЕНО    %d%%  /  65%%",score),30,53,18,lime);
 DrawRectangle(30,81,300,5,GRAY);DrawRectangle(30,81,300*score/100,5,lime);
 DrawRectangle(0,h-46,w,46,ink);label("WASD   Ход    SHIFT   Бег    ЛКМ / ПКМ   Оружие / мощный снос    F   Полёт    R   Сброс    ESC   Карты",16,h-33,16,WHITE);
 if(fly)label("SPACE  +     CTRL  -",w-230,28,21,ink);
 DrawCircle(w/2,h/2,5,ink);DrawCircle(w/2,h/2,3,cool>0?ORANGE:lime);}
 }
 EndDrawing();}
 CloseWindow();return 0;}
#endif
