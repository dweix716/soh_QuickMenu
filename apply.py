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
edit('soh/src/code/z_play.c',[( 'void Play_Update(PlayState* play) {', (here/'quickmenu.inc').read_text()+'\nvoid Play_Update(PlayState* play) {'),('void Play_Destroy(GameState* thisx) {','void QuickMenu_Reset(void);\nvoid Play_Destroy(GameState* thisx) {\n    QuickMenu_Reset();'),('    if ((HREG(80) != 10) || (HREG(81) != 0)) {\n        Play_Update(play);','    if (!QM_Tick(play) && ((HREG(80) != 10) || (HREG(81) != 0))) {\n        Play_Update(play);')])
edit('soh/src/code/z_parameter.c', [('void Interface_Draw(PlayState* play) {',(here/'draw.inc').read_text()+'\nvoid Interface_Draw(PlayState* play) {'),('    CLOSE_DISPS(play->state.gfxCtx);\n}\n\nvoid Interface_DrawTotalGameplayTimer','    CLOSE_DISPS(play->state.gfxCtx);\n    QuickMenu_Draw(play);\n}\n\nvoid Interface_DrawTotalGameplayTimer')])
edit('soh/soh/OTRGlobals.cpp',[('extern "C" int Controller_ShouldRumble(size_t slot) {',(here/'r3.inc').read_text()+'\nextern "C" int Controller_ShouldRumble(size_t slot) {')])
edit('soh/soh/SohGui/SohMenuEnhancements.cpp',[('    AddWidget(path, "Equipment", WIDGET_SEPARATOR_TEXT);', '    AddWidget(path, "QuickMenu", WIDGET_SEPARATOR_TEXT);\n    AddWidget(path, "QuickMenu Candidates: %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.Count"))\n        .Options(IntSliderOptions().Min(3).Max(8).DefaultValue(5));\n    AddWidget(path, "QuickMenu Icon size: %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.IconSize"))\n        .Options(IntSliderOptions().Min(16).Max(36).DefaultValue(24));\n    AddWidget(path, "QuickMenu Center size: %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.CenterSize"))\n        .Options(IntSliderOptions().Min(20).Max(48).DefaultValue(32));\n    AddWidget(path, "QuickMenu Icon gap: %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.Gap"))\n        .Options(IntSliderOptions().Min(4).Max(20).DefaultValue(8));\n    AddWidget(path, "QuickMenu Center X: %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.X"))\n        .Options(IntSliderOptions().Min(80).Max(240).DefaultValue(160));\n    AddWidget(path, "QuickMenu Center Y: %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.Y"))\n        .Options(IntSliderOptions().Min(80).Max(160).DefaultValue(120));\n    AddWidget(path, "QuickMenu Ammo size: %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.AmmoSize"))\n        .Options(IntSliderOptions().Min(6).Max(12).DefaultValue(8));\n    AddWidget(path, "QuickMenu Inactive opacity: %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.Alpha"))\n        .Options(IntSliderOptions().Min(60).Max(255).DefaultValue(180));\n    AddWidget(path, "QuickMenu Ammo X: %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.AmmoX"))\n        .Options(IntSliderOptions().Min(0).Max(4).DefaultValue(0));\n    AddWidget(path, "QuickMenu Ammo Y: %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.AmmoY"))\n        .Options(IntSliderOptions().Min(0).Max(4).DefaultValue(0));\n    AddWidget(path, "QuickMenu Scroll repeat frames: %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.Repeat"))\n        .Options(IntSliderOptions().Min(2).Max(12).DefaultValue(5));\n    AddWidget(path, "Equipment", WIDGET_SEPARATOR_TEXT);')])
# Keep original CMake target name; rename only copied executable after build.
if '--check' in sys.argv: print('All anchors verified; no files changed');sys.exit(0)
for p,(old,s) in changes.items():
    backup=p.with_suffix(p.suffix+'.quickmenu.bak')
    if backup.exists(): raise SystemExit(f'Backup already exists: {backup}')
for p,(old,s) in changes.items():
    shutil.copy2(p,p.with_suffix(p.suffix+'.quickmenu.bak'));p.write_text(s,encoding='utf-8')
print('Applied 4 source files. Build normally, copy resulting soh.exe as soh_QuickMenu.exe.')
