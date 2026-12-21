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
