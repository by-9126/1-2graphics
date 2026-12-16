#include "../src/algo_transform.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace fp2d;

static bool approxEqual(double a, double b, double eps = 1e-6) {
    return std::fabs(a - b) <= eps;
}

static bool expectPoint(const char* name, const Point2D& got, double ex, double ey) {
    bool ok = approxEqual(got.x, ex) && approxEqual(got.y, ey);
    std::printf("[%s] %-28s -> got (%.2f, %.2f), expected (%.2f, %.2f)\n",
                ok ? "PASS" : "FAIL", name, got.x, got.y, ex, ey);
    return ok;
}

int main() {
    bool allPassed = true;

    std::printf("=== Day 2: 2D Transformation 3x3 Matrix Unit Tests ===\n");

    // 1. Translation
    Point2D p1(100.0, 200.0);
    Point2D t1 = translatePoint(p1, 50.0, -40.0);
    allPassed &= expectPoint("Translate (+50, -40)", t1, 150.0, 160.0);

    // 2. Rotation 90 deg CCW around center (100, 100)
    Point2D p2(150.0, 100.0);
    Point2D c2(100.0, 100.0);
    Point2D r2 = rotatePointAround(p2, 90.0, c2);
    allPassed &= expectPoint("Rotate 90 deg around (100,100)", r2, 100.0, 150.0);

    // 3. Rotation 180 deg around center (100, 100)
    Point2D r3 = rotatePointAround(p2, 180.0, c2);
    allPassed &= expectPoint("Rotate 180 deg around (100,100)", r3, 50.0, 100.0);

    // 4. Scale (2.0, 0.5) around center (100, 100)
    Point2D p4(120.0, 140.0);
    Point2D s4 = scalePointAround(p4, 2.0, 0.5, c2);
    allPassed &= expectPoint("Scale (2, 0.5) around (100,100)", s4, 140.0, 120.0);

    // 5. Reflection across diagonal line y = x
    Point2D p5(100.0, 250.0);
    Point2D rf5 = reflectPointLine(p5, Point2D(0.0, 0.0), Point2D(100.0, 100.0));
    allPassed &= expectPoint("Reflect across y = x", rf5, 250.0, 100.0);

    // 6. Reflection across horizontal line y = 200
    Point2D p6(120.0, 260.0);
    Point2D rf6 = reflectPointLine(p6, Point2D(0.0, 200.0), Point2D(300.0, 200.0));
    allPassed &= expectPoint("Reflect across y = 200", rf6, 120.0, 140.0);

    // 7. Wall transform: rotate 90 deg around wall midpoint
    Wall w(1, Point2D(100.0, 100.0), Point2D(200.0, 100.0));
    Point2D wc = getWallCenter(w);
    transformWall(w, makeRotationAround(90.0, wc));
    allPassed &= expectPoint("Wall.p1 after 90 deg rot", w.p1, 150.0, 50.0);
    allPassed &= expectPoint("Wall.p2 after 90 deg rot", w.p2, 150.0, 150.0);

    // 8. Composite matrix: Translate then Scale around origin
    Matrix3x3 M = multiplyMatrix3x3(makeScale(2.0, 2.0), makeTranslation(10.0, 20.0));
    Point2D comp = applyMatrix(M, Point2D(5.0, 5.0)); // (5+10)*2 = 30, (5+20)*2 = 50
    allPassed &= expectPoint("Composite S(2,2)*T(10,20)", comp, 30.0, 50.0);

    std::printf("======================================================\n");
    std::printf("Result: %s\n", allPassed ? "ALL TESTS PASSED" : "SOME TESTS FAILED");
    return allPassed ? 0 : 1;
}
