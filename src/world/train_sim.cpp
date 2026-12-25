#include "world/train_sim.hpp"

void TrainSim::init() {
    stock.init();
    nextId = 1;
}

void TrainSim::freeAll() {
    stock.freeAll();
}

void TrainSim::clear() {
    stock.clear();
    nextId = 1;
}

RollingStock* TrainSim::findById(i32 id) {
    for (usize i = 0; i < stock.size(); ++i) {
        if (stock[i].id == id) return &stock[i];
    }
    return nullptr;
}

const RollingStock* TrainSim::findById(i32 id) const {
    for (usize i = 0; i < stock.size(); ++i) {
        if (stock[i].id == id) return &stock[i];
    }
    return nullptr;
}

static void pushHist(RollingStock& rs, i32 trackId, i32 pathIdx, i32 dir, f32 len, f32 startS) {
    rs.histHead = (rs.histHead + 1) % MAX_HIST_SEGS;
    rs.hist[rs.histHead] = {trackId, pathIdx, dir, len, startS};
    if (rs.histCount < MAX_HIST_SEGS) rs.histCount++;
}

static void seedLocoHistory(const TrackGraph& graph, RollingStock& loco) {
    loco.histHead = -1;
    loco.histCount = 0;
    const TrackPiece* tp = graph.findById(loco.trackId);
    if (!tp) return;
    // Walk backwards 4 tracks so coupled wagons have immediate valid history at spawn!
    i32 tids[5], pidxs[5], dirs[5];
    f32 lens[5];
    int count = 0;

    i32 tid = loco.trackId;
    i32 pidx = loco.pathIdx;
    i32 dir = loco.dir;
    for (int i = 0; i < 4; ++i) {
        const TrackPiece* cur = graph.findById(tid);
        if (!cur) break;
        i32 entryPort = (dir >= 0) ? cur->paths[pidx].portA : cur->paths[pidx].portB;
        if (entryPort < 0) break;
        i32 prevTid = -1, prevPath = 0, prevDir = 1;
        f32 prevS = 0;
        if (!graph.stepToConnectedTrack(tid, entryPort, prevTid, prevPath, prevS, prevDir)) break;
        const TrackPiece* prevP = graph.findById(prevTid);
        if (!prevP) break;
        // stepToConnectedTrack stepped backwards, so travel direction along prevP is inverted
        tids[count] = prevTid;
        pidxs[count] = prevPath;
        dirs[count] = -prevDir;
        lens[count] = prevP->paths[prevPath].length;
        ++count;
        tid = prevTid;
        pidx = prevPath;
        dir = -prevDir;
    }

    // Push oldest first into ring buffer
    for (int i = count - 1; i >= 0; --i) {
        f32 ss = (dirs[i] >= 0) ? 0.0f : lens[i];
        pushHist(loco, tids[i], pidxs[i], dirs[i], lens[i], ss);
    }
}

i32 TrainSim::addLoco(TrainSystem sys, const TrackGraph& graph, i32 partId, i32 trackId, i32 pathIdx, f32 s, i32 dir) {
    (void)sys;
    RollingStock rs;
    memset(&rs, 0, sizeof(rs));
    rs.id = nextId++;
    rs.partId = partId;
    rs.isLoco = true;
    rs.trackId = trackId;
    rs.pathIdx = pathIdx;
    rs.s = s;
    rs.dir = (dir >= 0) ? 1 : -1;
    rs.coupledToLocoId = -1;
    rs.trainOrder = 0;
    rs.histHead = -1;
    seedLocoHistory(graph, rs);
    stock.push(rs);
    syncTransforms(graph);
    return rs.id;
}

i32 TrainSim::addWagon(TrainSystem sys, const TrackGraph& graph, i32 partId, i32 trackId, i32 pathIdx, f32 s, i32 dir) {
    (void)sys;
    RollingStock rs;
    memset(&rs, 0, sizeof(rs));
    rs.id = nextId++;
    rs.partId = partId;
    rs.isLoco = false;
    rs.trackId = trackId;
    rs.pathIdx = pathIdx;
    rs.s = s;
    rs.dir = (dir >= 0) ? 1 : -1;
    rs.coupledToLocoId = -1;
    rs.trainOrder = 0;
    rs.histHead = -1;
    stock.push(rs);
    autoCoupleAll(graph);
    syncTransforms(graph);
    return rs.id;
}

bool TrainSim::removeStock(i32 id) {
    for (usize i = 0; i < stock.size(); ++i) {
        if (stock[i].id == id) {
            bool wasLoco = stock[i].isLoco;
            stock.eraseAt(i);
            if (wasLoco) {
                for (usize j = 0; j < stock.size(); ++j) {
                    if (stock[j].coupledToLocoId == id) {
                        stock[j].coupledToLocoId = -1;
                        stock[j].trainOrder = 0;
                    }
                }
            }
            return true;
        }
    }
    return false;
}

void TrainSim::removeOnTrack(i32 trackId) {
    for (i32 i = (i32)stock.size() - 1; i >= 0; --i) {
        if (stock[(usize)i].trackId == trackId) {
            removeStock(stock[(usize)i].id);
        }
    }
}

void TrainSim::autoCoupleAll(const TrackGraph& graph) {
    syncTransforms(graph);
    // Attach uncoupled wagons that are close to a loco or the tail of its consist
    for (usize w = 0; w < stock.size(); ++w) {
        RollingStock& wag = stock[w];
        if (wag.isLoco || wag.coupledToLocoId != -1) continue;
        f32 bestDist = 2.2f * PART_SCALE;
        i32 bestLoco = -1;
        i32 bestOrder = 1;

        for (usize l = 0; l < stock.size(); ++l) {
            const RollingStock& loco = stock[l];
            if (!loco.isLoco) continue;
            // Find current tail of this loco
            Vec3 tailPos = loco.worldPos;
            i32 maxOrd = 0;
            for (usize k = 0; k < stock.size(); ++k) {
                if (stock[k].coupledToLocoId == loco.id && stock[k].trainOrder > maxOrd) {
                    maxOrd = stock[k].trainOrder;
                    tailPos = stock[k].worldPos;
                }
            }
            f32 d = v3_distXZ(wag.worldPos, tailPos);
            if (d < bestDist) {
                bestDist = d;
                bestLoco = loco.id;
                bestOrder = maxOrd + 1;
            }
        }

        if (bestLoco != -1) {
            wag.coupledToLocoId = bestLoco;
            wag.trainOrder = bestOrder;
        }
    }
}

void TrainSim::advanceLoco(const TrackGraph& graph, RollingStock& loco, f32 ds) {
    if (m_fabsf(ds) < 1e-6f) return;
    const TrackPiece* tp = graph.findById(loco.trackId);
    if (!tp) { loco.speed = 0.0f; return; }

    f32 remaining = ds;
    int guard = 0;
    while (m_fabsf(remaining) > 1e-5f && guard++ < 8) {
        tp = graph.findById(loco.trackId);
        if (!tp) { loco.speed = 0.0f; break; }
        f32 pathLen = tp->paths[loco.pathIdx].length;
        f32 stepSign = (remaining >= 0.0f) ? 1.0f : -1.0f;
        f32 travelDir = (f32)loco.dir * stepSign; // +1 toward portB, -1 toward portA
        f32 newS = loco.s + remaining * (f32)loco.dir;

        if (newS >= 0.0f && newS <= pathLen) {
            loco.s = newS;
            remaining = 0.0f;
        } else {
            f32 overshoot = (travelDir > 0.0f) ? (newS - pathLen) : (-newS);
            i32 exitPort = (travelDir > 0.0f) ? tp->paths[loco.pathIdx].portB : tp->paths[loco.pathIdx].portA;

            if (exitPort < 0 || tp->isBumper) {
                // Stop cleanly at bumper!
                loco.s = (travelDir > 0.0f) ? pathLen : 0.0f;
                loco.speed = 0.0f;
                break;
            }

            i32 nxtTid = -1, nxtPath = 0, nxtDir = 1;
            f32 nxtS = 0.0f;
            if (!graph.stepToConnectedTrack(loco.trackId, exitPort, nxtTid, nxtPath, nxtS, nxtDir)) {
                // Stop cleanly at open track end (no derail!)
                loco.s = (travelDir > 0.0f) ? pathLen : 0.0f;
                loco.speed = 0.0f;
                break;
            }

            if (stepSign > 0.0f) {
                // Moving forward: push completed segment onto history so wagons follow exact switch branch!
                pushHist(loco, loco.trackId, loco.pathIdx, loco.dir, pathLen, (loco.dir >= 0) ? 0.0f : pathLen);
                loco.trackId = nxtTid;
                loco.pathIdx = nxtPath;
                loco.s = nxtS;
                loco.dir = nxtDir;
                remaining = overshoot;
            } else {
                // Moving in reverse: pop history if matching
                if (loco.histCount > 0 && loco.hist[loco.histHead].trackId == nxtTid) {
                    loco.histHead = (loco.histHead - 1 + MAX_HIST_SEGS) % MAX_HIST_SEGS;
                    loco.histCount--;
                }
                loco.trackId = nxtTid;
                loco.pathIdx = nxtPath;
                loco.s = nxtS;
                loco.dir = -nxtDir;
                remaining = -overshoot;
            }
        }
    }
}

static bool sampleBehindLoco(const TrackGraph& graph, const RollingStock& loco, f32 distBehind,
                             i32& outTid, i32& outPath, f32& outS, i32& outDir) {
    const TrackPiece* cur = graph.findById(loco.trackId);
    if (!cur) return false;
    f32 traveledBehind = (loco.dir >= 0) ? loco.s : (cur->paths[loco.pathIdx].length - loco.s);

    if (distBehind <= traveledBehind) {
        outTid = loco.trackId;
        outPath = loco.pathIdx;
        outDir = loco.dir;
        outS = (loco.dir >= 0) ? (loco.s - distBehind) : (loco.s + distBehind);
        return true;
    }

    f32 rem = distBehind - traveledBehind;
    for (int i = 0; i < loco.histCount; ++i) {
        i32 hi = (loco.histHead - i + MAX_HIST_SEGS) % MAX_HIST_SEGS;
        const PathHistSeg& seg = loco.hist[hi];
        if (rem <= seg.length) {
            outTid = seg.trackId;
            outPath = seg.pathIdx;
            outDir = seg.dir;
            outS = (seg.dir >= 0) ? (seg.length - rem) : rem;
            return true;
        }
        rem -= seg.length;
    }

    // Clamp to oldest known segment if history ran out
    if (loco.histCount > 0) {
        i32 hi = (loco.histHead - (loco.histCount - 1) + MAX_HIST_SEGS) % MAX_HIST_SEGS;
        const PathHistSeg& seg = loco.hist[hi];
        outTid = seg.trackId;
        outPath = seg.pathIdx;
        outDir = seg.dir;
        outS = seg.startS;
        return true;
    }
    return false;
}

void TrainSim::syncTransforms(const TrackGraph& graph) {
    // First update locomotives
    for (usize i = 0; i < stock.size(); ++i) {
        RollingStock& rs = stock[i];
        if (!rs.isLoco) continue;
        const TrackPiece* tp = graph.findById(rs.trackId);
        if (!tp) continue;
        TrackPointSample samp = TrackGraph::evaluatePath(*tp, rs.pathIdx, rs.s);
        rs.worldPos = samp.pos;
        rs.worldFwd = samp.tangent * (f32)rs.dir;
        rs.worldYaw = m_atan2f(rs.worldFwd.x, rs.worldFwd.z);
        f32 hl = m_sqrtf(rs.worldFwd.x * rs.worldFwd.x + rs.worldFwd.z * rs.worldFwd.z);
        rs.worldPitch = -m_atan2f(rs.worldFwd.y, hl);
    }

    // Then update wagons (coupled wagons follow exact locomotive path history!)
    for (usize i = 0; i < stock.size(); ++i) {
        RollingStock& rs = stock[i];
        if (rs.isLoco) continue;
        if (rs.coupledToLocoId != -1) {
            const RollingStock* loco = findById(rs.coupledToLocoId);
            if (loco) {
                f32 offset = (f32)rs.trainOrder * WAGON_SPACING;
                i32 tid, pidx, dir;
                f32 s;
                if (sampleBehindLoco(graph, *loco, offset, tid, pidx, s, dir)) {
                    rs.trackId = tid;
                    rs.pathIdx = pidx;
                    rs.s = s;
                    rs.dir = dir;
                }
            }
        }
        const TrackPiece* tp = graph.findById(rs.trackId);
        if (!tp) continue;
        TrackPointSample samp = TrackGraph::evaluatePath(*tp, rs.pathIdx, rs.s);
        rs.worldPos = samp.pos;
        rs.worldFwd = samp.tangent * (f32)rs.dir;
        rs.worldYaw = m_atan2f(rs.worldFwd.x, rs.worldFwd.z);
        f32 hl = m_sqrtf(rs.worldFwd.x * rs.worldFwd.x + rs.worldFwd.z * rs.worldFwd.z);
        rs.worldPitch = -m_atan2f(rs.worldFwd.y, hl);
    }
}

void TrainSim::update(TrainSystem sys, const TrackGraph& graph, f32 dt, i32 activeLocoId, bool keyUp, bool keyDown) {
    (void)sys;
    const f32 spdScale = PART_SCALE / 0.45f;
    for (usize i = 0; i < stock.size(); ++i) {
        RollingStock& rs = stock[i];
        if (!rs.isLoco) continue;

        if (rs.id == activeLocoId) {
            if (m_fabsf(rs.speed) <= 1e-5f && rs.reverseHold > 0.0f) {
                rs.reverseHold = m_max(0.0f, rs.reverseHold - dt);
                if (rs.reverseHold <= 0.0f) {
                    rs.pauseBlockDir = 0;
                }
            }

            if (keyUp && !keyDown) {
                if (rs.speed < -1e-5f) {
                    rs.speed += 3.6f * spdScale * dt; // Responsive firm braking from reverse
                    if (rs.speed >= 0.0f) {
                        rs.speed = 0.0f;
                        rs.reverseHold = 0.8f;
                        rs.pauseBlockDir = 1;
                    }
                } else if (rs.pauseBlockDir == 1 && rs.reverseHold > 0.0f) {
                    rs.speed = 0.0f; // Wait 0.8 seconds at standstill before changing to forward
                } else {
                    rs.reverseHold = 0.0f;
                    rs.pauseBlockDir = 0;
                    rs.speed += 2.2f * spdScale * dt;
                }
            } else if (keyDown && !keyUp) {
                if (rs.speed > 1e-5f) {
                    rs.speed -= 3.6f * spdScale * dt; // Responsive firm braking from forward
                    if (rs.speed <= 0.0f) {
                        rs.speed = 0.0f;
                        rs.reverseHold = 0.8f;
                        rs.pauseBlockDir = -1;
                    }
                } else if (rs.pauseBlockDir == -1 && rs.reverseHold > 0.0f) {
                    rs.speed = 0.0f; // Wait 0.8 seconds at standstill before changing to reverse
                } else {
                    rs.reverseHold = 0.0f;
                    rs.pauseBlockDir = 0;
                    rs.speed -= 1.8f * spdScale * dt;
                }
            }
            // When no key is held (or both), keep current speed unchanged!
            rs.speed = m_clamp(rs.speed, MAX_REV_SPEED, MAX_FWD_SPEED);
        }
        // Non-active locos keep their current cruising speed!

        if (m_fabsf(rs.speed) > 1e-4f) {
            advanceLoco(graph, rs, rs.speed * dt);
        }
    }

    syncTransforms(graph);
}
