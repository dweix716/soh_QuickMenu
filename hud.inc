/* QuickMenu A/B action hints use the native HUD geometry, textures and timing.
 * Keep live gameplay actions, button status, texture slots and alpha untouched. */
extern int QuickMenu_IsOpen(void), QuickMenu_IsVisible(void);
extern int QuickMenu_CanConfirm(void), QuickMenu_Session(void);
extern u32 QuickMenu_NowMs(void);

extern int QuickMenu_MusicFront(void),QuickMenu_PlayReady(void);
extern int QuickMenu_PageReady(void),QuickMenu_MapInFront(void);
enum { QM_HUD_GAME, QM_HUD_DECIDE };
typedef struct {
    int shown, target, phase, session, showReturn, alpha, confirmable;
    u32 alphaStart;
    float angle;
} QM_HudState;
static QM_HudState qmHud;

static void QM_HudStep(QM_HudState* s, int target, float frames) {
    /* Same half-turn and WREG(5) increments as Interface_Update.
     * Play_Draw runs once per logical game frame, with SoH interpolation. */
    if (target != s->target) {
        s->target = target;
        s->phase = 1;
        s->angle = 0.0f;
        return;
    }
    if (!s->phase) return;
    if (frames <= 0.0f) frames = 1.0f;
    s->angle += 31400.0f / frames;
    if (s->phase == 1 && s->angle >= 15700.0f) {
        s->angle = -15700.0f;
        s->shown = s->target;
        s->phase = 2;
    } else if (s->phase == 2 && s->angle >= 0.0f) {
        s->angle = 0.0f;
        s->phase = 0;
    }
}

/* Native KaleidoScope_SwitchPage resets visibility mode 50, whose timer
 * starts at 1. Interface_Update gives disabled buttons 70 immediately;
 * an enabled, not-yet-opaque button receives min(255, timer * 32), NOT
 * the previous alpha + 32. The pause menu uses R_UPDATE_RATE = 2 (30 Hz).
 * Sample its timer by elapsed time without changing QuickMenu/gameplay rate. */
static void QM_HudUpdateAlpha(QM_HudState* s, int confirmable, u32 now) {
    if (!confirmable) {
        s->alpha = 70;
    } else if (s->alpha != 255) {
        if (!s->confirmable) s->alphaStart = now;
        u32 elapsed = now - s->alphaStart;
        /* Clamp before multiplication, including after long pauses. */
        s->alpha = elapsed >= 234u ? 255 : (int)((1u + elapsed * 30u / 1000u) * 32u);
    }
    s->confirmable = confirmable;
}

static void QM_HudPrepare(PlayState* play, int fullUi) {
    int open = QuickMenu_IsOpen(), session = QuickMenu_Session();
    if (!fullUi || GameInteractor_NoUIActive() || play->pauseCtx.state || play->pauseCtx.debugState ||
        session != qmHud.session) {
        qmHud = (QM_HudState){0};
        qmHud.session = session;
        qmHud.alpha = 255;
        if (!fullUi || GameInteractor_NoUIActive() || play->pauseCtx.state || play->pauseCtx.debugState || !open)
            return;
    }
    qmHud.showReturn = open;
    if (open) {
        /* Keep the native angle while changing action and availability. */
        QM_HudUpdateAlpha(&qmHud, QuickMenu_MusicFront()?QuickMenu_PlayReady():(QuickMenu_MapInFront()?QuickMenu_PageReady():QuickMenu_CanConfirm()), QuickMenu_NowMs());
    }
    QM_HudStep(&qmHud, open ? QM_HUD_DECIDE : QM_HUD_GAME, WREG(5));
}

static float QM_HudAngle(InterfaceContext* interfaceCtx) {
    return (qmHud.phase || qmHud.shown != QM_HUD_GAME) ? qmHud.angle : interfaceCtx->unk_1F4;
}

static int QM_HudAAlpha(int nativeAlpha) {
    /* Both the A background and its text use this exact same alpha.
     * Return to the actual native alpha once the gameplay face is visible. */
    if (qmHud.shown != QM_HUD_DECIDE || nativeAlpha == 0) return nativeAlpha;
    return qmHud.alpha;
}

static void* QM_HudATexture(void* nativeTexture) {
    if (qmHud.shown == QM_HUD_GAME) return nativeTexture;
    return Interface_ActionLabelTexture(QuickMenu_MapInFront()?DO_ACTION_RETURN:DO_ACTION_DECIDE, 4);
}

static void* QM_HudBTexture(void* nativeTexture) {
    return qmHud.showReturn ? Interface_ActionLabelTexture(DO_ACTION_RETURN, 5) : nativeTexture;
}
