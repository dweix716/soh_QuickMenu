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
static unsigned mask=4095;
#define CHECK_QUEST_ITEM(x) (learn && (mask & (1u << (((x)-6+6)%12))))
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
    for(mask=0;mask<4096;mask++){
        int first=QM_FirstSong();
        assert((first<0)==(mask==0));
        if(!mask)continue;
        assert(mask & (1u<<first));
        for(int song=0;song<12;song++)if(mask & (1u<<song)){
            for(int d=0;d<4;d++){
                qmSong=song;QM_SongMove(d);
                assert(qmSong>=0 && qmSong<12 && (mask & (1u<<qmSong)));
            }
        }
    }
    mask=(1u<<2)|(1u<<5)|(1u<<10);
    qmSong=2;QM_SongMove(1);assert(qmSong==5);
    QM_SongMove(2);assert(qmSong==10);
    QM_SongMove(0);assert(qmSong==5);
    mask=4095;qmSong=0;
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

    def test_straight_staff_geometry(self):
        draw=(root/'draw.inc').read_text()
        geometry=draw[draw.index('static float QM_StaffX'):draw.index('static Gfx* QM_ScoreTitle')]
        # Run the actual geometry builders with a small display-list recorder.
        with tempfile.TemporaryDirectory() as d:
            c=Path(d)/'staff.c'
            c.write_text(r'''
#include <assert.h>
#include <math.h>
#include <stddef.h>
typedef struct {float x,y;int alpha;} Vtx;
typedef int PlayState,Gfx;
typedef unsigned char u8;
static u8 qmClefTiles[12*4096];
#define gDPPipeSync(cmd) ((void)(cmd))
#define gDPSetTextureFilter(cmd,...) ((void)(cmd))
#define gDPSetCombineMode(cmd,...) ((void)(cmd))
#define gDPSetPrimColor(cmd,l,m,r,g,b,a) do { (void)(cmd);assert((a)==179); } while(0)
#define gDPLoadTextureBlock(cmd,ptr,...) do { (void)(cmd);assert((ptr)==qmClefTiles+(batches-5)*4096); } while(0)
static Vtx pool[512];
static size_t used;
static int batches,count;
static float right=-999;
static Vtx* allocVertices(size_t bytes){
    Vtx* v=pool+used;
    used+=bytes/sizeof(Vtx);
    assert(used<=512);
    return v;
}
static void verify(Vtx* v,int n){
    assert(n>0 && n<=24);
    if(batches<5){
        assert(fabsf(v[0].y-(-46.88f+18.24f*batches))<0.001f);
    }else{
        for(int i=0;i<n;i++){
            if(v[i].x>right)right=v[i].x;
            assert(v[i].alpha==255);
        }
    }
    batches++;
    count=n;
}
#define ARRAY_COUNT(x) (sizeof(x)/sizeof(*x))
#define Graph_Alloc(c,n) allocVertices(n)
#define QM_Vertex(v,x,y,u,t,r,g,b,a) (*(v)=(Vtx){x,y,a})
#define QM_ShapeMode(x) (x)
#define gSPVertex(cmd,v,n,start) do { (void)(cmd);verify(v,n); } while(0)
#define gSP1Quadrangle(cmd,a,b,c,d,f) do { (void)(cmd);assert((a)<count && (b)<count && (c)<count && (d)<count); } while(0)
''' + geometry + r'''
int main(void){
    Gfx buf[256];
    QM_DrawStaff(NULL,buf,255);
    assert(batches==17);
    /* Include the cursor's antialiasing fringe. */
    float radius=18*.5f+6+1.35f;
    assert(fabsf(QM_StaffX(1260)-QM_StaffX(0)-302.4f*.75f)<.001f);
    assert(QM_NoteX(0)-radius-right>4);
    assert(QM_NoteX(5)+radius<QM_StaffX(1218));
    assert(QM_NoteX(1)-QM_NoteX(0)>radius+15*.63f);
    for(int i=0;i<12;i++){
        float line=i<6?-28.64f:7.84f;
        assert(fabsf(QM_NoteY(i)+7.47f*.75f-line)<.001f);
    }
}
''')
            subprocess.run(['cc','-std=c11',str(c),'-o',str(c.with_suffix(''))],check=True)
            subprocess.run([str(c.with_suffix(''))],check=True)

    def test_map_ignores_confirm(self):
        tick=src.split('static int QM_Tick(')[1].split('int QuickMenu_GetCount(')[0]
        self.assertEqual(tick.count('QM_DirectPage(1)'),1)
        self.assertIn('if(mapEdge && qmMapAvailable){QM_DirectPage(1)',tick)

    def test_clef_art(self):
        import base64,zlib
        data=zlib.decompress(base64.b64decode((root/'clef.ia8.b64').read_bytes()))
        self.assertEqual(len(data),4096*12)
        self.assertTrue(any(0<(x&15)<15 for x in data))

    def test_native_score_titles(self):
        draw=(root/'draw.inc').read_text()
        body=draw.split('static Gfx* QM_ScoreTitle(')[1].split('static void QM_DrawScore(')[0]
        self.assertIn('QuickMenu_SongTitle(song)',body)
        self.assertNotIn('LANGUAGE_CHI',body)
        self.assertNotIn('QM_ScoreArt',body)
        lookup=(root/'apply.py').read_text().split("score_title = r'''")[1].split("'''")[0]
        with tempfile.TemporaryDirectory() as d:
            c=Path(d)/'lookup.c'
            c.write_text(r'''
#include <assert.h>
#include <stddef.h>
#define ARRAY_COUNT(a) (sizeof(a)/sizeof(*(a)))
static struct {int language;} gSaveContext;
static void* iconNameTextures[123*LANGS];
''' + lookup + r'''
int main(void){
    int ids[]={96,97,98,99,100,101,90,91,92,93,94,95};
    for(int i=0;i<123*LANGS;i++)iconNameTextures[i]=&iconNameTextures[i];
    for(int l=0;l<LANGS;l++){
        gSaveContext.language=l;
        for(int i=0;i<12;i++)assert(QuickMenu_SongTitle(i)==iconNameTextures[123*l+ids[i]]);
    }
    assert(!QuickMenu_SongTitle(-1) && !QuickMenu_SongTitle(12));
}
''')
            for langs in (4,5):
                subprocess.run(['cc','-std=c11',f'-DLANGS={langs}',str(c),'-o',str(c.with_suffix(''))],check=True)
                subprocess.run([str(c.with_suffix(''))],check=True)
