#include <iostream>
#include <vector>
#include <string>
#include <cstdlib>
#include <ctime>
#include <thread>
#include <chrono>

#ifdef _WIN32
#include <conio.h>
#include <windows.h>
#else
#include <termios.h>
#include <unistd.h>
#include <sys/select.h>
#endif

using namespace std;

const int WIDTH=50;
const int HEIGHT=20;
const int BIRD_X=6;
const int PIPE_GAP=6;
const int PIPE_SPACING=14;
const double GRAVITY=.35;
const double JUMP_VEL=-1.6;
const int FRAME_MS=60;


struct Pipe
{
int x;
int gapY;
bool scored;
};


#ifndef _WIN32

struct termios origTermios;

void disableRawMode()
{
tcsetattr(STDIN_FILENO,TCSANOW,&origTermios);
}

void enableRawMode()
{
tcgetattr(STDIN_FILENO,&origTermios);

struct termios raw=origTermios;

raw.c_lflag &= ~(ICANON|ECHO);
raw.c_cc[VMIN]=0;
raw.c_cc[VTIME]=0;

tcsetattr(STDIN_FILENO,TCSANOW,&raw);

atexit(disableRawMode);
}


bool kbhitPosix()
{
struct timeval tv={0L,0L};
fd_set fds;

FD_ZERO(&fds);
FD_SET(STDIN_FILENO,&fds);

return select(STDIN_FILENO+1,&fds,
nullptr,nullptr,&tv)>0;
}


char getchPosix()
{
char c=0;

if(read(STDIN_FILENO,&c,1)<0){}

return c;
}

#endif


void setupTerminal()
{
#ifndef _WIN32
enableRawMode();
#endif
}


void restoreTerminal()
{
#ifndef _WIN32
disableRawMode();
#endif
}


bool keyPressed()
{
#ifdef _WIN32
return _kbhit()!=0;
#else
return kbhitPosix();
#endif
}


char readKey()
{
#ifdef _WIN32
return static_cast<char>(_getch());
#else
return getchPosix();
#endif
}


void sleepFrame()
{
this_thread::sleep_for(
chrono::milliseconds(FRAME_MS));
}



int main()
{

setupTerminal();

srand(static_cast<unsigned>(time(nullptr)));


double birdY=HEIGHT/2.0;
double velocity=0.0;


vector<Pipe> pipes;

pipes.push_back(
{
WIDTH,
rand()%(HEIGHT-PIPE_GAP-4)+2,
false
});


int score=0;
bool gameOver=false;
bool quit=false;


cout<<"\033[2J";


while(!gameOver&&!quit)
{

if(keyPressed())
{
char c=readKey();

if(c==' '||c=='w'||c=='W')
{
velocity=JUMP_VEL;
}

else if(c=='q'||c=='Q')
{
quit=true;
break;
}
}


velocity+=GRAVITY;
birdY+=velocity;


if(birdY<0)
{
birdY=0;
velocity=0;
}

if(birdY>=HEIGHT)
{
gameOver=true;
}



for(auto &p:pipes)
p.x--;


if(!pipes.empty()&&
pipes.back().x<=WIDTH-PIPE_SPACING)
{
pipes.push_back(
{
WIDTH,
rand()%(HEIGHT-PIPE_GAP-4)+2,
false
});
}


if(!pipes.empty()&&pipes.front().x<-1)
{
pipes.erase(pipes.begin());
}



for(auto &p:pipes)
{

if(p.x==BIRD_X)
{
if(!(birdY>=p.gapY&&
birdY<p.gapY+PIPE_GAP))
{
gameOver=true;
}
}


if(p.x<BIRD_X&&!p.scored)
{
p.scored=true;
score++;
}

}



vector<string> grid(
HEIGHT,
string(WIDTH,' ')
);


for(auto &p:pipes)
{
if(p.x<0||p.x>=WIDTH)
continue;

for(int y=0;y<HEIGHT;y++)
{
if(y<p.gapY||
y>=p.gapY+PIPE_GAP)
{
grid[y][p.x]='#';
}
}
}


int by=static_cast<int>(birdY);


if(by>=0&&by<HEIGHT)
{
grid[by][BIRD_X]=
(velocity<0)?'^':
(velocity>2?'v':'O');
}



cout<<"\033[H";

cout<<"  FLAPPY BIRD   Score: "
    <<score
    <<"   [space/w = flap, q = quit]\n";

cout<<" "<<string(WIDTH+2,'-')<<"\n";


for(auto &row:grid)
{
cout<<" |"<<row<<"|\n";
}


cout<<" "<<string(WIDTH+2,'-')<<"\n";

cout.flush();


sleepFrame();

}



cout<<"\n";


if(!quit)
{
cout<<"  ***  GAME OVER  ***\n";
}


cout<<"  Final Score: "<<score<<"\n\n";


restoreTerminal();

return 0;
}