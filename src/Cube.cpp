#include "Cube.h"

namespace rcs {

namespace {

// For each face: which axis its layer lies on, the coordinate value that
// selects that layer, and the base 90-degree rotation matrix for a
// clockwise turn of that face.
struct FaceRotation {
    int axis;
    int layer;
    Mat3 cw;
};

const FaceRotation& faceRotation(Face f) {
    static const Mat3 RX = rotX();
    static const Mat3 RY = rotY();
    static const Mat3 RZ = rotZ();
    static const Mat3 RXi = inverseRot(RX);
    static const Mat3 RYi = inverseRot(RY);
    static const Mat3 RZi = inverseRot(RZ);

    static const FaceRotation table[NUM_FACES] = {
        /* U */ FaceRotation{1, +1, RY},
        /* D */ FaceRotation{1, -1, RYi},
        /* L */ FaceRotation{0, -1, RXi},
        /* R */ FaceRotation{0, +1, RX},
        /* F */ FaceRotation{2, +1, RZ},
        /* B */ FaceRotation{2, -1, RZi},
    };
    return table[static_cast<int>(f)];
}

Mat3 rotationForMove(const Move& mv) {
    const FaceRotation& fr = faceRotation(mv.face);
    switch (mv.turn) {
        case Turn::CW:     return fr.cw;
        case Turn::CCW:    return inverseRot(fr.cw);
        case Turn::DOUBLE: return fr.cw.multiply(fr.cw);
    }
    return Mat3::identity(); // unreachable
}

} // namespace

Cube::Cube() { reset(); }

void Cube::reset() {
    int idx = 0;
    // 8 corners: all coordinates in {-1, +1}
    for (int x : {-1, 1})
        for (int y : {-1, 1})
            for (int z : {-1, 1}) {
                Vec3 p{x, y, z};
                cubies_[idx++] = Cubie{p, p, Mat3::identity()};
            }
    // 12 edges: exactly one coordinate is 0, the other two are +-1
    for (int x : {-1, 0, 1})
        for (int y : {-1, 0, 1})
            for (int z : {-1, 0, 1}) {
                int zeros = (x == 0) + (y == 0) + (z == 0);
                if (zeros != 1) continue;
                Vec3 p{x, y, z};
                cubies_[idx++] = Cubie{p, p, Mat3::identity()};
            }
}

bool Cube::isSolved() const {
    for (const auto& c : cubies_) {
        if (c.pos != c.home) return false;
        if (c.orient != Mat3::identity()) return false;
    }
    return true;
}

void Cube::rotateLayer(int axis, int layerValue, const Mat3& rot) {
    for (auto& c : cubies_) {
        int coord = (axis == 0) ? c.pos.x : (axis == 1) ? c.pos.y : c.pos.z;
        if (coord != layerValue) continue;
        c.pos = rot.apply(c.pos);
        c.orient = rot.multiply(c.orient);
    }
}

void Cube::applyMove(const Move& mv) {
    const FaceRotation& fr = faceRotation(mv.face);
    rotateLayer(fr.axis, fr.layer, rotationForMove(mv));
}

void Cube::applyMoves(const std::vector<Move>& seq) {
    for (const auto& mv : seq) applyMove(mv);
}

bool Cube::operator==(const Cube& other) const {
    for (int i = 0; i < NUM_CUBIES; ++i) {
        if (cubies_[i].pos != other.cubies_[i].pos) return false;
        if (cubies_[i].orient != other.cubies_[i].orient) return false;
    }
    return true;
}

int Cube::numMisplacedCorners() const {
    int count = 0;
    for (int i = 0; i < NUM_CORNERS; ++i) {
        const auto& c = cubies_[i];
        if (c.pos != c.home || c.orient != Mat3::identity()) ++count;
    }
    return count;
}

int Cube::numMisplacedEdges() const {
    int count = 0;
    for (int i = NUM_CORNERS; i < NUM_CUBIES; ++i) {
        const auto& c = cubies_[i];
        if (c.pos != c.home || c.orient != Mat3::identity()) ++count;
    }
    return count;
}

} // namespace rcs
