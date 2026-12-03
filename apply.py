from pathlib import Path
import sys, shutil
root=Path(sys.argv[1]).resolve(); here=Path(__file__).resolve().parent
changes={}
def edit(rel, replacements):
    p=root/rel; s=p.read_text(encoding='utf-8'); old=s
    for a,b in replacements:
        if s.count(a)!=1: raise SystemExit(f'Anchor mismatch: {rel}: {a[:100]!r}; no files changed')
        s=s.replace(a,b,1)
    changes[p]=(old,s)
edit('soh/src/code/z_play.c',[( 'void Play_Update(PlayState* play) {', (here/'quickmenu.inc').read_text()+'\nvoid Play_Update(PlayState* play) {'),('void Play_Destroy(GameState* thisx) {','void QuickMenu_Reset(void);\nvoid Play_Destroy(GameState* thisx) {\n    QuickMenu_Reset();'),('    if ((HREG(80) != 10) || (HREG(81) != 0)) {\n        Play_Update(play);','    if (!QM_Tick(play) && ((HREG(80) != 10) || (HREG(81) != 0))) {\n        Play_Update(play);'),('int QuickMenu_GetCount(void) { return qmOpen?qmCount:0; }','int QuickMenu_GetCount(void) { return qmOpen?qmCount:0; }\nvoid QuickMenu_Reset(void) { qmOpen=0; qmCount=0; qmPreviousR3=QuickMenu_R3Down(); }')])
edit('soh/src/code/z_parameter.c', [('void Interface_Draw(PlayState* play) {',(here/'draw.inc').read_text()+'\nvoid Interface_Draw(PlayState* play) {'),('    CLOSE_DISPS(play->state.gfxCtx);\n}\n\nvoid Interface_DrawTotalGameplayTimer','    CLOSE_DISPS(play->state.gfxCtx);\n    QuickMenu_Draw(play);\n}\n\nvoid Interface_DrawTotalGameplayTimer')])
edit('soh/soh/OTRGlobals.cpp',[('extern "C" int Controller_ShouldRumble(size_t slot) {',(here/'r3.inc').read_text()+'\nextern "C" int Controller_ShouldRumble(size_t slot) {')])
# Keep original CMake target name; rename only copied executable after build.
if '--check' in sys.argv: print('All anchors verified; no files changed');sys.exit(0)
for p,(old,s) in changes.items():
    backup=p.with_suffix(p.suffix+'.quickmenu.bak')
    if backup.exists(): raise SystemExit(f'Backup already exists: {backup}')
for p,(old,s) in changes.items():
    shutil.copy2(p,p.with_suffix(p.suffix+'.quickmenu.bak'));p.write_text(s,encoding='utf-8')
print('Applied 3 source files. Build normally, copy resulting soh.exe as soh_QuickMenu.exe.')
