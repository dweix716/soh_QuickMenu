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
        check(COMMON+"static u32 clockMs; u32 QuickMenu_NowMs(void){return clockMs;}\n"+ORBIT+r"""
int main(void){
    float x,s,a,z;
    QM_RingInit(1,1,0);assert(QM_TargetPage()==0 && QM_NearestPage()==0);
    QM_TurnRing(1,0);assert(QM_TargetPage()==1 && QM_Turning());
    assert(QuickMenu_PagePose(0,&x,&s,&a,&z) && x==0 && s==1 && z==0);
    assert(QuickMenu_PagePose(1,&x,&s,&a,&z) && x< -90 && x> -91 && a==0 && z==1);
    clockMs=90;QM_SampleRing(clockMs);
    assert(QuickMenu_PagePose(1,&x,&s,&a,&z) && x<0 && x> -91 && a>0 && a<1 && s<1);
    assert(QuickMenu_PagePose(0,&x,&s,&a,&z) && x<0 && s<1 && z==0);
    clockMs=180;QM_SampleRing(clockMs);assert(!QM_Turning());
    QM_TurnRing(1,clockMs);assert(QM_TargetPage()==2);
    assert(QuickMenu_PagePose(0,&x,&s,&a,&z) && x< -90 && z==0);
    clockMs+=90;
    assert(QuickMenu_PagePose(0,&x,&s,&a,&z) && fabsf(x)<.01f && z==0);
    assert(QuickMenu_PagePose(1,&x,&s,&a,&z) && x<0 && z==0);
    assert(QuickMenu_PagePose(2,&x,&s,&a,&z) && x>0 && z==1);
    clockMs+=90;QM_SampleRing(clockMs);
    assert(QuickMenu_PagePose(0,&x,&s,&a,&z) && x>90 && z==0);
    assert(QuickMenu_PagePose(1,&x,&s,&a,&z) && x< -90 && z==0);
    /* R2 again: item returns from right, map stays left. */
    QM_TurnRing(1,clockMs);clockMs+=90;
    assert(QuickMenu_PagePose(0,&x,&s,&a,&z) && x>0 && x<91 && z==1);
    assert(QuickMenu_PagePose(1,&x,&s,&a,&z) && x< -90 && z==0);
    clockMs+=90;QM_SampleRing(clockMs);
    assert(QuickMenu_PagePose(1,&x,&s,&a,&z) && x< -90 && z==0);
    assert(QuickMenu_PagePose(2,&x,&s,&a,&z) && x>90 && z==0);
    /* From songs to map, the item moves smoothly through the rear. */
    QM_TurnRing(-1,clockMs);clockMs+=180;QM_SampleRing(clockMs);
    QM_TurnRing(-1,clockMs);clockMs+=90;
    assert(QuickMenu_PagePose(0,&x,&s,&a,&z) && fabsf(x)<.01f && z==0);
    clockMs+=90;QM_SampleRing(clockMs);
    QM_TurnRing(1,clockMs);clockMs+=180;QM_SampleRing(clockMs);
    QM_ChangeRing(0,1,1,clockMs);assert(QM_TargetPage()==2 && qmRing.count==2);
    assert(QuickMenu_PagePose(0,&x,&s,&a,&z) && x==0 && s<1 && z==0);
    assert(!QuickMenu_PagePose(1,&x,&s,&a,&z));
    QM_ChangeRing(0,0,1,clockMs);assert(QM_TargetPage()==0 && QM_NearestPage()==0);
    QM_TurnRing(1,clockMs);assert(QM_TargetPage()==0 && QM_NearestPage()==0);
}
""")
    def test_original_heart_color_cycle(self):
        pages=(ROOT/'pages.inc').read_text()
        heart=pages[pages.index('static void QM_HeartColor'):pages.index('static Gfx* QM_Counters')]
        check(COMMON.replace('static float QM_Unit','float QM_Unit')+r"""
static u32 clockMs;
u32 QuickMenu_NowMs(void){return clockMs;}
#define ZREG(i) 20
"""+heart+r"""
int main(void){
    int r,g,b,a;
    QM_HeartColor(&r,&g,&b,&a);
    clockMs=660;QM_HeartColor(&r,&g,&b,&a);
    assert(r==255 && g==0 && b==0 && a==255);
    clockMs=1320;QM_HeartColor(&r,&g,&b,&a);
    assert(r==255 && g==70 && b==0 && a==150);
    clockMs=2640;QM_HeartColor(&r,&g,&b,&a);
    assert(r==255 && g==0 && b==0 && a==255);
}
""")
    def test_save(self):
        check(COMMON.replace('static float QM_Unit','float QM_Unit')+r"""
typedef int PlayState;
typedef struct {struct {int button,stick_x;} cur,press;} Input;
enum {BTN_B=1,BTN_START=2,BTN_A=4,BTN_DLEFT=8,BTN_DRIGHT=16,NA_SE_SY_CURSOR,NA_SE_SY_CANCEL,NA_SE_SY_PIECE_OF_HEART};
static int qmSaving,qmYes,writes,enabled=1,lastSound;
static u32 qmSavedAt,clockMs;
u32 QuickMenu_NowMs(void){return clockMs;}
int QuickMenu_SaveEnabled(void){return enabled;}
void QM_Sound(int n){lastSound=n;}
void Play_PerformSave(PlayState* p){writes++;}
#define CVarGetInteger(k,v) (v)
"""+MENU[MENU.index('static int QM_SaveTick'):MENU.index('static void QM_MapMove')]+r"""
int main(void){
    Input in={0};PlayState play=0;
    qmSaving=qmYes=1;in.press.button=BTN_B|BTN_A;
    assert(QM_SaveTick(&play,&in,0) && !qmSaving && !writes);
    qmSaving=1;qmYes=0;in.press.button=BTN_A;in.cur.stick_x=52;
    assert(QM_SaveTick(&play,&in,0) && !writes && !qmSaving && lastSound==NA_SE_SY_CANCEL);
    qmSaving=1;in.cur.stick_x=-52;
    assert(QM_SaveTick(&play,&in,0) && writes==1 && qmSaving==2);
    in.press.button=0;clockMs=1300;assert(QM_SaveTick(&play,&in,0) && !qmSaving);
    qmSaving=1;enabled=0;in.press.button=BTN_A;
    assert(QM_SaveTick(&play,&in,0) && !qmSaving && writes==1);
}
""")
    def test_mapping(self):
        patch=(ROOT/'apply.py').read_text()
        for action,mask in [('TOGGLE','01000000'),('MAP','02000000'),('MUSIC','04000000')]:
            self.assertIn('BTN_QUICKMENU_'+action+' ((CONTROLLERBUTTONS_T)0x'+mask+')',patch)
            self.assertIn('portIndex, BTN_QUICKMENU_'+action+')',patch)
        self.assertNotIn('BTN_QUICKMENU_LEFT',patch)
        self.assertNotIn('BTN_QUICKMENU_RIGHT',patch)
        self.assertIn('SDLAxisDirectionToButtonMapping',patch)
        tick=MENU.split('static int QM_Tick(')[1]
        self.assertLess(tick.index('if(QM_SongTick())'),tick.index('if(mapEdge'))
        self.assertIn('if(mapEdge && qmMapAvailable)',tick)
        self.assertIn('if(selectEdge && qmMusicEnabled)',tick)
