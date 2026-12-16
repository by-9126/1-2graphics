#include "algo_transform.h"

#include <cmath>

namespace fp2d {

namespace {
    const double PI = 3.14159265358979323846;

    double degToRad(double deg) {
        return deg * PI / 180.0;
    }

    double radToDeg(double rad) {
        return rad * 180.0 / PI;
    }

    double distanceBetween(const Point2D& a, const Point2D& b) {
        double dx = b.x - a.x;
        double dy = b.y - a.y;
        return std::sqrt(dx * dx + dy * dy);
    }
}

Matrix3x3::Matrix3x3() {
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            m[r][c] = (r == c) ? 1.0 : 0.0;
        }
    }
}

Matrix3x3 makeIdentity() {
    return Matrix3x3();
}

Matrix3x3 multiplyMatrix3x3(const Matrix3x3& A, const Matrix3x3& B) {
    Matrix3x3 C;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            C.m[r][c] = A.m[r][0] * B.m[0][c] +
                        A.m[r][1] * B.m[1][c] +
                        A.m[r][2] * B.m[2][c];
        }
    }
    return C;
}

Point2D applyMatrix(const Matrix3x3& M, const Point2D& p) {
    double nx = M.m[0][0] * p.x + M.m[0][1] * p.y + M.m[0][2];
    double ny = M.m[1][0] * p.x + M.m[1][1] * p.y + M.m[1][2];
    double nw = M.m[2][0] * p.x + M.m[2][1] * p.y + M.m[2][2];
    if (std::fabs(nw) > 1e-9 && std::fabs(nw - 1.0) > 1e-9) {
        nx /= nw;
        ny /= nw;
    }
    return Point2D(nx, ny);
}

Matrix3x3 makeTranslation(double tx, double ty) {
    Matrix3x3 M;
    M.m[0][2] = tx;
    M.m[1][2] = ty;
    return M;
}

Matrix3x3 makeRotation(double angleDeg) {
    double rad = degToRad(angleDeg);
    double c = std::cos(rad);
    double s = std::sin(rad);

    Matrix3x3 M;
    M.m[0][0] =  c; M.m[0][1] = -s;
    M.m[1][0] =  s; M.m[1][1] =  c;
    return M;
}

Matrix3x3 makeScale(double sx, double sy) {
    Matrix3x3 M;
    M.m[0][0] = sx;
    M.m[1][1] = sy;
    return M;
}

Matrix3x3 makeRotationAround(double angleDeg, const Point2D& center) {
    // M = T(center) * R(angle) * T(-center)
    Matrix3x3 T1 = makeTranslation(-center.x, -center.y);
    Matrix3x3 R  = makeRotation(angleDeg);
    Matrix3x3 T2 = makeTranslation(center.x, center.y);
    return multiplyMatrix3x3(T2, multiplyMatrix3x3(R, T1));
}

Matrix3x3 makeScaleAround(double sx, double sy, const Point2D& center) {
    // M = T(center) * S(sx, sy) * T(-center)
    Matrix3x3 T1 = makeTranslation(-center.x, -center.y);
    Matrix3x3 S  = makeScale(sx, sy);
    Matrix3x3 T2 = makeTranslation(center.x, center.y);
    return multiplyMatrix3x3(T2, multiplyMatrix3x3(S, T1));
}

Matrix3x3 makeReflectionX() {
    Matrix3x3 M;
    M.m[1][1] = -1.0;
    return M;
}

Matrix3x3 makeReflectionY() {
    Matrix3x3 M;
    M.m[0][0] = -1.0;
    return M;
}

Matrix3x3 makeReflectionLine(const Point2D& lineP1, const Point2D& lineP2) {
    double dx = lineP2.x - lineP1.x;
    double dy = lineP2.y - lineP1.y;
    if (std::fabs(dx) < 1e-9 && std::fabs(dy) < 1e-9) {
        return makeIdentity();
    }

    double angleDeg = radToDeg(std::atan2(dy, dx));
    // M = T(p1) * R(angle) * RefX * R(-angle) * T(-p1)
    Matrix3x3 T1   = makeTranslation(-lineP1.x, -lineP1.y);
    Matrix3x3 Rneg = makeRotation(-angleDeg);
    Matrix3x3 RefX = makeReflectionX();
    Matrix3x3 Rpos = makeRotation(angleDeg);
    Matrix3x3 T2   = makeTranslation(lineP1.x, lineP1.y);

    Matrix3x3 M = multiplyMatrix3x3(Rneg, T1);
    M = multiplyMatrix3x3(RefX, M);
    M = multiplyMatrix3x3(Rpos, M);
    M = multiplyMatrix3x3(T2, M);
    return M;
}

Point2D translatePoint(const Point2D& p, double tx, double ty) {
    return applyMatrix(makeTranslation(tx, ty), p);
}

Point2D rotatePointAround(const Point2D& p, double angleDeg, const Point2D& center) {
    return applyMatrix(makeRotationAround(angleDeg, center), p);
}

Point2D scalePointAround(const Point2D& p, double sx, double sy, const Point2D& center) {
    return applyMatrix(makeScaleAround(sx, sy, center), p);
}

Point2D reflectPointLine(const Point2D& p, const Point2D& lineP1, const Point2D& lineP2) {
    return applyMatrix(makeReflectionLine(lineP1, lineP2), p);
}

Point2D getWallCenter(const Wall& wall) {
    return Point2D((wall.p1.x + wall.p2.x) * 0.5,
                   (wall.p1.y + wall.p2.y) * 0.5);
}

void transformWall(Wall& wall, const Matrix3x3& M) {
    wall.p1 = applyMatrix(M, wall.p1);
    wall.p2 = applyMatrix(M, wall.p2);
}

void transformDoor(Door& door, const Matrix3x3& M, bool flipSwing) {
    door.hinge    = applyMatrix(M, door.hinge);
    door.endPoint = applyMatrix(M, door.endPoint);
    door.radius   = distanceBetween(door.hinge, door.endPoint);

    if (flipSwing) {
        door.swingDir = -door.swingDir;
    }

    double baseAngle = radToDeg(std::atan2(door.endPoint.y - door.hinge.y,
                                           door.endPoint.x - door.hinge.x));
    door.startAngle = baseAngle;
    door.endAngle   = baseAngle + (door.swingDir >= 0 ? 90.0 : -90.0);
}

void transformWindow(WindowOpening& win, const Matrix3x3& M) {
    win.p1 = applyMatrix(M, win.p1);
    win.p2 = applyMatrix(M, win.p2);
}

void transformFurniture(Furniture& furn, const Matrix3x3& M,
                        double deltaAngleDeg, double scaleX, double scaleY) {
    furn.center = applyMatrix(M, furn.center);
    furn.angleDeg += deltaAngleDeg;
    if (scaleX > 0.0) {
        furn.width *= scaleX;
    }
    if (scaleY > 0.0) {
        furn.height *= scaleY;
    }
    if (scaleX > 0.0 && scaleY > 0.0) {
        furn.radius *= (scaleX + scaleY) * 0.5;
    }
}

void transformRoom(std::vector<Wall>& walls, const std::vector<size_t>& wallIndices,
                   const Matrix3x3& M) {
    for (size_t i = 0; i < wallIndices.size(); ++i) {
        size_t idx = wallIndices[i];
        if (idx < walls.size()) {
            transformWall(walls[idx], M);
        }
    }
}

} // namespace fp2d
