/* Same viewport projection for all three faces. Split the transition
 * between the blurred stage and clear overlay without a hard depth cut. */
extern int QuickMenu_SaveState(void),QuickMenu_SaveYes(void);
extern void* QuickMenu_PromptTexture(int which);

static void QM_DrawFaces(PlayState* play,int rear){
    typedef struct { int id; float x,scale,opacity,z; } Face;
    Face faces[3],p;
    int n=0,i,j;
    float width=OTRGetRectDimensionFromRightEdge(320)-OTRGetRectDimensionFromLeftEdge(0);
    for(i=0;i<3;i++){
        if(!QuickMenu_PagePose(i,&p.x,&p.scale,&p.opacity,&p.z))continue;
        p.id=i;
        for(j=n;j>0 && faces[j-1].z>p.z;j--)faces[j]=faces[j-1];
        faces[j]=p;n++;
    }
    for(i=0;i<n;i++){
        p=faces[i];
        float clear=(p.z-0.12f)/0.74f;
        if(clear<0)clear=0;
        if(clear>1)clear=1;
        clear=clear*clear*(3-2*clear);
        float a=p.opacity;
        if(p.id==1)a*=1+(1-clear)*(QM_CFG("RearMapOpacity",48,0,100)/48.0f-1);
        if(a>1)a=1;
        if(rear){
            if(clear>=1)continue;
            a=a*(1-clear)/fmaxf(0.001f,1-a*clear);
        }else a*=clear;
        if(a<=0.001f)continue;
        qmPageX=width*p.x;qmPageScale=p.scale;
        FrameInterpolation_RecordOpenChild("QuickMenuPage",2*p.id+rear);
        if(p.id==0)QM_DrawItems(play,rear,a);
        else if(p.id==1)QM_DrawDungeon(play,rear,a);
        else QM_DrawScore(play,rear,a);
        FrameInterpolation_RecordCloseChild();
    }
    qmPageX=0;qmPageScale=1;
}
void QuickMenu_DrawRearSnapshot(PlayState* play,int role){
    (void)role;
    QM_DrawFaces(play,1);
}

/* Reuse the current language tables of the original pause screen. */
static void QM_DrawSave(PlayState* play){
    Gfx* dl;
    int confirm=QuickMenu_SaveState()==2;
    float radius=OTRGetRectDimensionFromRightEdge(320)-OTRGetRectDimensionFromLeftEdge(0);
    func_8008A994(&play->interfaceCtx);Gfx_SetupDL_39Overlay(play->state.gfxCtx);
    FrameInterpolation_RecordOpenChild("QuickMenuSave",0);
    Matrix_Push();Matrix_Scale(0.75f/16,0.75f/16,1,MTXMODE_NEW);
    OPEN_DISPS(play->state.gfxCtx);dl=OVERLAY_DISP;
    gSPMatrix(dl++,MATRIX_NEWMTX(play->state.gfxCtx),G_MTX_MODELVIEW|G_MTX_LOAD);
    gDPSetAlphaCompare(dl++,G_AC_NONE);gDPSetTextureLUT(dl++,G_TT_NONE);
    dl=QM_MapSolid(play,dl,-radius,-162,radius*2,324,0,0,0,191);
    if(!confirm){
        float cx=QuickMenu_SaveYes()?-38:38;
        int glow=160+(int)(35*sinf(QuickMenu_NowMs()*0.004f));
        Vtx* v=Graph_Alloc(play->state.gfxCtx,26*sizeof(Vtx));
        QM_Vertex(v,cx,19,0,0,88,89,255,glow);
        for(int i=0;i<=24;i++){
            float t=i*0.26179939f;
            QM_Vertex(v+i+1,cx+cosf(t)*34,19+sinf(t)*27,0,0,60,60,255,0);
        }
        gSPVertex(dl++,v,26,0);
        for(int i=1;i<=24;i++)gSP1Triangle(dl++,0,i,i+1,0);
    }
    gDPPipeSync(dl++);gDPSetCombineMode(dl++,G_CC_MODULATEIA_PRIM,G_CC_MODULATEIA_PRIM);
    gDPSetPrimColor(dl++,0,0,255,255,255,255);
    dl=QM_IA8(play,dl,QuickMenu_PromptTexture(confirm?1:0),152,16,-76,confirm?-8:-34,152,16);
    if(!confirm){
        dl=QM_IA8(play,dl,QuickMenu_PromptTexture(2),48,16,-62,11,48,16);
        dl=QM_IA8(play,dl,QuickMenu_PromptTexture(3),48,16,14,11,48,16);
    }
    OVERLAY_DISP=dl;CLOSE_DISPS(play->state.gfxCtx);
    Matrix_Pop();FrameInterpolation_RecordCloseChild();Gfx_SetupDL_39Overlay(play->state.gfxCtx);
}
static void QuickMenu_Draw(PlayState* play){
    if(!QuickMenu_IsVisible() || play->pauseCtx.state || play->pauseCtx.debugState || R_PAUSE_MENU_MODE!=0)return;
    if(QuickMenu_SaveState())QM_DrawSave(play);
    else QM_DrawFaces(play,0);
}

/* Reuse the rupee anchor, opacity and digit textures. No variable-width
 * text measurement enters either icon position. */
static Gfx* QM_Count(Gfx* dl,int x,int y,int value,int a){
    gDPPipeSync(dl++);
    gDPSetPrimColor(dl++,0,0,255,255,255,a);
    gDPSetCombineLERP(dl++,0,0,0,PRIMITIVE,TEXEL0,0,PRIMITIVE,0,0,0,0,PRIMITIVE,TEXEL0,0,PRIMITIVE,0);
    if(value<0)value=0;
    if(value>999)value=999;
    int div=value>=100?100:value>=10?10:1;
    for(;div;div/=10,x+=8)dl=Gfx_TextureI8(dl,(void*)digitTextures[(value/div)%10],8,16,x,y,8,16,1024,1024);
    return dl;
}
static Gfx* QM_Counters(Gfx* dl,int x,int y,int a){
    if(!a || x< -4000 || !CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.Counters"),1))return dl;
    int pieces=gSaveContext.ship.stats.heartPieces;
    int group=(gSaveContext.inventory.questItems>>28)&3;
    int first=x+46,second=first+46;
    for(int i=0;i<2;i++){
        int left=i?second:first;
        gDPPipeSync(dl++);
        gDPSetCombineMode(dl++,G_CC_MODULATERGBA_PRIM,G_CC_MODULATERGBA_PRIM);
        if(i)gDPSetPrimColor(dl++,0,0,72,72,72,a);
        else gDPSetPrimColor(dl++,0,0,255,255,255,a);
        gDPLoadTextureBlock(dl++,(i?gQuestIconHeartPieceTex:gQuestIconGoldSkulltulaTex),G_IM_FMT_RGBA,G_IM_SIZ_32b,24,24,0,G_TX_NOMIRROR|G_TX_CLAMP,G_TX_NOMIRROR|G_TX_CLAMP,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
        gSPWideTextureRectangle(dl++,left*4,y*4,(left+16)*4,(y+16)*4,G_TX_RENDERTILE,0,0,1536,1536);
        if(i && group){
            gDPPipeSync(dl++);
            gDPSetCombineMode(dl++,G_CC_MODULATEIA_PRIM,G_CC_MODULATEIA_PRIM);
            gDPSetPrimColor(dl++,0,0,255,48,18,a);
            dl=Gfx_TextureIA8(dl,gItemIcons[0x79+group],48,48,left,y,16,16,3072,3072);
        }
        dl=QM_Count(dl,left+17,y,i?pieces:gSaveContext.inventory.gsTokens,a);
    }
    return dl;
}
