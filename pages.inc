/* Same viewport projection for all three faces. Split the transition
 * between the blurred stage and clear overlay without a hard depth cut. */
extern int QuickMenu_SaveState(void),QuickMenu_SaveYes(void);
extern void* QuickMenu_PromptTexture(int which);

static void QM_DrawFaces(PlayState* play,int rear){
    int front=QuickMenu_PageFront();
    for(int id=0;id<3;id++){
        float x,scale,a,z;
        if(!rear && id!=front)continue;
        if(!QuickMenu_PagePose(id,&x,&scale,&a,&z))continue;
        if(rear && id==front)a=.66f*(1.0f-QuickMenu_PageTransition());
        if(a<=0)continue;
        qmPageX=x;qmPageScale=scale;
        FrameInterpolation_RecordOpenChild(rear?"QuickMenuRearPage":"QuickMenuPage",id);
        if(id==0)QM_DrawItems(play,rear,a);
        else if(id==1)QM_DrawDungeon(play,rear,a);
        else QM_DrawScore(play,rear,a);
        FrameInterpolation_RecordCloseChild();
    }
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
/* The original quest page advances these four target colors over ZREG(24..27)
 * logical frames, with a 20-frame first step. Wall-clock sampling makes the
 * same 30 Hz animation independent of the display refresh rate. */
static void QM_HeartColor(int* red,int* green,int* blue,int* opacity){
    static const int target[4][4]={{255,0,0,255},{255,70,0,150},{255,70,0,150},{255,0,0,255}};
    static int color[4],stage,remaining=20,started;
    static u32 last;
    u32 now=QuickMenu_NowMs();
    if(!started){last=now;started=1;}
    u32 steps=(now-last)/33u;if(steps>120u)steps=120u;
    if(steps)last=now-((now-last)%33u);
    for(u32 frame=0;frame<steps;frame++){
        for(int j=0;j<4;j++){
            int delta=target[stage][j]-color[j];
            int step=(delta<0?-delta:delta)/remaining;
            color[j]+=delta<0?-step:step;
        }
        if(--remaining==0){
            for(int j=0;j<4;j++)color[j]=target[stage][j];
            remaining=ZREG(24+stage);
            if(remaining<1)remaining=20;
            stage=(stage+1)%4;
        }
    }
    *red=color[0];*green=color[1];*blue=color[2];*opacity=color[3];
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
        if(!i){
            gDPSetCombineMode(dl++,G_CC_MODULATERGBA_PRIM,G_CC_MODULATERGBA_PRIM);
            gDPSetPrimColor(dl++,0,0,255,255,255,a);
            gDPLoadTextureBlock(dl++,gQuestIconGoldSkulltulaTex,G_IM_FMT_RGBA,G_IM_SIZ_32b,24,24,0,G_TX_NOMIRROR|G_TX_CLAMP,G_TX_NOMIRROR|G_TX_CLAMP,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
            gSPWideTextureRectangle(dl++,left*4,yy*4,(left+size)*4,(yy+size)*4,G_TX_RENDERTILE,0,0,24576/size,24576/size);
        }else{
            /* The quest page supplies its empty silhouette in the page
             * background. The HUD builds it from the native masks. */
            gDPSetCombineLERP(dl++,PRIMITIVE,ENVIRONMENT,TEXEL0,ENVIRONMENT,TEXEL0,0,PRIMITIVE,0,PRIMITIVE,ENVIRONMENT,TEXEL0,ENVIRONMENT,TEXEL0,0,PRIMITIVE,0);
            gDPSetPrimColor(dl++,0,0,55,58,45,a*210/255);
            gDPSetEnvColor(dl++,0,0,0,255);
            dl=Gfx_TextureIA8(dl,(void*)gItemIcons[0x7c],48,48,left,yy,size,size,49152/size,49152/size);
            gDPPipeSync(dl++);
            gDPLoadTextureBlock(dl++,gItemIcons[0x7a],G_IM_FMT_IA,G_IM_SIZ_8b,48,48,0,G_TX_NOMIRROR|G_TX_CLAMP,G_TX_NOMIRROR|G_TX_CLAMP,G_TX_NOMASK,G_TX_NOMASK,G_TX_NOLOD,G_TX_NOLOD);
            gSPWideTextureRectangle(dl++,left*4,yy*4,(left+size)*4,(yy+size)*4,G_TX_RENDERTILE,47*32,0,-49152/size,49152/size);
            if(group){
                int red,green,blue,pulse;
                QM_HeartColor(&red,&green,&blue,&pulse);
                gDPPipeSync(dl++);
                gDPSetPrimColor(dl++,0,0,red,green,blue,a*pulse/255);
                dl=Gfx_TextureIA8(dl,(void*)gItemIcons[0x79+group],48,48,left,yy,size,size,49152/size,49152/size);
            }
        }
        dl=QM_Count(dl,left+size+3,yy,i?pieces:gSaveContext.inventory.gsTokens,a,size);
    }
    return dl;
}
