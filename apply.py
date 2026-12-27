from pathlib import Path
import sys, shutil, subprocess
root=Path(sys.argv[1]).resolve(); here=Path(__file__).resolve().parent
changes={}
# Official upstream has four languages; the CN fork adds LANGUAGE_CHI.
# Select only the title assets present in the upstream snapshot.
import re
language_header=(root/'soh/include/z64.h').read_text(encoding='utf-8')
has_chinese=bool(re.search(r'\bLANGUAGE_CHI\b', language_header))
geometry=(here/'scroll.inc').read_text(encoding='utf-8')+'\n'
draw_source=geometry+'#define QM_HAS_CHINESE_TITLES '+str(int(has_chinese))+'\n'+(here/'draw.inc').read_text(encoding='utf-8')
draw_source=draw_source.replace('/* @PAGES@ */',(here/'pages.inc').read_text(encoding='utf-8'))
menu_source=(here/'quickmenu.inc').read_text(encoding='utf-8').replace('/* @CAROUSEL@ */',(here/'carousel.inc').read_text(encoding='utf-8'))
print('QuickMenu title assets: '+('CN (5 languages)' if has_chinese else 'official (4 languages)'))
def edit(rel, replacements):
    p=root/rel; backup=p.with_suffix(p.suffix+'.quickmenu.bak')
    original=backup if backup.exists() else p
    s=original.read_text(encoding='utf-8'); old=s
    if backup.exists():
        gitroot=root/'libultraship' if rel.startswith('libultraship/') else root
        gitrel=rel[len('libultraship/'):] if rel.startswith('libultraship/') else rel
        baseline=subprocess.check_output(['git','-C',str(gitroot),'show','HEAD:'+gitrel]).decode('utf-8').replace('\r\n','\n')
        if baseline!=old: raise SystemExit(f'Cached baseline mismatch: {rel}')
    # Match upstream APIs rather than assuming that identical anchors imply identical interfaces.
    # Adapt only injected text; never rewrite native code or the shared .inc files.
    for a,b in replacements:
        if rel == 'soh/src/code/z_play.c' and 'void Audio_PlaySfxGeneral(' in (root/'soh/include/functions.h').read_text(encoding='utf-8'):
            b=b.replace('Audio_PlaySoundGeneral(', 'Audio_PlaySfxGeneral(')
        if rel == 'soh/src/code/z_play.c' and 'void Audio_OcaSetSongPlayback(' in (root/'soh/include/functions.h').read_text(encoding='utf-8'):
            for modern,legacy in [('AudioOcarina_SetInstrument','Audio_OcaSetInstrument'),('AudioOcarina_Start','func_800ECC04'),('AudioOcarina_GetPlayingStaff','Audio_OcaGetPlayingStaff'),('AudioOcarina_GetPlaybackStaff','Audio_OcaGetDisplayingStaff'),('AudioOcarina_SetPlaybackSong','Audio_OcaSetSongPlayback'),('gOcarinaSongButtons','gOcarinaSongNotes'),('.numButtons','.len'),('.buttonsIndex','.notesIdx'),('staff->buttonIndex','staff->noteIdx')]:
                b=b.replace(modern,legacy)
        # Keep the ASCII QuickMenu labels in both builds for the controller editor font.
        if rel == 'soh/soh/Enhancements/controls/SohInputEditorWindow.cpp' and 'Ship::Context::GetRawInstance()' in old:
            b=b.replace('Ship::Context::GetInstance()', 'Ship::Context::GetRawInstance()')
        # Official 9.3.2 libultraship already registers framebuffer texture IDs.
        # Match the entire native block, not just a generic SelectTexture call.
        if rel == 'libultraship/src/fast/backends/gfx_opengl.cpp' and a == '    SelectTexture(tile, mFrameBuffers[fb_id].clrbuf);' and not has_chinese:
            newer = """    GLuint texId = mFrameBuffers[fb_id].clrbuf;
    // Ensure the textures metadata vector can hold this FB texture handle.
    // FB color buffers are created outside NewTexture(), so the vector may
    // not have been resized for them yet.
    if (texId >= textures.size()) {
        textures.resize((size_t)texId + 1);
    }
    SelectTexture(tile, texId);"""
            if s.count(newer) == 1:
                a = newer
                # Preserve the native allocation guard; extend it with the same
                # size/filter metadata and binding repair as the CN backend.
                b = b.replace('    textures.resize(std::max(textures.size(), (size_t)fb.clrbuf + 1));',
                              '    if (fb.clrbuf >= textures.size()) {\n        textures.resize((size_t)fb.clrbuf + 1);\n    }')
                print('QuickMenu OpenGL: official framebuffer registration adapter')
        if s.count(a)!=1:
            print(f'Anchor mismatch: {rel}: {a[:100]!r}; matches={s.count(a)}; no files changed', file=sys.stderr)
            if rel.startswith('libultraship/'):
                subprocess.run(['git','-C',str(root/'libultraship'),'rev-parse','HEAD'],check=False)
                needle=next((line.strip() for line in a.splitlines() if line.strip()), '')
                lines=s.splitlines()
                for i,line in enumerate(lines):
                    if needle and needle in line:
                        for j in range(max(0,i-5),min(len(lines),i+6)):
                            print(f'{j+1}: {lines[j]}',file=sys.stderr)
            raise SystemExit(1)
        s=s.replace(a,b,1)
    changes[p]=(old,s)
edit('soh/src/code/z_play.c',[( 'void Play_Update(PlayState* play) {', menu_source+'\nvoid Play_Update(PlayState* play) {'),('void Play_DrawOverlayElements(PlayState* play) {','void Play_DrawOverlayElements(PlayState* play) {\n    QM_BlurScene(play);'),('void Play_Destroy(GameState* thisx) {','void QuickMenu_Reset(void);\nvoid Play_Destroy(GameState* thisx) {\n    QuickMenu_Reset();'),('    if ((HREG(80) != 10) || (HREG(81) != 0)) {\n        Play_Update(play);','    qmGameplayPaused = QM_Tick(play);\n    if (!qmGameplayPaused && ((HREG(80) != 10) || (HREG(81) != 0))) {\n        Play_Update(play);'), ('    if (CVarGetInteger(CVAR_CHEAT("TimeSync"), 0)) {','    if (!qmGameplayPaused && CVarGetInteger(CVAR_CHEAT("TimeSync"), 0)) {')])
# Resolve action text exactly as the corresponding native language loader does.
# Its original state updates remain in the wrapper; extra slots are draw-only.
hud_source=('#define LANGUAGE_CHI_QM 1\n' if has_chinese else '')+(here/'hud.inc').read_text(encoding='utf-8')
hud_path=root/'soh/src/code/z_parameter.c'
hud_backup=hud_path.with_suffix(hud_path.suffix+'.quickmenu.bak')
hud_native=(hud_backup if hud_backup.exists() else hud_path).read_text(encoding='utf-8')
hud_load_start=hud_native.index('void Interface_LoadActionLabel(InterfaceContext* interfaceCtx, u16 action, s16 loadOffset) {')
hud_load_end=hud_native.index('\nvoid Interface_SetDoAction(',hud_load_start)
hud_load=hud_native[hud_load_start:hud_load_end]
hud_lookup,hud_assign=hud_load.split('    char* segment = interfaceCtx->doActionSegment[loadOffset];',1)
hud_lookup=hud_lookup.replace('void Interface_LoadActionLabel(InterfaceContext* interfaceCtx, u16 action, s16 loadOffset) {',
                             'static char* Interface_ActionLabelTexture(u16 action, s16 loadOffset) {',1)
hud_lookup=hud_lookup.replace('static char newName[4][512];','static char newName[6][512];',1)
assert 'newName[6][512]' in hud_lookup
hud_lookup+='    return action != DO_ACTION_NONE ? doAction : gEmptyTexture;\n}\n\n'
hud_wrapper='void Interface_LoadActionLabel(InterfaceContext* interfaceCtx, u16 action, s16 loadOffset) {\n'
hud_wrapper+='    interfaceCtx->doActionSegment[loadOffset] = Interface_ActionLabelTexture(action, loadOffset);\n'
hud_wrapper+='    gSegments[7] = interfaceCtx->doActionSegment[loadOffset];\n}\n'
hud_source += r'''
static void QM_DrawActionLabel(PlayState* play,void* texture){
#ifdef LANGUAGE_CHI_QM
    if(texture==qmPlayCN){
        Vtx* vertices=Graph_Alloc(play->state.gfxCtx,4*sizeof(Vtx));
        memcpy(vertices,&play->interfaceCtx.actionVtx[4],4*sizeof(Vtx));
        for(int i=0;i<4;i++){vertices[i].v.tc[0]*=2;vertices[i].v.tc[1]*=2;}
        OPEN_DISPS(play->state.gfxCtx);
        gSPVertex(OVERLAY_DISP++,vertices,4,0);
        gDPLoadTextureBlock_4b(OVERLAY_DISP++,texture,G_IM_FMT_IA,96,32,0,G_TX_NOMIRROR|G_TX_WRAP,G_TX_NOMIRROR|G_TX_WRAP,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
        gSP1Quadrangle(OVERLAY_DISP++,0,2,3,1,0);
        CLOSE_DISPS(play->state.gfxCtx);
        return;
    }
#endif
    Interface_DrawActionLabel(play->state.gfxCtx,texture);
}
'''
hud_button='void Interface_DrawActionButton(PlayState* play, f32 x, f32 y) {'
hud_rotate='    Matrix_RotateX(interfaceCtx->unk_1F4 / 10000.0f, MTXMODE_APPLY);'
hud_native_angle='Matrix_RotateX(QM_HudAngle(interfaceCtx) / 10000.0f, MTXMODE_APPLY);'
hud_a_draw="""        if ((interfaceCtx->unk_1EC < 2) || (interfaceCtx->unk_1EC == 3)) {
            Interface_DrawActionLabel(play->state.gfxCtx, interfaceCtx->doActionSegment[0]);
        } else {
            Interface_DrawActionLabel(play->state.gfxCtx, interfaceCtx->doActionSegment[1]);
        }"""
hud_b_tex='gDPLoadTextureBlock_4b(OVERLAY_DISP++, interfaceCtx->doActionSegment[1], G_IM_FMT_IA, DO_ACTION_TEX_WIDTH(),'
hud_prepare='    if (GameInteractor_NoUIActive()) {\n        return;\n    }\n\n    OPEN_DISPS(play->state.gfxCtx);\n\n    gSPSegment(OVERLAY_DISP++, 0x02, interfaceCtx->parameterSegment);'
hud_rot_button='    Matrix_Translate(-137.0f + x, 97.0f - y, XREG(18) / 10.0f, MTXMODE_NEW);\n    Matrix_Scale(1.0f, 1.0f, 1.0f, MTXMODE_APPLY);\n'+hud_rotate
hud_rot_label='        Matrix_Translate(-138.0f + rAIconX, rAIconY, WREG(46 + languageOffset) / 10.0f, MTXMODE_NEW);\n        Matrix_Scale(1.0f, 1.0f, 1.0f, MTXMODE_APPLY);\n    '+hud_rotate
hud_patches=[
    ('void Interface_DrawItemButtons(PlayState* play) {','extern int QuickMenu_SaveState(void);\nvoid Interface_DrawItemButtons(PlayState* play) {'),
    ('bButtonColor.r, bButtonColor.g, bButtonColor.b, interfaceCtx->bAlpha);',
     'bButtonColor.r, bButtonColor.g, bButtonColor.b, QuickMenu_SaveState()?70:interfaceCtx->bAlpha);'),
    ('    // C-Left Button Color & Texture',
     '    if (QuickMenu_SaveState()) {\n        gDPSetPrimColor(OVERLAY_DISP++, 0, 0, 255, 30, 30, 255);\n        gSPWideTextureRectangle(OVERLAY_DISP++, (PosX_BtnB-BBtnScaled-4)*4, PosY_BtnB*4, (PosX_BtnB-4)*4, (PosY_BtnB+BBtnScaled)*4, G_TX_RENDERTILE, 0, 0, BBtn_factor, BBtn_factor);\n    }\n    // C-Left Button Color & Texture'),
    ('            R_B_LABEL_DD = (1 << 10) / (WREG(37 + languageOffset) / 100.0f);',
     '            R_B_LABEL_DD = (1 << 10) / (WREG(37 + languageOffset) / 100.0f);\n            if (QuickMenu_SaveState()) {\n                gDPSetPrimColor(OVERLAY_DISP++, 0, 0, 255, 255, 255, 255);\n                gDPLoadTextureBlock_4b(OVERLAY_DISP++, Interface_ActionLabelTexture(DO_ACTION_RETURN, 3), G_IM_FMT_IA, DO_ACTION_TEX_WIDTH(), DO_ACTION_TEX_HEIGHT(), 0, G_TX_NOMIRROR|G_TX_WRAP, G_TX_NOMIRROR|G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);\n                gSPWideTextureRectangle(OVERLAY_DISP++, (BbtnPosX-36)*4, BbtnPosY*4, (BbtnPosX-36+DO_ACTION_TEX_WIDTH())*4, (BbtnPosY+DO_ACTION_TEX_HEIGHT())*4, G_TX_RENDERTILE, 0, 0, R_B_LABEL_DD, R_B_LABEL_DD);\n                gDPPipeSync(OVERLAY_DISP++);\n                gDPSetPrimColor(OVERLAY_DISP++, 0, 0, 255, 255, 255, 70);\n                gDPLoadTextureBlock_4b(OVERLAY_DISP++, QM_HudBTexture(interfaceCtx->doActionSegment[1]), G_IM_FMT_IA, DO_ACTION_TEX_WIDTH(), DO_ACTION_TEX_HEIGHT(), 0, G_TX_NOMIRROR|G_TX_WRAP, G_TX_NOMIRROR|G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);\n            }'),
    (hud_load,hud_lookup+hud_wrapper),
    (hud_button,hud_source+'\n'+hud_button),
    (hud_rot_button,hud_rot_button.replace('Matrix_RotateX(interfaceCtx->unk_1F4 / 10000.0f, MTXMODE_APPLY);',hud_native_angle)),
    (hud_rot_label,hud_rot_label.replace('Matrix_RotateX(interfaceCtx->unk_1F4 / 10000.0f, MTXMODE_APPLY);',hud_native_angle)),
    (hud_prepare,'    if (QuickMenu_SaveState()) fullUi = true;\n    QM_HudPrepare(play, fullUi);\n'+hud_prepare),
    ('        if (!(interfaceCtx->unk_1FA)) {','        if (!(interfaceCtx->unk_1FA) && !qmHud.showReturn) {'),
    (hud_b_tex,hud_b_tex.replace('interfaceCtx->doActionSegment[1]','QM_HudBTexture(interfaceCtx->doActionSegment[1])')),
    ('aButtonColor.r, aButtonColor.g, aButtonColor.b, interfaceCtx->aAlpha);',
     'aButtonColor.r, aButtonColor.g, aButtonColor.b, QM_HudAAlpha(interfaceCtx->aAlpha));'),
    ('255, 255, 255, interfaceCtx->aAlpha);\n        gDPSetEnvColor(OVERLAY_DISP++, 0, 0, 0, 0);\n        Matrix_Translate(-138.0f',
     '255, 255, 255, QM_HudAAlpha(interfaceCtx->aAlpha));\n        gDPSetEnvColor(OVERLAY_DISP++, 0, 0, 0, 0);\n        Matrix_Translate(-138.0f'),
    (hud_a_draw,hud_a_draw.replace('Interface_DrawActionLabel(play->state.gfxCtx,','QM_DrawActionLabel(play,').replace('interfaceCtx->doActionSegment[0]','QM_HudATexture(interfaceCtx->doActionSegment[0])').replace('interfaceCtx->doActionSegment[1]','QM_HudATexture(interfaceCtx->doActionSegment[1])')),
]
edit('soh/src/code/z_parameter.c', [('void Interface_Draw(PlayState* play) {','extern int QuickMenu_IsGameplayPaused(void);\n'+draw_source+'\nvoid Interface_Draw(PlayState* play) {'),('    CLOSE_DISPS(play->state.gfxCtx);\n}\n\nvoid Interface_DrawTotalGameplayTimer','    CLOSE_DISPS(play->state.gfxCtx);\n    if (!QuickMenu_SaveState()) QuickMenu_Draw(play);\n}\n\nvoid Interface_DrawTotalGameplayTimer'),
('        if (fullUi) {\n            Interface_DrawItemButtons(play);\n        }','        if (QuickMenu_SaveState()) QuickMenu_Draw(play);\n        if (fullUi) {\n            Interface_DrawItemButtons(play);\n        }'),
('        if ((play->pauseCtx.state == 0) && (play->pauseCtx.debugState == 0)) {\n            if (gSaveContext.minigameState != 1) {',
     '        if (!QuickMenu_IsGameplayPaused() && (play->pauseCtx.state == 0) && (play->pauseCtx.debugState == 0)) {\n            if (gSaveContext.minigameState != 1) {'),
    ('        if ((gSaveContext.subTimerState == SUBTIMER_STATE_RESPAWN) &&',
     '        if (!QuickMenu_IsGameplayPaused() && (gSaveContext.subTimerState == SUBTIMER_STATE_RESPAWN) &&'),
    ('        if ((play->pauseCtx.state == 0) && (play->pauseCtx.debugState == 0) &&\n            (play->gameOverCtx.state == GAMEOVER_INACTIVE)',
     '        if (!QuickMenu_IsGameplayPaused() && (play->pauseCtx.state == 0) && (play->pauseCtx.debugState == 0) &&\n            (play->gameOverCtx.state == GAMEOVER_INACTIVE)'),
    ('                }\n            }\n        } else {\n            // Make sure item counts have black backgrounds',
     '                }\n                OVERLAY_DISP = QM_Counters(OVERLAY_DISP,PosX_RC,PosY_RC,interfaceCtx->magicAlpha);\n            }\n        } else {\n            // Make sure item counts have black backgrounds'),
]+hud_patches)
# The two upstreams request intermediate matrices at different points in
# their frame loops, but both pass a normalized step through this function.
motion_source=geometry+(here/'motion.inc').read_text(encoding='utf-8')
motion_anchor='unordered_map<Mtx*, MtxF> FrameInterpolation_Interpolate(float step) {'
edit('soh/soh/frame_interpolation.cpp',[
    ('#include <unordered_map>', '#include <unordered_map>\n#include <chrono>'),
    (motion_anchor, motion_source+'\n'+motion_anchor),
    ('    return ctx.mtx_replacements;', '    QM_InterpolatePoses(ctx.mtx_replacements,step);\n    return ctx.mtx_replacements;'),
    ('void FrameInterpolation_StartRecord(void) {', 'void FrameInterpolation_StartRecord(void) {\n    QM_BeginFrame();'),
])
# Sample each actual render attempt. CN precomputes a vector of replacement
# maps; preserve its native steps and make just that local vector mutable.
present_decl = "void QuickMenu_PresentScroll(std::unordered_map<Mtx*, MtxF>& out, float t);\n"
if has_chinese:
    signature='void RunCommands(Gfx* Commands, const std::vector<std::unordered_map<Mtx*, MtxF>>& mtx_replacements) {'
    present_patches=[
        (signature, present_decl+"""void RunCommands(Gfx* Commands, std::vector<std::unordered_map<Mtx*, MtxF>>& mtx_replacements,
                 int time, int step, int denom) {"""),
        ('    int next_original_frame = fps;', """    int next_original_frame = fps;
    const int start_time = time;
    int step = original_fps;"""),
        ('        mtx_replacements.clear();', '        step = 0;\n        mtx_replacements.clear();'),
        ('    for (const auto& m : mtx_replacements) {', """    for (auto& m : mtx_replacements) {
        time += step;
        if (step) QuickMenu_PresentScroll(m, (float)time / denom);"""),
        ('    RunCommands(commands, mtx_replacements);',
         '    RunCommands(commands, mtx_replacements, start_time, step, next_original_frame);'),
    ]
else:
    signature='void RunCommands(Gfx* Commands, int time, int step, int denom, int count) {'
    present_patches=[
        (signature,present_decl+signature),
        ('        wnd->DrawAndRunGraphicsCommands(Commands, mtx_replacements);',
         """        if (step) QuickMenu_PresentScroll(mtx_replacements, (float)time / denom);
        wnd->DrawAndRunGraphicsCommands(Commands, mtx_replacements);"""),
    ]
edit('soh/soh/OTRGlobals.cpp',present_patches+[
    ('    auto controlDeck = std::make_shared<LUS::ControlDeck>', '    // Migrate the old page actions into the two direct page bindings once.\n    if (!CVarGetInteger("gSettings.QuickMenuThreeBindingsV1", 0)) {\n        const int masks[] = { 0x01000000, 0x02000000, 0x04000000 };\n        const int legacy[] = { 0, 0x08000000, 0x10000000 };\n        const char* oldDefaults[] = { "", "P0-B33554432-SDLB7,", "P0-B67108864-SDLB4," };\n        for (int i=0; i<3; ++i) {\n            std::string key=std::to_string(masks[i]);\n            std::string ids="gSettings.Controllers.Port1.Buttons."+key+"ButtonMappingIds";\n            std::string current=CVarGetString(ids.c_str(), "");\n            if (legacy[i]) {\n                std::string oldIds="gSettings.Controllers.Port1.Buttons."+std::to_string(legacy[i])+"ButtonMappingIds";\n                std::string extra=CVarGetString(oldIds.c_str(), "");\n                if (!extra.empty()) {\n                    if (current==oldDefaults[i]) current.clear();\n                    size_t start=0;\n                    while (start<extra.size()) {\n                        size_t end=extra.find(\',\',start);\n                        if (end==std::string::npos) end=extra.size();\n                        std::string id=extra.substr(start,end-start);\n                        if (!id.empty()) {\n                            std::string base="gSettings.Controllers.ButtonMappings."+id;\n                            CVarSetInteger((base+".Bitmask").c_str(),masks[i]);\n                            if (current.find(id+",")==std::string::npos) current+=id+",";\n                        }\n                        start=end+1;\n                    }\n                    CVarSetString(oldIds.c_str(), "");\n                }\n            }\n            if (current.empty()) {\n                std::string id,base;\n                if (i==0) {\n                    id="P0-B"+key+"-SDLB8";base="gSettings.Controllers.ButtonMappings."+id;\n                    CVarSetInteger((base+".SDLControllerButton").c_str(),8);\n                    CVarSetString((base+".ButtonMappingClass").c_str(),"SDLButtonToButtonMapping");\n                } else {\n                    int axis=3+i;\n                    id="P0-B"+key+"-SDLA"+std::to_string(axis)+"-ADP";\n                    base="gSettings.Controllers.ButtonMappings."+id;\n                    CVarSetInteger((base+".SDLControllerAxis").c_str(),axis);\n                    CVarSetInteger((base+".AxisDirection").c_str(),1);\n                    CVarSetString((base+".ButtonMappingClass").c_str(),"SDLAxisDirectionToButtonMapping");\n                }\n                CVarSetInteger((base+".Bitmask").c_str(),masks[i]);\n                current=id+",";\n            }\n            CVarSetString(ids.c_str(),current.c_str());\n        }\n        CVarSetInteger("gSettings.QuickMenuThreeBindingsV1",1);\n        CVarSave();\n    }\n    auto controlDeck = std::make_shared<LUS::ControlDeck>'),
    ('        BTN_CUSTOM_OCARINA_PITCH_DOWN,', '        BTN_CUSTOM_OCARINA_PITCH_DOWN,\n        BTN_QUICKMENU_TOGGLE,\n        BTN_QUICKMENU_MAP,\n        BTN_QUICKMENU_MUSIC,'),
    ('extern "C" int Controller_ShouldRumble(size_t slot) {',(here/'r3.inc').read_text()+'\nextern "C" int Controller_ShouldRumble(size_t slot) {')])
edit('soh/soh/SohGui/SohMenuEnhancements.cpp',[('    AddWidget(path, "Equipment", WIDGET_SEPARATOR_TEXT);', '    AddWidget(path, "QuickMenu V1.8", WIDGET_SEPARATOR_TEXT);\n    AddWidget(path, "QuickMenu Skulltulas and total heart pieces", WIDGET_CVAR_CHECKBOX)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.Counters")).Options(CheckboxOptions().DefaultValue(true));\n    AddWidget(path, "QuickMenu counter size (Default: 65): %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.CounterSize"))\n        .Options(IntSliderOptions().Min(45).Max(100).Step(5).DefaultValue(65));\n    AddWidget(path, "QuickMenu B opens Save (off = Return)", WIDGET_CVAR_CHECKBOX)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.Save")).Options(CheckboxOptions().DefaultValue(true));\n    AddWidget(path, "QuickMenu Song page (Default: On)", WIDGET_CVAR_CHECKBOX)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.Music")).Options(CheckboxOptions().DefaultValue(true));\n    AddWidget(path, "QuickMenu Dungeon map (Default: On)", WIDGET_CVAR_CHECKBOX)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.DungeonMap")).Options(CheckboxOptions().DefaultValue(true));\n    AddWidget(path, "QuickMenu shortcuts: Settings > Controller > Configure Controller > QuickMenu", WIDGET_TEXT);\n    AddWidget(path, "QuickMenu Center Scroll (Default: On; off = Classic Cross)", WIDGET_CVAR_CHECKBOX)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.CenterScroll"))\n        .Options(CheckboxOptions().DefaultValue(true));\n    AddWidget(path, "QuickMenu Wrap items (Default: Off; Center Scroll only)", WIDGET_CVAR_CHECKBOX)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.WrapItems"))\n        .PreFunc([](WidgetInfo& info) { info.isHidden = !CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.CenterScroll"), 1); })\n        .Options(CheckboxOptions().DefaultValue(false));\n    AddWidget(path, "QuickMenu Icon size (Default: 24): %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.IconSize"))\n        .Options(IntSliderOptions().Min(16).Max(36).DefaultValue(24));\n    AddWidget(path, "QuickMenu Center size (Default: 32): %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.CenterSize"))\n        .Options(IntSliderOptions().Min(20).Max(48).DefaultValue(32));\n    AddWidget(path, "QuickMenu Icon gap (Default: 8): %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.Gap"))\n        .Options(IntSliderOptions().Min(4).Max(20).DefaultValue(8));\n    AddWidget(path, "QuickMenu Center X (Default: 160): %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.X"))\n        .Options(IntSliderOptions().Min(80).Max(240).DefaultValue(160));\n    AddWidget(path, "QuickMenu Center Y (Default: 120): %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.Y"))\n        .Options(IntSliderOptions().Min(80).Max(160).DefaultValue(120));\n    AddWidget(path, "QuickMenu Ammo size (Default: 6): %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.AmmoSize"))\n        .Options(IntSliderOptions().Min(6).Max(12).DefaultValue(6));\n    AddWidget(path, "QuickMenu Binding icon size (Default: 12): %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.KeySize"))\n        .Options(IntSliderOptions().Min(8).Max(24).DefaultValue(12));\n    AddWidget(path, "QuickMenu Scroll repeat interval (ms) (Default: 125): %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.RepeatMs"))\n        .Options(IntSliderOptions().Min(50).Max(500).Step(5).DefaultValue(125));\n    AddWidget(path, "QuickMenu Smooth scroll duration (linked; Default: 250 ms)", WIDGET_TEXT)\n        .PreFunc([](WidgetInfo& info) {\n            int interval = CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.RepeatMs"), 125);\n            interval = interval < 50 ? 50 : interval > 500 ? 500 : interval;\n            interval = ((interval + 2) / 5) * 5;\n            info.name = "QuickMenu Smooth scroll duration (linked): " + std::to_string(interval * 2) + " ms (Default: 250; Range: 100-1000)";\n        });\n    AddWidget(path, "Equipment", WIDGET_SEPARATOR_TEXT);')])
edit('soh/soh/OTRGlobals.h',[('#define BTN_CUSTOM_OCARINA_PITCH_DOWN ((CONTROLLERBUTTONS_T)0x00800000)', '#define BTN_CUSTOM_OCARINA_PITCH_DOWN ((CONTROLLERBUTTONS_T)0x00800000)\n#define BTN_QUICKMENU_TOGGLE ((CONTROLLERBUTTONS_T)0x01000000)\n#define BTN_QUICKMENU_MAP ((CONTROLLERBUTTONS_T)0x02000000)\n#define BTN_QUICKMENU_MUSIC ((CONTROLLERBUTTONS_T)0x04000000)')])
edit('soh/soh/Enhancements/controls/SohInputEditorWindow.cpp',[('    DrawInputChip(buttonName, color);\n    ImGui::SameLine(SCALE_IMGUI_SIZE(86.0f));', '    if (bitmask == BTN_QUICKMENU_TOGGLE || bitmask == BTN_QUICKMENU_MAP || bitmask == BTN_QUICKMENU_MUSIC) {\n        // The native 50-unit chip truncates full action names. Align only QuickMenu rows.\n        float width = ImGui::CalcTextSize("Toggle Menu").x + ImGui::GetStyle().FramePadding.x * 2.0f;\n        float mapWidth = ImGui::CalcTextSize("Toggle Music").x + ImGui::GetStyle().FramePadding.x * 2.0f;\n        if (mapWidth > width) width = mapWidth;\n        if (width < SCALE_IMGUI_SIZE(86.0f)) width = SCALE_IMGUI_SIZE(86.0f);\n        ImGui::BeginDisabled();\n        ImGui::PushStyleColor(ImGuiCol_Button, color);\n        ImGui::Button(buttonName, ImVec2(width, 0));\n        ImGui::PopStyleColor();\n        ImGui::EndDisabled();\n        ImGui::SameLine(0.0f, ImGui::GetStyle().ItemSpacing.x);\n    } else {\n        DrawInputChip(buttonName, color);\n        ImGui::SameLine(SCALE_IMGUI_SIZE(86.0f));\n    }'), ('    addButtonName(0, "None");', '    addButtonName(BTN_QUICKMENU_TOGGLE, "Toggle Menu");\n    addButtonName(BTN_QUICKMENU_MAP, "Toggle Map");\n    addButtonName(BTN_QUICKMENU_MUSIC, "Toggle Music");\n    addButtonName(0, "None");'), ('        if (ImGui::CollapsingHeader("Modifier Buttons")) {', '        if (portIndex == 0 && ImGui::CollapsingHeader("QuickMenu")) {\n            ImGui::TextWrapped("Use + to bind an action. Page triggers are active only inside QuickMenu.");\n            DrawButtonLine("Toggle Menu", portIndex, BTN_QUICKMENU_TOGGLE);\n            DrawButtonLine("Toggle Map", portIndex, BTN_QUICKMENU_MAP);\n            DrawButtonLine("Toggle Music", portIndex, BTN_QUICKMENU_MUSIC);\n            auto qmController = Ship::Context::GetInstance()->GetControlDeck()->GetControllerByPort(portIndex);\n            const CONTROLLERBUTTONS_T qmMasks[] = { BTN_QUICKMENU_TOGGLE, BTN_QUICKMENU_MAP, BTN_QUICKMENU_MUSIC };\n            bool qmConflict = false;\n            for (auto qmMask : qmMasks) {\n                for (auto [qmId, qmMapping] : qmController->GetButton(qmMask)->GetAllButtonMappings()) {\n                    for (auto [otherMask, otherButton] : qmController->GetAllButtons()) {\n                        if (otherMask == qmMask) continue;\n                        if (qmMask != BTN_QUICKMENU_TOGGLE && (otherMask == BTN_Z || otherMask == BTN_R || otherMask == BTN_L)) continue;\n                        for (auto [otherId, otherMapping] : otherButton->GetAllButtonMappings()) {\n                            if (qmMapping->GetPhysicalDeviceType() == otherMapping->GetPhysicalDeviceType() &&\n                                qmMapping->GetPhysicalInputName() == otherMapping->GetPhysicalInputName()) qmConflict = true;\n                        }\n                    }\n                }\n            }\n            if (qmConflict) ImGui::TextWrapped("Warning: QuickMenu shares a physical input with another action. Rebind to avoid conflicts. Menu toggle takes priority if multiple QuickMenu actions fire.");\n            if (ImGui::Button("Restore QuickMenu defaults (restart required)")) {\n                for (auto qmMask : qmMasks) {\n                    auto qmButton = qmController->GetButton(qmMask);\n                    // Snapshot IDs before removing mappings from the native container.\n                    std::vector<std::string> qmIds;\n                    for (auto [qmId, qmMapping] : qmButton->GetAllButtonMappings()) qmIds.push_back(qmId);\n                    for (const auto& qmId : qmIds) qmButton->ClearButtonMapping(qmId);\n                }\n                CVarSetInteger("gSettings.QuickMenuThreeBindingsV1", 0);\n                CVarSetInteger("gSettings.QuickMenuMusicBindingInitialized", 0);\n                CVarSetInteger("gSettings.QuickMenuNativeBindingsInitialized", 0);\n                CVarSave();\n            }\n        }\n        if (ImGui::CollapsingHeader("Modifier Buttons")) {')])
edit('soh/src/overlays/misc/ovl_kaleido_scope/z_kaleido_scope_PAL.c',[
    ('static u8 sButtonStatusSave[ARRAY_COUNT(gSaveContext.buttonStatus)];', """void* QuickMenu_PromptTexture(int which){
    int lang=gSaveContext.language;
    if(lang<0 || lang>=ARRAY_COUNT(sSavePromptTexs))lang=0;
    if(which==0)return sSavePromptTexs[lang];
    if(which==1)return sSaveConfirmationTexs[lang];
    return sPromptChoiceTexs[lang][which==3];
}
static u8 sButtonStatusSave[ARRAY_COUNT(gSaveContext.buttonStatus)];"""),
    ('void KaleidoScope_LoadDungeonMap(PlayState* play) {', 'void QuickMenu_RecordNativeMapTexture(const char* name);\nvoid QuickMenu_ClearNativeMapTextures(void);\nvoid KaleidoScope_LoadDungeonMap(PlayState* play) {'),
    ('    // Free old textures\n    if (mapLeftTexModifiedRaw != NULL) {', '    // Release previous native registrations before freeing or reusing replacement buffers.\n    QuickMenu_ClearNativeMapTextures();\n    // Free old textures\n    if (mapLeftTexModifiedRaw != NULL) {'),
    ('    Gfx_RegisterBlendedTexture(interfaceCtx->mapSegmentName[1], mapBlendMask, interfaceCtx->mapSegment[1]);', '    Gfx_RegisterBlendedTexture(interfaceCtx->mapSegmentName[1], mapBlendMask, interfaceCtx->mapSegment[1]);\n    QuickMenu_RecordNativeMapTexture(interfaceCtx->mapSegmentName[0]);\n    QuickMenu_RecordNativeMapTexture(interfaceCtx->mapSegmentName[1]);'),
    ('                    pauseCtx->state = 0;\n                    R_UPDATE_RATE = 3;', '                    QuickMenu_ClearNativeMapTextures();\n                    pauseCtx->state = 0;\n                    R_UPDATE_RATE = 3;'),
    ('            pauseCtx->state = 0;\n            R_UPDATE_RATE = 3;', '            QuickMenu_ClearNativeMapTextures();\n            pauseCtx->state = 0;\n            R_UPDATE_RATE = 3;')])
# Dedicated resize-aware GPU buffers: never reuse the original pause/mono buffers.
edit('soh/soh/framebuffer_effects.c',[(
    's32 gReusableFrameBuffer = -1;',
    's32 gReusableFrameBuffer = -1;\ns32 gQuickMenuSourceFB = -1;\ns32 gQuickMenuCacheFB = -1;\ns32 gQuickMenuMapCacheFB = -1;\ns32 gQuickMenuItemsCacheFB = -1;\ns32 gQuickMenuStageFB = -1;'),(
    '        gN64ResFrameBuffer = gfx_create_framebuffer(SCREEN_WIDTH, SCREEN_HEIGHT, SCREEN_WIDTH, SCREEN_HEIGHT, false);\n    }',
    '        gN64ResFrameBuffer = gfx_create_framebuffer(SCREEN_WIDTH, SCREEN_HEIGHT, SCREEN_WIDTH, SCREEN_HEIGHT, false);\n    }\n    if (gQuickMenuSourceFB == -1) gQuickMenuSourceFB = gfx_create_framebuffer(SCREEN_WIDTH, SCREEN_HEIGHT, SCREEN_WIDTH, SCREEN_HEIGHT, true);\n    if (gQuickMenuCacheFB == -1) gQuickMenuCacheFB = gfx_create_framebuffer(SCREEN_WIDTH, SCREEN_HEIGHT, SCREEN_WIDTH, SCREEN_HEIGHT, true);\n    if (gQuickMenuMapCacheFB == -1) gQuickMenuMapCacheFB = gfx_create_framebuffer(SCREEN_WIDTH, SCREEN_HEIGHT, SCREEN_WIDTH, SCREEN_HEIGHT, true);\n    if (gQuickMenuItemsCacheFB == -1) gQuickMenuItemsCacheFB = gfx_create_framebuffer(SCREEN_WIDTH, SCREEN_HEIGHT, SCREEN_WIDTH, SCREEN_HEIGHT, true);\n    if (gQuickMenuStageFB == -1) gQuickMenuStageFB = gfx_create_framebuffer(SCREEN_WIDTH, SCREEN_HEIGHT, SCREEN_WIDTH, SCREEN_HEIGHT, true);')])
# Use exact normalized viewport edges for QuickMenu framebuffer rectangles.
# The locked renderer source is checked during build. If it differs from the
# known rectangle path, use quarter-pixel rounded edges instead of risking
# an unverified interpreter change. Original pause/other effects stay intact.
rect_anchor = '    ulxf = AdjXForAspectRatio(ulxf);\n    lrxf = AdjXForAspectRatio(lrxf);'
rect_patch = """    // QuickMenu-only full viewport rectangle marker (signed 16-bit X).
    // Translate the tap offset in native 320-wide coordinates, without
    // quantizing the viewport edges or changing the rectangle's width.
    if (ulx >= -30016 && ulx <= -29984 && lrx == ulx + 60000 &&
        uly >= -16 && uly <= 16 && lry == uly + 960) {
        const float offset = AdjXForAspectRatio((ulx + 30000) / 640.0f);
        ulxf = -1.0f + offset;
        lrxf = 1.0f + offset;
    } else {
        ulxf = AdjXForAspectRatio(ulxf);
        lrxf = AdjXForAspectRatio(lrxf);
    }"""

# The CN 9.2.3 overlay is shared by HUD, foreground and rear snapshots.
# A captured Center Scroll frame used 2,565 Gfx entries in the 2,048-entry
# arena. Graph_InitTHGA derives both pool capacities from sizeof the array.
# The official 9.3.2 build already has a much larger overlay.
if has_chinese:
    edit('soh/include/z64.h', [
        ('Gfx overlayBuffer[0x800];', 'Gfx overlayBuffer[0x2000];'),
    ])
    print('QuickMenu CN: overlay capacity 8192 Gfx per frame')

if '--check-soh' in sys.argv:
    print(f'SoH anchors verified ({len(changes)} files); libultraship not checked; no files changed')
    sys.exit(0)
interp_path = root/'libultraship/src/fast/interpreter.cpp'
interp_backup = interp_path.with_suffix(interp_path.suffix+'.quickmenu.bak')
interp_base = (interp_backup if interp_backup.exists() else interp_path).read_text(encoding='utf-8')
# The exact branch is used only when the relevant rectangle implementation
# and unique anchor are both present in the actual locked source.
exact_rect = (interp_base.count(rect_anchor) == 1 and
              'void Interpreter::GfxDrawRectangle(' in interp_base and
              'int16_t x0, y0, s0, t0;' in interp_base and
              'int16_t x1, y1, s1, t1;' in interp_base)
print('QuickMenu framebuffer geometry: ' + ('exact normalized viewport' if exact_rect else 'quarter-pixel fallback (renderer anchor differs)'))
fbp=root/'soh/soh/framebuffer_effects.c'
old,fb=changes[fbp]
start=fb.index('void FB_DrawFromFramebuffer(Gfx** gfxp, s32 fb, u8 alpha) {')
end=fb.index('\n}',start)+2
native=fb[start:end]
assert native.count('gDPImageRectangle(')==1
native=native.replace('void FB_DrawFromFramebuffer(Gfx** gfxp, s32 fb, u8 alpha)', 'static void FB_QuickMenuTap(Gfx** gfxp, s32 fb, u8 alpha, int dx, int dy)')
a=native.index('    gDPImageRectangle(');b=native.index(';',a)+1
coords = (r"""    /* Private marker: the patched interpreter maps these X edges directly
     * to normalized -1/+1; dx remains a translation in quarter pixels. */
    int left=-30000, right=30000;""" if exact_rect else r"""    /* Safe fallback: round after converting to quarter pixels, never
     * expand both edges to whole pixels. Keep the image centered. */
    float half=OTRGetAspectRatio()*(SCREEN_HEIGHT*2.0f);
    int halfQ=(int)(half+0.5f);
    int left=SCREEN_WIDTH*2-halfQ, right=SCREEN_WIDTH*2+halfQ;""")
native=native[:a]+coords+r"""
    gDPImageRectangle(gfx++, left+dx, dy, 0, 0,
                      right+dx, SCREEN_HEIGHT*4+dy,
                      OTRGetGameRenderWidth(), OTRGetGameRenderHeight(), G_TX_RENDERTILE,
                      OTRGetGameRenderWidth(), OTRGetGameRenderHeight());"""+native[b:]
fb+='\n\n'+native+r"""

void FB_QuickMenuDraw(Gfx** gfxp,s32 fb,u8 alpha){
    FB_QuickMenuTap(gfxp,fb,alpha,0,0);
}

void FB_QuickMenuBlur(Gfx** gfxp,s32 fb,int strength){
    int i,r;Gfx* gfx=*gfxp;
    static const int ox[]={0,-1,1,0,0,-1,1,-1,1};
    static const int oy[]={0,0,0,-1,1,-1,-1,1,1};
    if(strength<1 || strength>4)return;
    r=strength*4;
    gDPPipeSync(gfx++);gSPGrayscale(gfx++,false);*gfxp=gfx;
    FB_QuickMenuDraw(gfxp,fb,255);
    for(i=1;i<9;i++){
        gfx=*gfxp;gDPPipeSync(gfx++);*gfxp=gfx;
        FB_QuickMenuTap(gfxp,fb,(u8)(255/(i+1)),ox[i]*r,oy[i]*r);
    }
    gfx=*gfxp;gDPPipeSync(gfx++);*gfxp=gfx;
}
"""
changes[fbp]=(old,fb)

# OpenGL framebuffer textures must be registered like ordinary textures.
# The upstream backend bypasses NewTexture for framebuffer color textures.
# Keep the sampler metadata and real GL bindings consistent before sampling.
edit('libultraship/src/fast/backends/gfx_opengl.cpp',[(
    '#include <stdio.h>', '#include <stdio.h>\n#include <cstdlib>'),(
    '    glGenTextures(1, &clrbuf);\n    glBindTexture(GL_TEXTURE_2D, clrbuf);',
    '    glGenTextures(1, &clrbuf);\n    GLint previousTexture;\n    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);\n    glBindTexture(GL_TEXTURE_2D, clrbuf);'),(
    '    glBindTexture(GL_TEXTURE_2D, 0);\n\n    GLuint clrbufMsaa;',
    '    glBindTexture(GL_TEXTURE_2D, previousTexture);\n\n    GLuint clrbufMsaa;'),(
    '                glBindTexture(GL_TEXTURE_2D, fb.clrbuf);\n                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);\n                glBindTexture(GL_TEXTURE_2D, 0);',
    '                GLint previousTexture;\n                glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);\n                glBindTexture(GL_TEXTURE_2D, fb.clrbuf);\n                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);\n                glBindTexture(GL_TEXTURE_2D, previousTexture);'),(
    '    glBindFramebuffer(GL_FRAMEBUFFER, mCurrentFrameBuffer);\n\n    if (mLastScissorEnabled != 1) {',
    '    glBindFramebuffer(GL_FRAMEBUFFER, mFrameBuffers[mCurrentFrameBuffer].fbo);\n\n    if (mLastScissorEnabled != 1) {'),(
    '    glBindFramebuffer(GL_FRAMEBUFFER, mCurrentFrameBuffer);\n\n    return res;',
    '    glBindFramebuffer(GL_FRAMEBUFFER, mFrameBuffers[mCurrentFrameBuffer].fbo);\n\n    return res;'),(
    '    SelectTexture(tile, mFrameBuffers[fb_id].clrbuf);',
    """    const auto& fb = mFrameBuffers[fb_id];
    textures.resize(std::max(textures.size(), (size_t)fb.clrbuf + 1));
    textures[fb.clrbuf].width = fb.width;
    textures[fb.clrbuf].height = fb.height;
    textures[fb.clrbuf].filtering = FILTER_LINEAR;
    // Framebuffer allocation can bind textures outside SelectTexture.
    glActiveTexture(GL_TEXTURE0 + tile);
    mLastActiveTexture = tile;
    mLastBoundTextures[tile] = 0;
    SelectTexture(tile, fb.clrbuf);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);"""),(
    'if (src.height != dst.height && src.width != dst.width && src.msaa_level > 1) {',
    'if (src.msaa_level > 1 && (std::abs(srcX1-srcX0) != std::abs(dstX1-dstX0) ||\n        std::abs(srcY1-srcY0) != std::abs(dstY1-dstY0))) {')])
# Keep upstream glReadBuffer behavior: the exact readback context in the pinned
# submodule has not been verified. Do not assume the currently tracked FBO is
# the read FBO; changing GL_BACK without that context is unsafe.

edit('libultraship/src/fast/interpreter.cpp',[(
    '    gfx->mRapi->SelectTextureFb((uint32_t)cmd->words.w1);\n    gfx->mRdp->textures_changed[0] = false;\n    gfx->mRdp->textures_changed[1] = false;',
    """    gfx->mRapi->SelectTextureFb((uint32_t)cmd->words.w1);
    // A framebuffer is not a regular cached N64 texture. Do not reuse
    // the preceding texture's sampler state or HD mask/replacement flags.
    gfx->mRenderingState.mTextures[0] = nullptr;
    gfx->mRdp->first_tile_index = G_TX_RENDERTILE;
    gfx->mRdp->loaded_texture[0].masked = false;
    gfx->mRdp->loaded_texture[0].blended = false;
    gfx->mRdp->textures_changed[0] = false;
    gfx->mRdp->textures_changed[1] = false;""")])

# Backport texture-cache lifetime fixes from official 9.3.2 to the CN renderer.
# Work on staged text so the framebuffer adapter above is preserved.
if has_chinese:
    original, patched = changes[interp_path]
    cache_fixes = [
    [
        "    mTextureCache.map.clear();\n    mTextureCache.lru.clear();\n}",
        "    mTextureCache.map.clear();\n    mTextureCache.lru.clear();\n    mTextureCache.map.reserve(TEXTURE_CACHE_MAX_SIZE);\n    for (auto& texture : mRenderingState.mTextures) texture = nullptr;\n}"
    ],
    [
        "        mTextureCache.free_texture_ids.push_back(it->second.texture_id);\n        mTextureCache.map.erase(it);",
        "        mTextureCache.free_texture_ids.push_back(it->second.texture_id);\n        for (auto& texture : mRenderingState.mTextures) {\n            if (texture == &*it) texture = nullptr;\n        }\n        mTextureCache.map.erase(it);"
    ],
    [
        "            if (it->first.texture_addr == origAddr) {\n                mTextureCache.lru.erase(it->second.lru_location);",
        "            if (it->first.texture_addr == origAddr) {\n                for (auto& texture : mRenderingState.mTextures) {\n                    if (texture == &*it) texture = nullptr;\n                }\n                mTextureCache.lru.erase(it->second.lru_location);"
    ]
]
    for old_anchor, new_code in cache_fixes:
        if patched.count(old_anchor) != 1:
            raise SystemExit('CN texture cache safety anchor mismatch; no files changed')
        patched = patched.replace(old_anchor, new_code, 1)
    changes[interp_path] = (original, patched)
    print('QuickMenu CN: texture cache lifetime fixes applied')

# Apply the marker decoder to the already staged interpreter text. Never
# touch normal texture rectangles, original pause draws or backend APIs.
if exact_rect:
    original, patched = changes[interp_path]
    assert patched.count(rect_anchor) == 1
    changes[interp_path] = (original, patched.replace(rect_anchor, rect_patch, 1))

# Keep original CMake target name; rename only copied executable after build.
if '--check' in sys.argv: print('All anchors verified; no files changed');sys.exit(0)
# Preserve unchanged timestamps on restored caches; never stack patches.
for p,(old,s) in changes.items():
    backup=p.with_suffix(p.suffix+'.quickmenu.bak')
    if not backup.exists(): shutil.copy2(p,backup)
    if p.read_text(encoding='utf-8')!=s: p.write_text(s,encoding='utf-8')
print(f'Applied QuickMenu V1.8 ({len(changes)} source files; unchanged files retained).')

