// The engine records one display list per logical tick. Poses are keyed by
// item and session, never by the recycled address of an arena allocation.
namespace {
struct QMRenderPose {
    Mtx* dest;
    int session;
    float value[6], velocity[6], tangent[6];
    bool moving, slot, shared;
    float rel;
};
struct QMRow {
    int session, axis, cx, cy, size, center, gap, count, wrap, target;
    float position, speed, delta;
    bool active, paired, steady, sampled;
    double stamp;
    float shown, error;
};
struct QMRenderFrame {
    QMRenderPose poses[96];
    unsigned char index[1280]; // zero means absent, otherwise slot + 1
    int keys[96];
    int count;
    unsigned time, span;
    bool timed;
    QMRow row;
};
QMRenderFrame qmFrames[2] = {};
unsigned qmCurrent = 0;
constexpr int qmRows[] = {0,0,1,1,3,3};

void QM_BeginFrame() {
    qmCurrent ^= 1;
    auto& frame = qmFrames[qmCurrent];
    for (int i=0; i<frame.count; ++i) frame.index[frame.keys[i]]=0;
    frame.count=0;
    frame.timed=false;
    frame.span=0;
    frame.row={};
}

float QM_BoundedSlope(float slope, float delta) {
    if (slope*delta<=0.0f) return 0.0f;
    return fabsf(slope)>1.5f*fabsf(delta) ? 1.5f*delta : slope;
}

float QM_Segment(float delta, float a, float b, float t) {
    const float s=1.0f-t;
    return delta*t*t*(3.0f-2.0f*t)+t*s*(s*QM_BoundedSlope(a,delta)-t*QM_BoundedSlope(b,delta));
}

// Slopes are physical velocities. Convert them into distances over THIS
// interval before interpolation; 45/55 ms samples can have the same speed.
void QM_InterpolatePoses(std::unordered_map<Mtx*, MtxF>& out, float t) {
    const auto& frame=qmFrames[qmCurrent];
    const auto& prev=qmFrames[qmCurrent^1];
    if (t<=0.0f || t>=1.0f || !frame.span) return;
    for (int i=0; i<frame.count; ++i) {
        const auto& p=frame.poses[i];
        if (!p.moving || p.shared) continue;
        auto it=out.find(p.dest);
        if (it==out.end()) continue;
        const auto& old=prev.poses[prev.index[frame.keys[i]]-1];
        for (int k=0;k<6;++k) {
            const float d=p.value[k]-old.value[k];
            if (d==0.0f) continue;
            const float start=prev.span?old.tangent[k]*frame.span:d;
            it->second.mf[qmRows[k]][k%2]=old.value[k]+QM_Segment(d,start,p.tangent[k]*frame.span,t);
        }
    }
}

// Evaluate one phase for all the slots. During a sustained hold use the
// elapsed time between render attempts, with a small correction toward
// the logical clock. Never change input targets, game time or other draws.
float QM_RowPhase(QMRow& row, const QMRow& old, float span, float t, double nowMs) {
    const float from=row.position-row.delta;
    const float nominal=t==1.0f?row.position:from+QM_Segment(row.delta,old.speed*span,row.speed*span,t);
    const QMRow& last=row.sampled?row:old;
    const double elapsed=nowMs-last.stamp;
    // 'shown' is expressed in the old cycle until this tick's first draw.
    const float prior=row.sampled?last.shown:from+(last.shown-old.position);
    float pos=nominal;
    if (row.steady && last.sampled && elapsed>=0.0 && elapsed<=100.0) {
        const float dt=static_cast<float>(elapsed);
        const float predicted=prior+row.speed*dt;
        const float limit=fabsf(row.speed)*12.0f;
        const float error=(predicted-nominal)*(100.0f/(100.0f+dt));
        pos+=fmaxf(-limit,fminf(limit,error));
        if (row.speed>0.0f) pos=fminf((float)row.target,fmaxf(prior,pos));
        else pos=fmaxf((float)row.target,fminf(prior,pos));
    } else if (!row.steady && old.steady && old.sampled && row.delta*old.speed>0.0f) {
        // Blend out the last timing correction on release or at the list edge.
        float start=from+old.error;
        if (t<1.0f) pos=start+QM_Segment(row.position-start,old.speed*span,row.speed*span,t);
    }
    row.sampled=true;
    row.stamp=nowMs;
    row.shown=pos;
    row.error=pos-nominal;
    return pos;
}
}

extern "C" void QuickMenu_SetPoseTime(unsigned now) {
    auto& frame=qmFrames[qmCurrent];
    const auto& prev=qmFrames[qmCurrent^1];
    frame.time=now;
    frame.timed=true;
    const unsigned dt=now-prev.time; // handles SDL tick wrap
    frame.span=prev.timed && dt<=100u?dt:0;
}

extern "C" void QuickMenu_RecordPose(Mtx* dest,int key,int session) {
    auto& frame=qmFrames[qmCurrent];
    const auto& prev=qmFrames[qmCurrent^1];
    if (!is_recording || !dest || key<0 || key>=1280 || frame.count>=96 || frame.index[key]) return;
    const auto* mat=Matrix_GetCurrent();
    auto& p=frame.poses[frame.count];
    frame.keys[frame.count]=key;
    frame.index[key]=static_cast<unsigned char>(++frame.count);
    p.dest=dest;
    p.session=session;
    p.moving=p.slot=p.shared=false;
    const auto* old=prev.index[key]?&prev.poses[prev.index[key]-1]:nullptr;
    if (old && (old->session!=session || !frame.span)) old=nullptr;
    for (int k=0;k<6;++k) {
        p.value[k]=mat->mf[qmRows[k]][k%2];
        const float d=old?p.value[k]-old->value[k]:0.0f;
        const float v=p.velocity[k]=old?d/frame.span:0.0f;
        const float correction=old && prev.span?(v-old->velocity[k])*frame.span/(frame.span+prev.span):0.0f;
        p.tangent[k]=QM_BoundedSlope(v+correction,v);
        if (d!=0.0f) p.moving=true;
    }
}

extern "C" void QuickMenu_RecordRow(int session,int axis,int cx,int cy,int size,int center,int gap,
                                     int count,int wrap,int target,float pos,float speed) {
    if (!is_recording || count<=0) return;
    auto& frame=qmFrames[qmCurrent];
    auto& row=frame.row;
    const auto& old=qmFrames[qmCurrent^1].row;
    row.session=session; row.axis=axis; row.cx=cx; row.cy=cy;
    row.size=size; row.center=center; row.gap=gap;
    row.count=count; row.wrap=wrap; row.target=target;
    row.position=pos; row.speed=speed; row.active=true;
    if (!frame.span || !old.active || old.session!=session || old.axis!=axis ||
        old.cx!=cx || old.cy!=cy || old.size!=size || old.center!=center ||
        old.gap!=gap || old.count!=count || old.wrap!=wrap) return;
    row.delta=pos-old.position;
    if (wrap && fabsf(row.delta)>2*count) row.delta-=roundf(row.delta/count)*count;
    row.paired=true;
    row.steady=speed!=0.0f && fabsf(speed-old.speed)<0.000001f &&
               fabsf(row.delta-speed*frame.span)<0.0001f;
}

extern "C" void QuickMenu_RecordSlot(int key,float rel) {
    auto& frame=qmFrames[qmCurrent];
    if (!frame.row.active || key<0 || key>=1280 || !frame.index[key]) return;
    auto& p=frame.poses[frame.index[key]-1];
    p.slot=true;
    p.rel=rel;
    const auto& prev=qmFrames[qmCurrent^1];
    if (!frame.row.paired || frame.row.delta==0.0f || !prev.index[key]) return;
    const auto& old=prev.poses[prev.index[key]-1];
    // A wrapped copy on the opposite side must never sweep across the row.
    p.shared=old.slot && old.session==p.session && fabsf(old.rel-rel-frame.row.delta)<=0.001f;
}

// Called directly before submission, including the native (t=1) endpoint.
// CN builds prepare all interpolation maps up front. Sampling at preparation
// time would assign identical timestamps to an entire batch.
static void QM_PresentScrollAt(std::unordered_map<Mtx*, MtxF>& out, float t, double nowMs) {
    auto& frame=qmFrames[qmCurrent];
    const auto& prev=qmFrames[qmCurrent^1];
    auto& row=frame.row;
    if (!row.paired || !frame.count || row.delta==0.0f || t<=0.0f || t>1.0f) return;
    const float pos=QM_RowPhase(row,prev.row,(float)frame.span,t,nowMs);
    if (t==1.0f && pos==row.position) return;
    for (int i=0;i<frame.count;i++) {
        const auto& p=frame.poses[i];
        if (!p.shared) continue;
        const float rel=p.rel+(row.position-pos);
        const float sz=QM_ScrollSize(fabsf(rel),row.size,row.center);
        const float offset=QM_ScrollDistance(rel,row.size,row.center,row.gap);
        MtxF m={};
        m.mf[0][0]=m.mf[1][1]=QM_IconScale(sz,row.size);
        m.mf[2][2]=m.mf[3][3]=1.0f;
        m.mf[3][0]=row.cx-160.0f+(row.axis?0.0f:offset)-sz*0.5f;
        m.mf[3][1]=120.0f-row.cy-(row.axis?offset:0.0f)+sz*0.5f;
        out[p.dest]=m;
    }
}

void QuickMenu_PresentScroll(std::unordered_map<Mtx*, MtxF>& out, float t) {
    const auto& row=qmFrames[qmCurrent].row;
    if (!row.paired || row.delta==0.0f) return;
    const auto now=std::chrono::steady_clock::now().time_since_epoch();
    QM_PresentScrollAt(out,t,std::chrono::duration<double,std::milli>(now).count());
}
