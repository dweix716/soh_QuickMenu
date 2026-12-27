/* Same viewport projection for all three faces. Split the transition
 * between the blurred stage and clear overlay without a hard depth cut. */
extern int QuickMenu_SaveState(void),QuickMenu_SaveYes(void);
extern void* QuickMenu_PromptTexture(int which);

static void QM_DrawFaces(PlayState* play,int rear){
    float x,scale,a,z;
    int id;
    if(rear)return;
    for(id=0;id<3;id++)if(QuickMenu_PagePose(id,&x,&scale,&a,&z))break;
    if(id==3 || a<=0)return;
    qmPageX=0;qmPageScale=scale;
    FrameInterpolation_RecordOpenChild("QuickMenuPage",id);
    if(id==0)QM_DrawItems(play,0,a);
    else if(id==1)QM_DrawDungeon(play,0,a);
    else QM_DrawScore(play,0,a);
    FrameInterpolation_RecordCloseChild();
    qmPageX=0;qmPageScale=1;
}
void QuickMenu_DrawRearSnapshot(PlayState* play,int role){
    (void)role;
    QM_DrawFaces(play,1);
}

/* The save UI uses screen-space HUD coordinates so viewport aspect ratio
 * cannot shift the prompt. Draw once before the native action HUD. */
static void QM_DrawSave(PlayState* play){
    Gfx* dl;
    int confirm=QuickMenu_SaveState()==2;
    int left=OTRGetRectDimensionFromLeftEdge(0);
    int right=OTRGetRectDimensionFromRightEdge(320);
    static u8 glowTex[32*32];
    static int glowReady;
    if(!glowReady){
        for(int y=0;y<32;y++)for(int x=0;x<32;x++){
            float dx=(x-15.5f)/15.5f,dy=(y-15.5f)/15.5f;
            float a=1.0f-sqrtf(dx*dx+dy*dy);
            if(a<0)a=0;
            glowTex[y*32+x]=(u8)(0xf0|((int)(15*a*a+0.5f)));
        }
        glowReady=1;
    }
    Gfx_SetupDL_39Overlay(play->state.gfxCtx);
    OPEN_DISPS(play->state.gfxCtx);dl=OVERLAY_DISP;
    gDPPipeSync(dl++);gDPSetAlphaCompare(dl++,G_AC_NONE);gDPSetTextureLUT(dl++,G_TT_NONE);
    gDPSetCombineMode(dl++,G_CC_PRIMITIVE,G_CC_PRIMITIVE);
    gDPSetPrimColor(dl++,0,0,0,0,0,191);
    gDPLoadTextureBlock(dl++,glowTex,G_IM_FMT_IA,G_IM_SIZ_8b,32,32,0,G_TX_NOMIRROR|G_TX_CLAMP,G_TX_NOMIRROR|G_TX_CLAMP,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
    gSPWideTextureRectangle(dl++,left*4,0,right*4,240*4,G_TX_RENDERTILE,0,0,1,1);
    gDPPipeSync(dl++);gDPSetCombineMode(dl++,G_CC_MODULATEIA_PRIM,G_CC_MODULATEIA_PRIM);
    if(!confirm){
        int center=QuickMenu_SaveYes()?131:189;
        int glow=210+(int)(30*sinf(QuickMenu_NowMs()*0.004f));
        gDPSetPrimColor(dl++,0,0,88,89,255,glow);
        dl=Gfx_TextureIA8(dl,glowTex,32,32,center-26,109,52,52,32768/52,32768/52);
    }
    /* 75 percent of the native prompt and choice texture dimensions. */
    gDPPipeSync(dl++);gDPSetPrimColor(dl++,0,0,255,255,255,255);
    dl=Gfx_TextureIA8(dl,QuickMenu_PromptTexture(confirm?1:0),152,16,103,confirm?114:94,114,12,2048*2/3,2048*2/3);
    if(!confirm){
        dl=Gfx_TextureIA8(dl,QuickMenu_PromptTexture(2),48,16,113,129,36,12,2048*2/3,2048*2/3);
        dl=Gfx_TextureIA8(dl,QuickMenu_PromptTexture(3),48,16,171,129,36,12,2048*2/3,2048*2/3);
    }
    OVERLAY_DISP=dl;CLOSE_DISPS(play->state.gfxCtx);
    Gfx_SetupDL_39Overlay(play->state.gfxCtx);
}
static void QuickMenu_Draw(PlayState* play){
    if(!QuickMenu_IsVisible() || play->pauseCtx.state || play->pauseCtx.debugState || R_PAUSE_MENU_MODE!=0)return;
    QM_DrawFaces(play,0);
    if(QuickMenu_SaveState())QM_DrawSave(play);
}

/* Reuse the rupee anchor, opacity and digit textures. No variable-width
 * text measurement enters either icon position. */
static Gfx* QM_Count(Gfx* dl,int x,int y,int value,int a,int height){
    int width=(height+1)/2;
    gDPPipeSync(dl++);
    gDPSetPrimColor(dl++,0,0,255,255,255,a);
    gDPSetCombineLERP(dl++,0,0,0,PRIMITIVE,TEXEL0,0,PRIMITIVE,0,0,0,0,PRIMITIVE,TEXEL0,0,PRIMITIVE,0);
    if(value<0)value=0;
    if(value>999)value=999;
    int div=value>=100?100:value>=10?10:1;
    for(;div;div/=10,x+=width){
        dl=Gfx_TextureI8(dl,(void*)digitTextures[(value/div)%10],8,16,x,y,width,height,8192/width,16384/height);
    }
    return dl;
}
static Gfx* QM_Counters(Gfx* dl,int x,int y,int a){
    if(!a || x< -4000 || !CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.Counters"),1))return dl;
    int percent=CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.CounterSize"),65);
    if(percent<45)percent=45;
    if(percent>100)percent=100;
    int size=(16*percent+50)/100;
    int left=x+54,top=y+8-size-1;
    int pieces=gSaveContext.ship.stats.heartPieces;
    int group=(gSaveContext.inventory.questItems>>28)&3;
    for(int i=0;i<2;i++){
        int yy=top+i*(size+2);
        gDPPipeSync(dl++);
        gDPSetCombineMode(dl++,G_CC_MODULATERGBA_PRIM,G_CC_MODULATERGBA_PRIM);
        if(i){int v=100+(int)(45*sinf(QuickMenu_NowMs()*0.004f));gDPSetPrimColor(dl++,0,0,v,v,v,a);}
        else gDPSetPrimColor(dl++,0,0,255,255,255,a);
        gDPLoadTextureBlock(dl++,(i?gQuestIconHeartPieceTex:gQuestIconGoldSkulltulaTex),G_IM_FMT_RGBA,G_IM_SIZ_32b,24,24,0,G_TX_NOMIRROR|G_TX_CLAMP,G_TX_NOMIRROR|G_TX_CLAMP,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
        gSPWideTextureRectangle(dl++,left*4,yy*4,(left+size)*4,(yy+size)*4,G_TX_RENDERTILE,0,0,24576/size,24576/size);
        if(i && group){
            static const int qx[]={0,0,1},qy[]={0,1,1};
            int pulse=230+(int)(25*sinf(QuickMenu_NowMs()*0.004f)),half=size/2;
            gDPPipeSync(dl++);
            gDPSetCombineMode(dl++,G_CC_MODULATERGBA_PRIM,G_CC_MODULATERGBA_PRIM);
            gDPSetPrimColor(dl++,0,0,255,pulse,pulse,a);
            gDPLoadTextureBlock(dl++,gQuestIconHeartPieceTex,G_IM_FMT_RGBA,G_IM_SIZ_32b,24,24,0,G_TX_NOMIRROR|G_TX_CLAMP,G_TX_NOMIRROR|G_TX_CLAMP,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
            for(int q=0;q<group;q++){
                int xx=left+qx[q]*half,yyy=yy+qy[q]*half;
                gSPWideTextureRectangle(dl++,xx*4,yyy*4,(xx+half)*4,(yyy+half)*4,G_TX_RENDERTILE,qx[q]*12*32,qy[q]*12*32,24576/size,24576/size);
            }
        }
        dl=QM_Count(dl,left+size+3,yy,i?pieces:gSaveContext.inventory.gsTokens,a,size);
    }
    return dl;
}
