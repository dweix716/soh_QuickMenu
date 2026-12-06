from pathlib import Path
import sys, shutil, subprocess
root=Path(sys.argv[1]).resolve(); here=Path(__file__).resolve().parent
changes={}
def edit(rel, replacements):
    p=root/rel; backup=p.with_suffix(p.suffix+'.quickmenu.bak')
    original=backup if backup.exists() else p
    s=original.read_text(encoding='utf-8'); old=s
    if backup.exists():
        gitroot=root/'libultraship' if rel.startswith('libultraship/') else root
        gitrel=rel[len('libultraship/'):] if rel.startswith('libultraship/') else rel
        baseline=subprocess.check_output(['git','-C',str(gitroot),'show','HEAD:'+gitrel]).decode('utf-8').replace('\r\n','\n')
        if baseline!=old: raise SystemExit(f'Cached baseline mismatch: {rel}')
    for a,b in replacements:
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
edit('soh/src/code/z_play.c',[( 'void Play_Update(PlayState* play) {', (here/'quickmenu.inc').read_text()+'\nvoid Play_Update(PlayState* play) {'),('void Play_DrawOverlayElements(PlayState* play) {','void Play_DrawOverlayElements(PlayState* play) {\n    QM_BlurScene(play);'),('void Play_Destroy(GameState* thisx) {','void QuickMenu_Reset(void);\nvoid Play_Destroy(GameState* thisx) {\n    QuickMenu_Reset();'),('    if ((HREG(80) != 10) || (HREG(81) != 0)) {\n        Play_Update(play);','    if (!QM_Tick(play) && ((HREG(80) != 10) || (HREG(81) != 0))) {\n        Play_Update(play);')])
edit('soh/src/code/z_parameter.c', [('void Interface_Draw(PlayState* play) {',(here/'draw.inc').read_text()+'\nvoid Interface_Draw(PlayState* play) {'),('    CLOSE_DISPS(play->state.gfxCtx);\n}\n\nvoid Interface_DrawTotalGameplayTimer','    CLOSE_DISPS(play->state.gfxCtx);\n    QuickMenu_Draw(play);\n}\n\nvoid Interface_DrawTotalGameplayTimer')])
edit('soh/soh/OTRGlobals.cpp',[('extern "C" int Controller_ShouldRumble(size_t slot) {',(here/'r3.inc').read_text()+'\nextern "C" int Controller_ShouldRumble(size_t slot) {')])
edit('soh/soh/SohGui/SohMenuEnhancements.cpp',[('    AddWidget(path, "Equipment", WIDGET_SEPARATOR_TEXT);', '    AddWidget(path, "QuickMenu v0.8.5.2", WIDGET_SEPARATOR_TEXT);\n    AddWidget(path, "QuickMenu Center Scroll (Default: On; off = Classic Cross)", WIDGET_CVAR_CHECKBOX)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.CenterScroll"))\n        .Options(CheckboxOptions().DefaultValue(true));\n    AddWidget(path, "QuickMenu Wrap items (Default: Off; Center Scroll only)", WIDGET_CVAR_CHECKBOX)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.WrapItems"))\n        .PreFunc([](WidgetInfo& info) { info.isHidden = !CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.CenterScroll"), 1); })\n        .Options(CheckboxOptions().DefaultValue(false));\n    AddWidget(path, "QuickMenu Arrow attachment distance (Default: 2): %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.ArrowOffset"))\n        .Options(IntSliderOptions().Min(0).Max(8).DefaultValue(2));\n    AddWidget(path, "QuickMenu Entry duration (ms) (Default: 260): %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.EnterMs"))\n        .Options(IntSliderOptions().Min(0).Max(500).DefaultValue(260));\n    AddWidget(path, "QuickMenu Exit duration (ms) (Default: 220): %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.ExitMs"))\n        .Options(IntSliderOptions().Min(0).Max(500).DefaultValue(220));\n    AddWidget(path, "QuickMenu Item stagger (ms) (Default: 85): %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.StaggerMs"))\n        .Options(IntSliderOptions().Min(40).Max(200).DefaultValue(85));\n    AddWidget(path, "QuickMenu Outer deceleration (percent) (Default: 65): %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.Ease"))\n        .Options(IntSliderOptions().Min(0).Max(100).DefaultValue(65));\n    AddWidget(path, "QuickMenu Background blur (Default: 2): %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.Blur"))\n        .Options(IntSliderOptions().Min(0).Max(4).DefaultValue(2));\n    AddWidget(path, "QuickMenu Candidates (Default: 5): %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.Count"))\n        .Options(IntSliderOptions().Min(3).Max(8).DefaultValue(5));\n    AddWidget(path, "QuickMenu Icon size (Default: 24): %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.IconSize"))\n        .Options(IntSliderOptions().Min(16).Max(36).DefaultValue(24));\n    AddWidget(path, "QuickMenu Center size (Default: 32): %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.CenterSize"))\n        .Options(IntSliderOptions().Min(20).Max(48).DefaultValue(32));\n    AddWidget(path, "QuickMenu Icon gap (Default: 8): %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.Gap"))\n        .Options(IntSliderOptions().Min(4).Max(20).DefaultValue(8));\n    AddWidget(path, "QuickMenu Center X (Default: 160): %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.X"))\n        .Options(IntSliderOptions().Min(80).Max(240).DefaultValue(160));\n    AddWidget(path, "QuickMenu Center Y (Default: 120): %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.Y"))\n        .Options(IntSliderOptions().Min(80).Max(160).DefaultValue(120));\n    AddWidget(path, "QuickMenu Ammo size (Default: 6): %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.AmmoSize"))\n        .Options(IntSliderOptions().Min(6).Max(12).DefaultValue(6));\n    AddWidget(path, "QuickMenu Scroll repeat interval (ms) (Default: 125): %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.RepeatMs"))\n        .Options(IntSliderOptions().Min(50).Max(500).Step(5).DefaultValue(125));\n    AddWidget(path, "QuickMenu Smooth scroll duration (linked; Default: 250 ms)", WIDGET_TEXT)\n        .PreFunc([](WidgetInfo& info) {\n            int interval = CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.RepeatMs"), 125);\n            interval = interval < 50 ? 50 : interval > 500 ? 500 : interval;\n            interval = ((interval + 2) / 5) * 5;\n            info.name = "QuickMenu Smooth scroll duration (linked): " + std::to_string(interval * 2) + " ms (Default: 250; Range: 100-1000)";\n        });\n    AddWidget(path, "QuickMenu Binding icon size (Default: 12): %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.KeySize"))\n        .Options(IntSliderOptions().Min(8).Max(24).DefaultValue(12));\n    AddWidget(path, "QuickMenu Dungeon map (Default: On)", WIDGET_CVAR_CHECKBOX)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.DungeonMap")).Options(CheckboxOptions().DefaultValue(true));\n    AddWidget(path, "QuickMenu Dungeon map size (%) (Default: 80): %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.MapSize"))\n        .PreFunc([](WidgetInfo& info) { info.isHidden = !CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.DungeonMap"), 1); })\n        .Options(IntSliderOptions().Min(40).Max(120).Step(5).DefaultValue(80));\n    AddWidget(path, "QuickMenu Dungeon map X (Default: 160): %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.MapX"))\n        .PreFunc([](WidgetInfo& info) { info.isHidden = !CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.DungeonMap"), 1); })\n        .Options(IntSliderOptions().Min(110).Max(210).DefaultValue(160));\n    AddWidget(path, "QuickMenu Dungeon map Y (Default: 120): %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.MapY"))\n        .PreFunc([](WidgetInfo& info) { info.isHidden = !CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.DungeonMap"), 1); })\n        .Options(IntSliderOptions().Min(85).Max(155).DefaultValue(120));\n    AddWidget(path, "QuickMenu Map background opacity (%) (Default: 20): %d", WIDGET_CVAR_SLIDER_INT)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.MapOpacity"))\n        .PreFunc([](WidgetInfo& info) { info.isHidden = !CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.DungeonMap"), 1); })\n        .Options(IntSliderOptions().Min(0).Max(100).Step(5).DefaultValue(20));\n    static const std::map<int32_t, const char*> qmButtons = {{0,"R3"},{1,"L3"},{2,"L bumper"},{3,"R bumper"},{4,"Back / Select"},{5,"D-pad Up"},{6,"D-pad Down"},{7,"D-pad Left"},{8,"D-pad Right"},{9,"Mapped Z"}};\n    AddWidget(path, "QuickMenu open / close button (Default: R3)", WIDGET_CVAR_COMBOBOX)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.MenuButton"))\n        .Callback([](WidgetInfo& info) { int b=CVarGetInteger(info.cVar,0); if(b==CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.MapButton"),1)) CVarSetInteger(CVAR_ENHANCEMENT("QuickMenu.MapButton"),b==1?0:1); })\n        .Options(ComboboxOptions().ComboMap(qmButtons).DefaultIndex(0));\n    AddWidget(path, "QuickMenu map layer switch (Default: L3)", WIDGET_CVAR_COMBOBOX)\n        .CVar(CVAR_ENHANCEMENT("QuickMenu.MapButton"))\n        .Callback([](WidgetInfo& info) { int b=CVarGetInteger(info.cVar,1); if(b==CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.MenuButton"),0)) CVarSetInteger(CVAR_ENHANCEMENT("QuickMenu.MenuButton"),b==0?1:0); })\n        .Options(ComboboxOptions().ComboMap(qmButtons).DefaultIndex(1)\n            .Tooltip("Conflicting selection automatically assigns the other shortcut a distinct default."));\n    AddWidget(path, "Equipment", WIDGET_SEPARATOR_TEXT);')])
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
print('Applied QuickMenu v0.8.5.2 (7 source files; unchanged files retained).')
