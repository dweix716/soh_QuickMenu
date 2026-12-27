"""Exercise the shipping C functions with a fake clock, controller and save backend."""
from pathlib import Path
import subprocess, tempfile, unittest

ROOT=Path(__file__).resolve().parents[1]
MENU=(ROOT/'quickmenu.inc').read_text()
ORBIT=(ROOT/'carousel.inc').read_text()
def check(source):
    with tempfile.TemporaryDirectory() as d:
        binary=Path(d)/"native"
        subprocess.run(["cc","-std=c11","-Wall","-Werror","-x","c","-","-o",str(binary),"-lm"],input=source,text=True,check=True)
        subprocess.run([str(binary)],check=True)

COMMON=r"""
#include <assert.h>
#include <math.h>
#include <string.h>
typedef unsigned u32;
static float QM_Unit(float v){return v<0?0:v>1?1:v;}
"""

class V18(unittest.TestCase):
    def test_ring(self):
        check(COMMON+ORBIT+r"""
static float pos(int id){
    float x,s,a,z;
    assert(QuickMenu_PagePose(id,&x,&s,&a,&z));
    assert(s>0 && s<=1.001f && a>=0 && a<=1.001f);
    return x;
}
static void landed(int id){
    assert(QM_TargetPage()==id && QM_NearestPage()==id && !QM_Turning());
    assert(pos(id)==0 && !qmRing.moving);
    if(qmRing.count==3)assert(pos((id+1)%3)<0 && pos((id+2)%3)>0);
}
int main(void){
    u32 now=0xfffffff0u;
    QM_RingInit(1,1,0);
    landed(0);
    for(int dir=1;dir>=-1;dir-=2){
        for(int i=0;i<3;i++){
            QM_TurnRing(dir,now);
            assert(QM_Turning());
            QM_SampleRing(now+270);assert(pos(QM_ModPage(dir*i,3))*dir>0);
            now+=540;QM_SampleRing(now);landed(QM_ModPage(dir*(i+1),3));
        }
    }
    QM_TurnRing(1,now);now+=150;QM_SampleRing(now);
    float x=pos(0),v=qmRing.velocity;
    QM_TurnRing(-1,now);assert(x==pos(0) && v==qmRing.velocity);
    QM_SampleRing(now+55);assert(qmRing.velocity<0);
    QM_SampleRing(now+=720);landed(0);
    int goal=0;
    for(int i=0;i<10000;i++){
        int d=(i%11<7)?1:-1;
        QM_TurnRing(d,now);goal=QM_ModPage(goal+d,3);
        assert(QM_TargetPage()==goal);
        QM_SampleRing(now+=i%104);
        for(int j=0;j<3;j++)pos(j);
    }
    QM_SampleRing(now+=810);landed(goal);
    for(int m=0;m<2;m++){
        QM_RingInit(m,!m,0);landed(0);assert(pos(2-m)==0);
        QM_TurnRing(1,now);QM_SampleRing(now+=620);landed(2-m);
        QM_TurnRing(-1,now);QM_SampleRing(now+=620);landed(0);
    }
    QM_RingInit(1,1,0);
    float start=pos(2);assert(start>0);
    QM_ChangeRing(0,1,1,now);assert(pos(2)==start && QM_Turning());
    QM_SampleRing(now+=165);assert(fabsf(pos(2)-start/2)<0.0001f);
    QM_SampleRing(now+=165);assert(pos(2)==0);landed(0);
    QM_RingInit(0,0,2);QM_TurnRing(-1,now);landed(0);
}
""")
    def test_save(self):
        check(COMMON.replace('static float QM_Unit','float QM_Unit')+r"""
typedef int PlayState;
typedef struct {struct {int button,stick_x;} cur,press;} Input;
enum {BTN_B=1,BTN_START=2,BTN_A=4,BTN_DLEFT=8,BTN_DRIGHT=16,NA_SE_SY_CURSOR,NA_SE_SY_PIECE_OF_HEART};
static int qmSaving,qmYes,writes,enabled=1;
static u32 qmSavedAt,clockMs;
u32 QuickMenu_NowMs(void){return clockMs;}
int QuickMenu_SaveEnabled(void){return enabled;}
void QM_Sound(int n){}
void Play_PerformSave(PlayState* p){writes++;}
#define CVarGetInteger(k,v) (v)
"""+MENU[MENU.index('static int QM_SaveTick'):MENU.index('static void QM_MapMove')]+r"""
int main(void){
    Input in={0};PlayState play=0;
    qmSaving=qmYes=1;in.press.button=BTN_B|BTN_A;
    assert(QM_SaveTick(&play,&in,0) && !qmSaving && !writes);
    qmSaving=1;in.press.button=BTN_A;in.cur.stick_x=52;
    assert(QM_SaveTick(&play,&in,0) && !writes && !qmSaving);
    qmSaving=1;in.cur.stick_x=-52;
    assert(QM_SaveTick(&play,&in,0) && writes==1 && qmSaving==2);
    in.press.button=0;clockMs=1300;assert(QM_SaveTick(&play,&in,0) && !qmSaving);
    qmSaving=1;enabled=0;in.press.button=BTN_A;
    assert(QM_SaveTick(&play,&in,0) && !qmSaving && writes==1);
}
""")
    def test_mapping(self):
        patch=(ROOT/'apply.py').read_text()
        for action,mask in [('LEFT','08000000'),('RIGHT','10000000')]:
            self.assertIn('BTN_QUICKMENU_'+action+' ((CONTROLLERBUTTONS_T)0x'+mask+')',patch)
            self.assertIn('portIndex, BTN_QUICKMENU_'+action+')',patch)
        self.assertIn('SDLAxisDirectionToButtonMapping',patch)
        self.assertIn('int axis = 4 + i',patch)
        tick=MENU.split('static int QM_Tick(')[1]
        self.assertLess(tick.index('qmTriggerHeld=triggers'),tick.index('if(QM_SongTick())'))
        self.assertIn('triggerEdge && triggers!=3',tick)
