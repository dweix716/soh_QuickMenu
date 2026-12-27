"""Test the native action-label transition without a Windows game build."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]

STUB = r"""
#include <assert.h>
#include <math.h>
#include <stdint.h>
typedef unsigned char u8;
typedef uint32_t u32;
int QuickMenu_SaveState(void){return 0;}
static int music;
int QuickMenu_MusicFront(void){return music;}
int QuickMenu_PlayReady(void){return 0;}
static u32 now;
u32 QuickMenu_NowMs(void){return now;}
typedef struct { float unk_1F4; } InterfaceContext;
typedef struct { struct { int state, debugState; } pauseCtx; } PlayState;
enum { DO_ACTION_SAVE = 4, DO_ACTION_RETURN = 3, DO_ACTION_DECIDE = 6, DO_ACTION_NONE = 10 };
static int open, visible, map, available, item=1, session, noUI, wreg=8;
static float blend;
int QuickMenu_IsOpen(void){return open;}
int QuickMenu_IsVisible(void){return visible;}
static int canSave;
int QuickMenu_SaveEnabled(void){return canSave;}
int QuickMenu_MapInFront(void){return map;}
int QuickMenu_PageReady(void){return map;}
int QuickMenu_MapFocus(void){return map;}
int QuickMenu_MapAvailable(void){return available;}
int QuickMenu_CanConfirm(void){return item>=0 && !map && (!available || blend<0.5f);}
int QuickMenu_Session(void){return session;}
float QuickMenu_MapBlend(void){return blend;}
int GameInteractor_NoUIActive(void){return noUI;}
#define WREG(x) wreg
static char names[30];
static char* Interface_ActionLabelTexture(int action,int slot){
    assert(slot==4 || slot==5);
    return &names[action];
}
"""

CHECKS = r"""
static void finish(PlayState* play) {
    for(int i=0;i<32;i++) { now+=50; QM_HudPrepare(play,1); }
    assert(!qmHud.phase);
}
int main(void) {
    PlayState play={0};
    InterfaceContext ctx={1234};
    char native;
    QM_HudPrepare(&play,1);
    assert(QM_HudAngle(&ctx)==1234);
    assert(QM_HudATexture(&native)==&native);
    assert(QM_HudBTexture(&native)==&native);
    session++; open=visible=1; QM_HudPrepare(&play,1);
    assert(qmHud.phase==1 && qmHud.angle==0);
    assert(QM_HudBTexture(&native)==&names[3]);
    canSave=1;assert(QM_HudBTexture(&native)==&names[4]);canSave=0;
    for(int i=0;i<3;i++){
        QM_HudPrepare(&play,1);
        assert(qmHud.shown==QM_HUD_GAME);
        assert(fabsf(qmHud.angle-3925.0f*(i+1))<0.01f);
    }
    QM_HudPrepare(&play,1);
    assert(qmHud.phase==2 && qmHud.angle==-15700.0f);
    assert(QM_HudATexture(&native)==&names[6]);
    music=1;assert(QM_HudATexture(&native)==qmPlayEN);music=0;
    assert(QM_HudAAlpha(255)==255);
    finish(&play);
    assert(qmHud.angle==0 && QM_HudAngle(&ctx)==0);
    available=map=1; blend=1; QM_HudPrepare(&play,1); finish(&play);
    assert(QM_HudATexture(&native)==&names[3]);
    assert(QM_HudAAlpha(255)==255 && qmHud.angle==0 && !qmHud.phase);
    map=0; QM_HudPrepare(&play,1); finish(&play);
    assert(QM_HudATexture(&native)==&names[6]);
    assert(QM_HudAAlpha(255)==70 && qmHud.angle==0 && !qmHud.phase);
    blend=0.4f; QM_HudPrepare(&play,1);
    assert(QM_HudAAlpha(255)==32 && !qmHud.phase);
    /* Native timer resets and follows 30 Hz, independently of rendering FPS. */
    u32 start=now;
    const u32 ticks[]={34,67,100,134,167,200,234};
    const int expected[]={64,96,128,160,192,224,255};
    for(int i=0;i<7;i++){
        now=start+ticks[i]; QM_HudPrepare(&play,1);
        assert(QM_HudAAlpha(255)==expected[i]);
        assert(!qmHud.phase && QM_HudATexture(&native)==&names[6]);
    }
    finish(&play);
    assert(QM_HudAAlpha(255)==255);
    assert(QM_HudATexture(&native)==&names[6]);
    open=0; QM_HudPrepare(&play,1);
    assert(QM_HudBTexture(&native)==&native);
    visible=0; finish(&play);
    assert(QM_HudATexture(&native)==&native && QM_HudAngle(&ctx)==1234);
    assert(QM_HudAAlpha(190)==190);
    assert(ctx.unk_1F4==1234);
    visible=0; session++; open=visible=1; item=-1;
    QM_HudPrepare(&play,1); finish(&play);
    assert(QM_HudATexture(&native)==&names[6]);
    assert(QM_HudAAlpha(255)==70 && qmHud.angle==0 && !qmHud.phase);
    noUI=1; QM_HudPrepare(&play,1);
    assert(QM_HudATexture(&native)==&native && QM_HudBTexture(&native)==&native);
    noUI=0; open=0; visible=0; QM_HudPrepare(&play,1);
    assert(!qmHud.phase);
    session++; open=visible=1; item=1; QM_HudPrepare(&play,0);
    assert(QM_HudATexture(&native)==&native && QM_HudBTexture(&native)==&native);
    QM_HudPrepare(&play,1); finish(&play);
    assert(QM_HudATexture(&native)==&names[6]);
    assert(QM_HudAAlpha(255)==255 && QM_HudAAlpha(0)==0);
    item=-1; QM_HudPrepare(&play,1);
    assert(QM_HudATexture(&native)==&names[6] && QM_HudAAlpha(255)==70 && !qmHud.phase);
    item=1; QM_HudPrepare(&play,1);
    assert(QM_HudAAlpha(255)==32);
    now+=100; QM_HudPrepare(&play,1);
    assert(QM_HudAAlpha(255)==128);
    item=-1; QM_HudPrepare(&play,1);
    assert(QM_HudAAlpha(255)==70);
    item=1; QM_HudPrepare(&play,1);
    assert(QM_HudAAlpha(255)==32);
    /* The same elapsed time yields the same opacity at different update rates. */
    QM_HudState a={0}, b={0};
    a.alpha=b.alpha=70;
    for(u32 t=0;t<=200;t+=50) QM_HudUpdateAlpha(&a,1,t);
    for(u32 t=0;t<=200;t+=10) QM_HudUpdateAlpha(&b,1,t);
    assert(a.alpha==224 && b.alpha==224);
    QM_HudUpdateAlpha(&a,1,1000);
    assert(a.alpha==255);
    play.pauseCtx.state=1; QM_HudPrepare(&play,1);
    assert(QM_HudAngle(&ctx)==1234 && QM_HudBTexture(&native)==&native);
    return 0;
}
"""

class HudTests(unittest.TestCase):
    def test_native_transition(self):
        with tempfile.TemporaryDirectory() as d:
            test=Path(d)/'test.c'
            test.write_text(STUB+(ROOT/'hud.inc').read_text()+CHECKS)
            exe=Path(d)/'test'
            subprocess.run(['cc','-std=c99','-Wall','-Wextra','-Werror',str(test),'-lm','-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True)

if __name__=='__main__':
    unittest.main()

