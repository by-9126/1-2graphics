#ifndef FLOORPLAN2D_ALGO_TRANSFORM_H
#define FLOORPLAN2D_ALGO_TRANSFORM_H

#include "types.h"
#include <vector>

namespace fp2d {

// 3x3 Homogeneous Transformation Matrix (column-vector convention: p' = M * p)
struct Matrix3x3 {
    double m[3][3];

    Matrix3x3();
};

// ============================================================================
// Core 3x3 Matrix Operations
// ============================================================================
Matrix3x3 makeIdentity();
Matrix3x3 multiplyMatrix3x3(const Matrix3x3& A, const Matrix3x3& B);
Point2D   applyMatrix(const Matrix3x3& M, const Point2D& p);

// Basic Transformation Matrices
Matrix3x3 makeTranslation(double tx, double ty);
Matrix3x3 makeRotation(double angleDeg);
Matrix3x3 makeScale(double sx, double sy);

// Composite Transformation Matrices
Matrix3x3 makeRotationAround(double angleDeg, const Point2D& center);
Matrix3x3 makeScaleAround(double sx, double sy, const Point2D& center);
Matrix3x3 makeReflectionX();
Matrix3x3 makeReflectionY();
Matrix3x3 makeReflectionLine(const Point2D& lineP1, const Point2D& lineP2);

// ============================================================================
// Direct Point Transformation Helpers
// ============================================================================
Point2D translatePoint(const Point2D& p, double tx, double ty);
Point2D rotatePointAround(const Point2D& p, double angleDeg, const Point2D& center);
Point2D scalePointAround(const Point2D& p, double sx, double sy, const Point2D& center);
Point2D reflectPointLine(const Point2D& p, const Point2D& lineP1, const Point2D& lineP2);

// ============================================================================
// Floor Plan Entity Transformations
// ============================================================================
Point2D getWallCenter(const Wall& wall);
void transformWall(Wall& wall, const Matrix3x3& M);

void transformDoor(Door& door, const Matrix3x3& M, bool flipSwing = false);

void transformWindow(WindowOpening& win, const Matrix3x3& M);

void transformFurniture(Furniture& furn, const Matrix3x3& M,
                        double deltaAngleDeg = 0.0, double scaleX = 1.0, double scaleY = 1.0);

void transformRoom(std::vector<Wall>& walls, const std::vector<size_t>& wallIndices,
                   const Matrix3x3& M);

} // namespace fp2d

#endif // FLOORPLAN2D_ALGO_TRANSFORM_H
