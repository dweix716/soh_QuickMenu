from pathlib import Path
import tempfile, subprocess, unittest

root=Path(__file__).resolve().parents[1]
src=(root/'quickmenu.inc').read_text()
class Score(unittest.TestCase):
    def test_lock_precedes_shortcuts(self):
        t=src.split('static int QM_Tick(')[1]
        for token in ['qmPreviousR3=r3','qmPreviousMap=map','qmPrevSelect=sel']:
            self.assertLess(t.index(token),t.index('if(QM_SongTick())'))
        for token in ['if(mapEdge','if(selectEdge','if(edge){','QM_Confirm(']:
            self.assertLess(t.index('if(QM_SongTick())'),t.index(token))

    def test_native_staff_protocol(self):
        with tempfile.TemporaryDirectory() as d:
            c=Path(d)/'test.c'
            c.write_text(r'''
#include <assert.h>
typedef struct {int state,pos,buttonIndex;} OcarinaStaff;
typedef struct {struct {int button;}press;} Input;
static int qmOpen=1,qmReady=1,qmMapFocus=1,learn=1;
static int gOcarinaSongItemMap[12]={[6]=8},instrument,started;
static struct {int numButtons,buttonsIndex[8];} gOcarinaSongButtons[12];
static OcarinaStaff out,player;
#define CHECK_QUEST_ITEM(x) (learn && (x)>=0)
#define VREG(i) 64
enum {QUEST_SONG_MINUET=6,BTN_B=1,BTN_START=2,NA_SE_SY_OCARINA_ERROR,NA_SE_SY_TRE_BOX_APPEAR,NA_SE_SY_CURSOR};
typedef unsigned u32;
static u32 now;
u32 QuickMenu_NowMs(void){return now;}
int QM_NearestPage(void){return 2;}
int QuickMenu_PageReady(void){return 1;}
void QM_Sound(int id){}
void AudioOcarina_SetInstrument(int i){instrument=i;}
void AudioOcarina_Start(int mask){assert(mask==0x8100);player.state=0xfe;}
void AudioOcarina_SetPlaybackSong(int idx,int count){assert(idx==9 && count==1);started++;out.state=1;}
OcarinaStaff* AudioOcarina_GetPlaybackStaff(void){return &out;}
OcarinaStaff* AudioOcarina_GetPlayingStaff(void){return &player;}
''' + src[src.index('static int qmMusicEnabled'):src.index('static void QM_FocusTarget(')] + r'''
int main(void){
    Input in={{3}};int keys[8];
    qmScore=1;assert(QuickMenu_PlayReady());learn=0;assert(!QuickMenu_PlayReady());learn=1;
    gOcarinaSongButtons[8].numButtons=8;
    qmPhase=QM_LEAD;qmTimer=10;
    for(int i=0;i<9;i++)assert(QM_SongTick() && !started);
    assert(QM_SongTick() && started==1 && instrument==1);
    assert(QuickMenu_SongKeys(keys)==0);
    out.pos=1;out.buttonIndex=4;assert(QM_SongTick());
    assert(QuickMenu_SongKeys(keys)==1 && keys[0]==4 && QuickMenu_SongWidth()==8);
    assert(QuickMenu_KeyAlpha(0)==64);
    for(int i=0;i<40;i++)assert(QM_SongTick() && qmPlayed==1);
    out.pos=8;assert(QM_SongTick() && qmPlayed==8);
    out.state=0;assert(QM_SongTick() && qmPhase==QM_IDLE && !instrument);
    assert(!QM_SongTick() && QuickMenu_PlayReady());
    qmPhase=QM_LEAD;qmTimer=1;assert(QM_SongTick() && instrument);
    now=30001;assert(QM_SongTick());
    assert(!qmPhase && !instrument);
}
''')
            subprocess.run(['cc','-std=c11',str(c),'-o',str(c.with_suffix(''))],check=True)
            subprocess.run([str(c.with_suffix(''))],check=True)
