/* QuickMenu v0.4: direction 0 up, 1 right, 2 down, 3 left. */
extern int QuickMenu_R3Down(void);
static int qmOpen, qmPreviousR3, qmDir=-1, qmIndex=-1, qmLastDir=-1, qmLastIndex=-1, qmStick=-1, qmRepeat;
static int qmCount[4];
static struct { int item, slot, type, value; } qmEntries[4][32];
static void QM_Add(int d,int item,int slot,int type,int value) {
    int n=qmCount[d]; if(n>=32)return;
    qmEntries[d][n].item=item; qmEntries[d][n].slot=slot; qmEntries[d][n].type=type; qmEntries[d][n].value=value; qmCount[d]++;
}
static void QM_Refresh(void) {
    static const int rightSlots[]={SLOT_STICK,SLOT_SLINGSHOT,SLOT_BOW,SLOT_BOMB,SLOT_HOOKSHOT,SLOT_NUT,SLOT_HAMMER,SLOT_BEAN,SLOT_BOTTLE_1,SLOT_BOTTLE_2,SLOT_BOTTLE_3,SLOT_BOTTLE_4};
    static const int leftSlots[]={SLOT_DINS_FIRE,SLOT_FARORES_WIND,SLOT_NAYRUS_LOVE};
    int t,v,s,item,d,i; for(d=0;d<4;d++)qmCount[d]=0;
    for(t=0;t<4;t++)for(v=1;v<=3;v++) {
        if(t==EQUIP_TYPE_BOOTS && v==1 && !LINK_IS_ADULT)continue;
        if((CHECK_OWNED_EQUIP(t,v-1) || (t==EQUIP_TYPE_BOOTS && v==1 && LINK_IS_ADULT)) && CHECK_AGE_REQ_EQUIP(t,v))
            QM_Add(t==EQUIP_TYPE_BOOTS?3:t==EQUIP_TYPE_TUNIC?2:0,ITEM_SWORD_KOKIRI+t*3+v-1,-1,t,v);
    }
    for(i=0;i<ARRAY_COUNT(rightSlots);i++) {
        s=rightSlots[i];item=gSaveContext.inventory.items[s];
        if(item!=ITEM_NONE && CHECK_AGE_REQ_SLOT(s))QM_Add(1,item,s,-1,0);
    }
    if(gSaveContext.inventory.items[SLOT_TRADE_CHILD]==ITEM_MASK_TRUTH && CHECK_AGE_REQ_SLOT(SLOT_TRADE_CHILD))QM_Add(3,ITEM_MASK_TRUTH,SLOT_TRADE_CHILD,-1,0);
    if(gSaveContext.inventory.items[SLOT_LENS]==ITEM_LENS && CHECK_AGE_REQ_SLOT(SLOT_LENS))QM_Add(3,ITEM_LENS,SLOT_LENS,-1,0);
    for(i=0;i<ARRAY_COUNT(leftSlots);i++) {
        s=leftSlots[i];item=gSaveContext.inventory.items[s];
        if(item!=ITEM_NONE && CHECK_AGE_REQ_SLOT(s))QM_Add(3,item,s,-1,0);
    }
    item=gSaveContext.inventory.items[SLOT_OCARINA];
    if((item==ITEM_OCARINA_FAIRY || item==ITEM_OCARINA_TIME) && CHECK_AGE_REQ_SLOT(SLOT_OCARINA))QM_Add(3,item,SLOT_OCARINA,-1,0);
}
static void QM_Confirm(PlayState* play,int key) {
    int d=qmLastDir,n=qmLastIndex,item,slot,type,value,i,same;
    if(d<0 || n<0 || n>=qmCount[d])return;
    item=qmEntries[d][n].item;slot=qmEntries[d][n].slot;type=qmEntries[d][n].type;value=qmEntries[d][n].value;
    if(type>=0) {
        if(key!=-1)return;
        if(type==EQUIP_TYPE_BOOTS && CUR_EQUIP_VALUE(type)==value)value=EQUIP_VALUE_BOOTS_KOKIRI;
        Inventory_ChangeEquipment(type,value);
        if(type==EQUIP_TYPE_SWORD) {
            if(item==ITEM_SWORD_BGS && !gSaveContext.bgsFlag && CHECK_OWNED_EQUIP_ALT(EQUIP_TYPE_SWORD,EQUIP_INV_SWORD_BROKENGIANTKNIFE))item=ITEM_SWORD_KNIFE;
            gSaveContext.equips.buttonItems[0]=item;gSaveContext.infTable[29]=0;
            if(item==ITEM_SWORD_BGS && gSaveContext.bgsFlag)gSaveContext.swordHealth=8;
            Interface_LoadItemIcon1(play,0);
        }
        Player_SetEquipmentData(play,GET_PLAYER(play));
    } else {
        if(key<0 || key>=ARRAY_COUNT(gSaveContext.equips.cButtonSlots))return;
        same=gSaveContext.equips.buttonItems[key+1]!=ITEM_NONE && gSaveContext.equips.cButtonSlots[key]==slot;
        for(i=0;i<ARRAY_COUNT(gSaveContext.equips.cButtonSlots);i++) {
            if(gSaveContext.equips.cButtonSlots[i]==slot) {
                gSaveContext.equips.buttonItems[i+1]=ITEM_NONE;gSaveContext.equips.cButtonSlots[i]=SLOT_NONE;
            }
        }
        if(!same){gSaveContext.equips.buttonItems[key+1]=item;gSaveContext.equips.cButtonSlots[key]=slot;Interface_LoadItemIcon1(play,key+1);}
    }
    Audio_PlaySoundGeneral(NA_SE_SY_DECIDE,&gSfxDefaultPos,4,&gSfxDefaultFreqAndVolScale,&gSfxDefaultFreqAndVolScale,&gSfxDefaultReverb);
}
static void QM_Sound(u16 id) {
    Audio_PlaySoundGeneral(id,&gSfxDefaultPos,4,&gSfxDefaultFreqAndVolScale,&gSfxDefaultFreqAndVolScale,&gSfxDefaultReverb);
}
static void QM_Move(int d) {
    if(qmDir<0){if(!qmCount[d])return;qmDir=d;qmIndex=0;}
    else if(d==qmDir){if(qmIndex+1<qmCount[d])qmIndex++;}
    else if(d==(qmDir+2)%4){if(qmIndex==0){qmDir=-1;qmIndex=-1;return;}qmIndex--;}
    else {if(!qmCount[d])return;qmDir=d;qmIndex=0;}
    qmLastDir=qmDir;qmLastIndex=qmIndex;
}
static int QM_Tick(PlayState* play) {
    int r3=QuickMenu_R3Down(),edge=r3&&!qmPreviousR3,d=-1,x,y,k,oldDir,oldIndex;
    static const int keys[]={BTN_CLEFT,BTN_CDOWN,BTN_CRIGHT,BTN_DUP,BTN_DDOWN,BTN_DLEFT,BTN_DRIGHT};
    Input* in=&play->state.input[0];Player* p=GET_PLAYER(play);qmPreviousR3=r3;
    if(!p || gSaveContext.gameMode!=GAMEMODE_NORMAL || play->pauseCtx.state || play->pauseCtx.debugState || play->msgCtx.msgMode!=MSGMODE_NONE || Play_InCsMode(play) || play->transitionTrigger!=TRANS_TRIGGER_OFF || play->transitionMode!=TRANS_MODE_OFF || play->gameOverCtx.state!=GAMEOVER_INACTIVE || (p->stateFlags2 & PLAYER_STATE2_OCARINA_PLAYING) || (p->stateFlags1 & (PLAYER_STATE1_DEAD|PLAYER_STATE1_GETTING_ITEM|PLAYER_STATE1_START_CHANGING_HELD_ITEM))) {qmOpen=0;return 0;}
    if(edge){if(qmOpen){qmOpen=0;QM_Sound(NA_SE_SY_WIN_CLOSE);return 1;}QM_Refresh();qmOpen=1;QM_Sound(NA_SE_SY_WIN_OPEN);qmDir=qmIndex=qmLastDir=qmLastIndex=qmStick=-1;qmRepeat=0;return 1;}
    if(!qmOpen)return 0;
    if(in->press.button & BTN_B){qmOpen=0;QM_Sound(NA_SE_SY_WIN_CLOSE);return 1;}
    x=in->cur.stick_x;y=in->cur.stick_y;
    if(x>35 || x< -35 || y>35 || y< -35) d=(x<0?-x:x)>(y<0?-y:y)?(x>0?1:3):(y>0?0:2);
    if(d>=0 && (d!=qmStick || --qmRepeat<=0)){oldDir=qmDir;oldIndex=qmIndex;QM_Move(d);if(oldDir!=qmDir || oldIndex!=qmIndex)QM_Sound(NA_SE_SY_CURSOR);qmRepeat=CVarGetInteger(CVAR_ENHANCEMENT("QuickMenu.Repeat"),5);if(qmRepeat<2)qmRepeat=2;if(qmRepeat>12)qmRepeat=12;}
    qmStick=d;
    if(in->press.button & BTN_A)QM_Confirm(play,-1);
    for(k=0;k<(CVarGetInteger(CVAR_ENHANCEMENT("DpadEquips"),0)?7:3);k++)if(in->press.button & keys[k]){QM_Confirm(play,k);break;}
    return 1;
}
int QuickMenu_GetCount(int d){return qmOpen?qmCount[d]:0;}
int QuickMenu_IsOpen(void){return qmOpen;}
int QuickMenu_GetItem(int d,int n){return d>=0 && d<4 && n>=0 && n<qmCount[d]?qmEntries[d][n].item:-1;}
int QuickMenu_GetSlot(int d,int n){return d>=0 && d<4 && n>=0 && n<qmCount[d]?qmEntries[d][n].slot:-1;}
int QuickMenu_GetCenterSlot(void){return QuickMenu_GetSlot(qmLastDir,qmLastIndex);}
int QuickMenu_GetDir(void){return qmDir;}
int QuickMenu_GetIndex(void){return qmIndex;}
int QuickMenu_GetCenter(void){return QuickMenu_GetItem(qmLastDir,qmLastIndex);}
void QuickMenu_Reset(void){qmOpen=0;qmPreviousR3=QuickMenu_R3Down();}
