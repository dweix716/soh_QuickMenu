"""Compile the actual shared C logic against minimal state fixtures."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
menu = (ROOT / "quickmenu.inc").read_text(encoding="utf-8")
draw = (ROOT / "draw.inc").read_text(encoding="utf-8")


def part(src, start, end):
    i = src.index(start)
    return src[i:src.index(end, i)]


class V10(unittest.TestCase):
    @unittest.skipUnless(shutil.which("c++"), "requires C++")
    def test_render_frames(self):
        source = r"""
#include <unordered_map>
#include <chrono>
#include <math.h>
#include <cassert>
struct Mtx {};
struct MtxF {float mf[4][4];};
static bool is_recording=true;
static MtxF mat;
static MtxF* Matrix_GetCurrent(){return &mat;}
#include "scroll.inc"
#include "motion.inc"
int main(){
    Mtx ring, icon, world;
    std::unordered_map<Mtx*,MtxF> out;
    out[&world].mf[3][0]=123;
    int session=0;
    for(int fps : {30,60,90,120,144,165,240}){
        ++session;
        float previous=0;
        for(int frame=0;frame<=40;frame++){
            QM_BeginFrame();
            QuickMenu_SetPoseTime(frame*50u);
            float x=123+3*cosf(frame*0.157079633f);
            mat.mf[3][0]=x;
            mat.mf[0][0]=x/128;
            QuickMenu_RecordPose(&ring,1,session);
            QuickMenu_RecordPose(&icon,220,session);
            out[&ring]=out[&icon]=mat;
            for(int f=1;f<fps;f++){
                float t=(float)f/fps;
                QM_InterpolatePoses(out,t);
                float v=out[&ring].mf[3][0];
                assert(v==out[&icon].mf[3][0] && isfinite(v));
                assert(out[&world].mf[3][0]==123);
                if(frame==0)assert(v==x);
                else assert(v>=fminf(x,previous)-.00003f && v<=fmaxf(x,previous)+.00003f);
            }
            previous=x;
        }
        QM_BeginFrame();
        out[&ring].mf[3][0]=9;
        QM_InterpolatePoses(out,.5f);
        assert(out[&ring].mf[3][0]==9);
    }
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            exe = str(Path(tmp) / "motion")
            subprocess.run(["c++", "-std=c++17", "-I", str(ROOT), "-x", "c++", "-", "-o", exe],
                           input=source, text=True, check=True)
            subprocess.run([exe], check=True)

    @unittest.skipUnless(shutil.which("cc"), "requires a C compiler")
    def test_shared_logic(self):
        source = r"""
#include <assert.h>
#include <math.h>
#include <string.h>
#include <stdint.h>
typedef uint32_t u32;
typedef unsigned char u8;
static int qmCount[4]={3,8,3,7},qmDir,qmIndex,qmLastDir=-1,qmLastIndex=-1;
static u32 qmRepeatDue;
struct { int type,value,slot; } qmEntries[4][32];
struct { int fileNum; struct {u32 rooms;} sceneFlags[10]; } gSaveContext;
#define QM_AnimSetting(a,b,c,d) (b)
#define QuickMenu_NowMs() 0
enum {EQUIP_TYPE_SWORD,EQUIP_TYPE_SHIELD,EQUIP_TYPE_TUNIC,EQUIP_TYPE_BOOTS};
enum {SWORD_TOGGLE_NONE,SWORD_TOGGLE_CHILD,SWORD_TOGGLE_BOTH_AGES};
enum {EQUIP_VALUE_SHIELD_NONE=0,EQUIP_VALUE_SWORD_NONE=0,EQUIP_VALUE_TUNIC_KOKIRI=1,
      EQUIP_VALUE_BOOTS_KOKIRI=1,EQUIP_VALUE_SWORD_MASTER=2,EQUIP_VALUE_SWORD_BIGGORON=3};
int current,enabled,child,testSwordMode,master;
#define LINK_IS_CHILD child
#define CUR_EQUIP_VALUE(t) current
#define CHECK_OWNED_EQUIP(t,v) master
#define CVAR_ENHANCEMENT(s) (s)
#define CVarGetInteger(s,d) (strcmp(s,"SwordToggle")==0?testSwordMode:enabled)
typedef struct {int sceneNum; struct {int mapRoomNum,mapPaletteIndex;} interfaceCtx;} PlayState;
struct Map {int maxPaletteCount[10],paletteRoom[10][8][14],roomPalette[10][32];} map,*gMapData=&map;
#define VREG(n) 6
#define CHECK_DUNGEON_ITEM(t,m) 1
#define SCENE_DEKU_TREE 0
#define SCENE_TREASURE_BOX_SHOP 16
u32 gBitFlags[32]={1};
"""
        source += part(menu, "static float QM_Unit(", "static float QM_Progress")
        source += part(menu, "static int qmScrollMode", "static void QM_Confirm")
        source += part(draw, "static float QM_ArmFirst", "static float QM_ArmExtent")
        source += part(draw, "typedef struct { float offset,scale", "enum { QM_RING_EDGES")
        source += part(draw, "enum { QM_RING_EDGES", "static void QM_DrawBubble")
        source += part(draw, "static int QM_IsRoomPaletteIndex", "\n")
        source += "\n"
        source += part(draw, "static int QM_MapPalette", "/* Native pause")
        source += r"""
int main(void){
    int entry;
    assert(QM_RING_EDGES==64);
    for(int i=0;i<=QM_RING_EDGES;i++){
        float x,y,mx,my;
        QM_RingPoint(i,&x,&y);
        QM_RingPoint(QM_RING_EDGES-i,&mx,&my);
        assert(fabsf(x+mx)<.00001f && fabsf(y-my)<.00001f);
        float r=hypotf(x,y);
        assert(fabsf(r-((i==0||i==QM_RING_EDGES)?1.36f:1.f))<.00001f);
        if(i==1)assert(fabsf(y-.965925826f)<.00001f);
    }
    qmWrapMode=1; QM_AxisInit();
    /* Long holds must preserve cycle parity and the sampled position
       even after a negative rebase. */
    for(int sign=-1;sign<=1;sign+=2){
        int count=QuickMenu_AxisCount(0),start=sign*(4*count+1);
        qmAxisTarget[0]=start;qmAxisFrom[0]=(float)start;
        QM_AxisMove(sign==1?1:3,100,125,0);
        int shift=qmAxisTarget[0]-sign-start;
        assert(shift!=0 && shift%(2*count)==0);
        assert(QM_AxisSample(0,100,NULL)==start+shift);
        assert(QM_AxisSample(0,350,NULL)==qmAxisTarget[0]);
    }
    /* Mid-flight taps retain position and velocity even on a reversal. */
    for(int d=0;d<4;d++){
        qmLastDir=-1;
        memset(qmAxisMemory,0,sizeof(qmAxisMemory));
        QM_AxisInit();
        QM_AxisMove(1,0,125,0);
        QM_AxisRelease(50,125);
        float v,w,p=QM_AxisSample(0,100,&v);
        QM_AxisMove(d,100,125,0);
        assert(fabsf(QM_AxisSample(0,100,&w)-p)<.00001f);
        assert(fabsf(w-v)<.000001f && fabsf(v-.00432f)<.000001f);
        assert(QM_AxisSample(0,350,&w)==qmAxisTarget[0] && w==0);
    }
    qmLastDir=-1;
    memset(qmAxisMemory,0,sizeof(qmAxisMemory));
    QM_AxisInit();QM_AxisMove(2,0,125,0);
    float oldV,newV,before=QM_SwapSample(100,&oldV);
    float share=QuickMenu_TransferShare(1,3,100);
    QM_AxisMove(3,100,125,0);
    assert(before==QM_SwapSample(100,&newV) && newV==oldV);
    assert(share==QuickMenu_TransferShare(1,3,100));
    assert(QuickMenu_TransferShare(1,4,350)==1.0f);
    assert(QuickMenu_TransferShare(1,3,350)==0.0f);
    for(int t=100;t<=350;t++){
        float x=QM_SwapSample(t,&newV);
        assert(x>=0 && x<=1 && isfinite(x));
    }
    qmLastDir=-1;
    memset(qmAxisMemory,0,sizeof(qmAxisMemory));
    QM_AxisInit();
    assert(qmAxis==0 && qmAxisTarget[1]==3);
    QM_AxisMove(0,100,125,0);
    assert(qmAxis==1 && qmAxisTarget[1]==3);
    assert(QuickMenu_AxisBlend(225,&entry)==0.5f && entry==3);
    QM_AxisMove(3,225,125,0);
    assert(qmAxis==0 && qmAxisTarget[0]==7 && QuickMenu_AxisBlend(225,0)==0.5f);
    QM_AxisMove(2,500,125,0);
    assert(qmAxisTarget[1]==4);
    QM_AxisMove(1,800,125,0);
    assert(qmAxisTarget[0]==8);
    assert(QM_AxisNext(0,-1,0,3,0)==0 && QM_AxisNext(0,-1,0,3,1)==-1);
    assert(QM_AxisNext(2,1,1,3,0)==2 && QM_AxisNext(0,1,1,1,1)==0);
    qmCount[0]=qmCount[2]=0; QM_AxisMove(0,900,125,0); assert(qmAxis==0);
    for(int t=0;t<=2000;t+=10){
        QM_Bubble a=QM_BubbleState(1,0,0,t,17,32,8),b=QM_BubbleState(0,0,1,t,17,32,8);
        assert(a.offset>23 && a.offset<26 && a.offset==-b.offset && a.amount==1);
        assert(fabsf(a.scale-.8f)<.0001f);
        float f=t/2000.f;
        assert(fabsf(QM_BubbleState(0,0,f,t,24,32,8).amount+
                     QM_BubbleState(1,0,f,t,24,32,8).amount-1)<.0001f);
    }
    current=3;assert(QM_EquipChoice(1,3)==3);enabled=1;
    assert(QM_EquipChoice(1,3)==0 && QM_EquipChoice(1,2)==2);
    assert(QM_EquipChoice(2,3)==1 && QM_EquipChoice(3,3)==1);
    assert(QM_EquipChoice(0,3)==3);master=1;assert(QM_EquipChoice(0,3)==2);
    testSwordMode=SWORD_TOGGLE_CHILD;assert(QM_EquipChoice(0,3)==2);
    child=1;assert(QM_EquipChoice(0,3)==0);
    child=0;testSwordMode=SWORD_TOGGLE_BOTH_AGES;assert(QM_EquipChoice(0,3)==0);
    for(int m=0;m<10;m++){
        u8 pal[32];PlayState p={m,{0,5}};
        map.maxPaletteCount[m]=1;map.roomPalette[m][0]=5;
        gSaveContext.sceneFlags[m].rooms=1;
        for(int r=0;r<=43;r++){
            p.interfaceCtx.mapRoomNum=r;
            assert(QM_MapPalette(&p,m,6,pal)==5 && QM_MapPalette(&p,m,5,pal)==-1);
        }
        gSaveContext.sceneFlags[m].rooms=0;assert(QM_MapPalette(&p,m,6,pal)==-1);
    }
    return 0;
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            exe = str(Path(tmp) / "logic")
            subprocess.run(["cc", "-std=c11", "-x", "c", "-", "-lm", "-o", exe],
                           input=source, text=True, check=True)
            subprocess.run([exe], check=True)


if __name__ == "__main__":
    unittest.main()
