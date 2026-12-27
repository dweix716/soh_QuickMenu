"""Exercise the C/C++ scroll geometry and render phase without the game assets."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]

HARNESS = r"""
#include <cassert>
#include <chrono>
#include <cmath>
#include <unordered_map>
#include <cstdio>
struct Mtx {};
struct MtxF {float mf[4][4];};
using Poses = std::unordered_map<Mtx*,MtxF>;
static bool is_recording=true;
static MtxF mat;
static MtxF* Matrix_GetCurrent(){return &mat;}
#include "scroll.inc"
#include "motion.inc"

static void geometry(){
    for(int base=16;base<=36;base++){
        assert(QM_IconScale(base,base)==1.f/16);
        for(int center=20;center<=48;center++){
            for(int i=0;i<=100;i++){
                float size=QM_ScrollSize(i/100.f,base,center);
                float scale=16*QM_IconScale(size,base);
                for(int badge : {6,12,16,24}){
                    int classic=badge<base?badge:base;
                    assert(fabsf(classic*scale-classic*size/base)<.00002f);
                }
            }
        }
    }
    for(int size : {16,24,36}) for(int center : {20,32,48}) for(int gap : {4,8,20}){
        assert(QM_ScrollSize(0,size,center)==center);
        assert(QM_ScrollSize(1,size,center)==size);
        assert(fabsf(QM_ScrollSize(.001f,size,center)-center)<.00011f);
        assert(fabsf(QM_ScrollSize(.999f,size,center)-size)<.00011f);
        for(int i=-2000;i<=2000;i++){
            float rel=i/1000.f;
            float a=QM_ScrollDistance(rel,size,center,gap);
            float b=QM_ScrollDistance(rel+1,size,center,gap);
            float w=QM_ScrollSize(fabsf(rel),size,center);
            float z=QM_ScrollSize(fabsf(rel+1),size,center);
            assert(fabsf(b-a-(w+z)*.5f-gap)<.00005f);
            assert(a==-QM_ScrollDistance(-rel,size,center,gap));
        }
    }
}
static Mtx icons[2],world;
static MtxF current[2];
static void tick(int session,int axis,unsigned clock,float pos,float v,int target,float first){
    QM_BeginFrame();
    QuickMenu_SetPoseTime(clock);
    QuickMenu_RecordRow(session,axis,160,120,24,32,8,20,1,target,pos,v);
    for(int i=0;i<2;i++){
        float rel=first+i;
        float sz=QM_ScrollSize(fabsf(rel),24,32);
        float d=QM_ScrollDistance(rel,24,32,8);
        mat={};
        mat.mf[0][0]=mat.mf[1][1]=sz/(16*24);
        mat.mf[2][2]=mat.mf[3][3]=1;
        mat.mf[3][0]=(axis?0:d)-sz/2;
        mat.mf[3][1]=(axis?-d:0)+sz/2;
        current[i]=mat;
        QuickMenu_RecordPose(&icons[i],200+2*i,session);
        QuickMenu_RecordSlot(200+2*i,rel);
    }
}
static float draw(int axis,float t,double now,float first){
    Poses out;
    out[&world].mf[3][0]=123;
    if(t<1) for(auto& icon:icons) out[&icon]={};
    QM_InterpolatePoses(out,t);
    QM_PresentScrollAt(out,t,now);
    assert(out[&world].mf[3][0]==123);
    float x[2],s[2];
    for(int i=0;i<2;i++){
        auto& m=out.count(&icons[i])?out.at(&icons[i]):current[i];
        s[i]=m.mf[0][0]*(16*24);
        x[i]=(axis?-m.mf[3][1]:m.mf[3][0])+s[i]/2;
        assert(fabsf(x[i]-QM_ScrollDistance(first+i,24,32,8))<.0003f);
        assert(fabsf(s[i]-QM_ScrollSize(fabsf(first+i),24,32))<.0001f);
        assert(m.mf[0][0]==m.mf[1][1]);
    }
    assert(fabsf(x[1]-x[0]-(s[0]+s[1])/2-8)<.0001f);
    return qmFrames[qmCurrent].row.shown;
}
static void cadence(int session,int fps,int axis,int dir){
    int rem=0,clock=0;
    const float v=.008f*dir;
    tick(session,axis,0,0,v,dir,4*dir);
    int frames=0;
    for(int n=0;n<20;n++){
        int span=(n%2==0?45:55);
        float pos=(clock+span)*v;
        tick(session,axis,clock+span,pos,v,dir*(int(fabsf(pos))+2),4*dir-pos);
        while(rem+20<=fps){
            rem+=20;
            float t=float(rem)/fps;
            float at=clock+t*span;
            draw(axis,t,at,4*dir-at*v);
            frames++;
        }
        rem-=fps;
        clock+=span;
    }
    assert(frames==fps);
}
// Compare render phase increments against uncorrected logic samples when
// 45/55 ms ticks alternate and rendering stays evenly paced.
static void jitter(int session,int fps,int dir){
    int rem=0,clock=0;
    const float v=.008f*dir;
    tick(session,0,0,0,v,dir,0);
    float last=0,raw=0;
    double err=0,baseline=0;
    for(int n=0;n<40;n++){
        int span=(n%2==0?45:55);
        float pos=(clock+span)*v;
        tick(session,0,clock+span,pos,v,dir*(int(fabsf(pos))+2),-pos);
        while(rem+20<=fps){
            rem+=20;
            float t=float(rem)/fps;
            Poses out;
            QM_PresentScrollAt(out,t,(n+double(t))*50);
            float shown=qmFrames[qmCurrent].row.shown;
            float nominal=(clock+span*t)*v;
            assert((shown-last)*dir>=0 && fabsf(shown-nominal)<=fabsf(v)*12+.00001f);
            float ideal=1000*v/fps;
            if(n>=4){
                err+=fabsf((shown-last)-ideal);
                baseline+=fabsf((nominal-raw)-ideal);
            }
            last=shown;raw=nominal;
        }
        rem-=fps;
        clock+=span;
    }
    assert(baseline>0 && err<baseline*.5);
}
static void transitions(){
    Poses out;
    tick(500,0,0u-25u,-81.0f,-.008f,-82,0);
    tick(500,0,25,38.6f,-.008f,38,.4f);
    assert(qmFrames[qmCurrent].span==50);
    assert(qmFrames[qmCurrent].row.steady);
    draw(0,.5f,0,.2f);
    draw(0,1,25,.4f);
    tick(500,0,75,38.4f,0,38,.6f);
    draw(0,1,75,.6f);
    tick(500,0,125,38.8f,.008f,39,.2f);
    float last=38.4f;
    for(int i=1;i<=10;i++){
        QM_PresentScrollAt(out,i/10.f,75+i*5);
        float now=qmFrames[qmCurrent].row.shown;
        assert(now>=last && now<=38.8f);
        last=now;
    }
    assert(last==38.8f);
    tick(500,0,400,39,0,39,0);
    assert(!qmFrames[qmCurrent].row.paired);
    tick(501,0,450,0,.008f,1,0);
    assert(!qmFrames[qmCurrent].row.paired);
    tick(501,1,500,.4f,.008f,1,-.4f);
    assert(!qmFrames[qmCurrent].row.paired);
    tick(501,1,550,.8f,.008f,1,19.2f); // different copy at the seam
    out.clear();
    QM_PresentScrollAt(out,.5f,525);
    assert(out.empty());
    QM_BeginFrame();
    QuickMenu_PresentScroll(out,.5f);
    assert(out.empty());
}
int main(){
    geometry();
    int session=0;
    for(int fps : {30,60,90,120,144,165,240}) for(int dir : {-1,1}){
        for(int axis : {0,1}) cadence(++session,fps,axis,dir);
        jitter(++session,fps,dir);
    }
    transitions();
}
"""


class V11(unittest.TestCase):
    @unittest.skipUnless(shutil.which("c++"), "requires C++")
    def test_cadence_geometry_and_transitions(self):
        with tempfile.TemporaryDirectory() as tmp:
            exe = str(Path(tmp) / "scroll")
            subprocess.run(["c++", "-std=c++17", "-O2", "-I", str(ROOT), "-x", "c++", "-", "-o", exe],
                           input=HARNESS, text=True, check=True)
            subprocess.run([exe], check=True, cwd=tmp)

    def test_overlays_share_icon_transform(self):
        draw = (ROOT / "draw.inc").read_text(encoding="utf-8")
        icon = draw.split("static void QM_DrawIcon(", 1)[1].split("FrameInterpolation_RecordCloseChild", 1)[0]
        self.assertEqual(icon.count("gSPMatrix("), 1)
        self.assertIn("QM_IconScale(size,baseSize)", icon)
        self.assertEqual(draw.count("QuickMenu_GetSlot(d,n),x,y,sz,size,"), 2)
        self.assertIn("QuickMenu_GetSlot(d,j),x,y,size,size,", draw)
        self.assertIn("QuickMenu_GetCenterSlot(),cx,cy,center,center,", draw)
        self.assertLess(icon.index("Matrix_Scale("), icon.index("AMMO(item)"))
        self.assertLess(icon.index("QM_DrawEquipped("), icon.index("Matrix_Pop()"))
        self.assertIn("#if defined(QUICKMENU_MAP_TRACE)", draw)


if __name__ == "__main__":
    unittest.main()
