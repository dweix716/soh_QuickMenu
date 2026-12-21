// QuickMenu only. History is keyed by element, never by a reused graphics
// arena address. Keep the stock matrix for missing frames and new sessions.
namespace {
struct QMRenderPose {
    Mtx* dest;
    int session;
    float value[6], delta[6], tangent[6];
    bool moving;
};
struct QMRenderFrame {
    QMRenderPose poses[96]; // 4 arms x 8 candidates, overlays, centers and frames
    unsigned char index[1280]; // zero means absent, otherwise slot + 1
    int keys[96];
    int count;
};
QMRenderFrame qmFrames[2] = {};
unsigned qmCurrent = 0;
constexpr int qmRows[] = {0,0,1,1,3,3};

void QM_BeginFrame() {
    qmCurrent ^= 1;
    auto& frame = qmFrames[qmCurrent];
    for (int i=0; i<frame.count; ++i) frame.index[frame.keys[i]]=0;
    frame.count=0;
}

// Causal Hermite interpolation. Carry the last endpoint tangent, limit it
// to this segment and never extrapolate past either recorded pose.
float QM_BoundedSlope(float slope, float delta) {
    if (slope*delta<=0.0f) return 0.0f;
    return fabsf(slope)>1.5f*fabsf(delta) ? 1.5f*delta : slope;
}
void QM_InterpolatePoses(std::unordered_map<Mtx*, MtxF>& out, float t) {
    const auto& frame=qmFrames[qmCurrent];
    const auto& prev=qmFrames[qmCurrent^1];
    if (t<=0.0f || t>=1.0f || !frame.count) return;
    const float s=1.0f-t;
    for (int i=0; i<frame.count; ++i) {
        const auto& p=frame.poses[i];
        if (!p.moving) continue;
        auto it=out.find(p.dest);
        if (it==out.end()) continue;
        const auto& old=prev.poses[prev.index[frame.keys[i]]-1];
        for (int k=0;k<6;++k) {
            const float d=p.delta[k];
            if (d==0.0f) continue;
            const float start=QM_BoundedSlope(old.tangent[k],d);
            it->second.mf[qmRows[k]][k%2]=old.value[k]+d*t*t*(3.0f-2.0f*t)
                                           +t*s*(s*start-t*p.tangent[k]);
        }
    }
}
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
    p.moving=false;
    const auto* old=prev.index[key]?&prev.poses[prev.index[key]-1]:nullptr;
    if (old && old->session!=session) old=nullptr;
    for (int k=0;k<6;++k) {
        p.value[k]=mat->mf[qmRows[k]][k%2];
        float d=p.delta[k]=old?p.value[k]-old->value[k]:0.0f;
        p.tangent[k]=old?QM_BoundedSlope(d+0.5f*(d-old->delta[k]),d):0.0f;
        if (d!=0.0f) p.moving=true;
    }
}
