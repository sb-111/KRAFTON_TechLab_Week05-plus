#pragma once
#include "ShapeComponent.h"
#include <math.h>

struct FBox;
struct FBound
{
    FVector Min;
    FVector Max;

    FBound() : Min(FVector()), Max(FVector()) {}
    FBound(const FVector& InMin, const FVector& InMax) : Min(InMin), Max(InMax) {}
    /**
     * @brief 다른 FBound를 현재 FBound에 포함시키도록 확장하는 연산자
     * @param Other 포함시킬 다른 FBound
     * @return 확장된 자기 자신에 대한 참조
     */
    FBound& operator+=(const FBound& Other)
    {
        Min.X = std::min(Min.X, Other.Min.X);
        Min.Y = std::min(Min.Y, Other.Min.Y);
        Min.Z = std::min(Min.Z, Other.Min.Z);

        Max.X = std::max(Max.X, Other.Max.X);
        Max.Y = std::max(Max.Y, Other.Max.Y);
        Max.Z = std::max(Max.Z, Other.Max.Z);

        return *this;
    }
    // 센터 반환
    FVector GetCenter() const
    {
        return (Min + Max) * 0.5f;
    }
    // 박스의 절반 크기
    FVector GetExtent() const
    {
        return (Max - Min) * 0.5f;
    }

    // 표면적 계산 (SAH용)
    float GetSurfaceArea() const
    {
        FVector size = Max - Min;
        if (size.X <= 0.0f || size.Y <= 0.0f || size.Z <= 0.0f) return 0.0f;
        return 2.0f * (size.X * size.Y + size.Y * size.Z + size.Z * size.X);
    }
    bool IsInside(const FVector& Point) const
    {
        return (Point.X >= Min.X && Point.X <= Max.X &&
            Point.Y >= Min.Y && Point.Y <= Max.Y &&
            Point.Z >= Min.Z && Point.Z <= Max.Z);
    }
    bool IsIntersect(const FBound& Other) const
    {
        return (Min.X <= Other.Max.X && Max.X >= Other.Min.X &&
            Min.Y <= Other.Max.Y && Max.Y >= Other.Min.Y &&
            Min.Z <= Other.Max.Z && Max.Z >= Other.Min.Z);
    }

    bool RayIntersects(const FVector& Origin, const FVector& Direction, float& Distance) const
    {
        FVector invDir = FVector(1.0f / Direction.X, 1.0f / Direction.Y, 1.0f / Direction.Z);

        FVector t1 = (Min - Origin) * invDir;
        FVector t2 = (Max - Origin) * invDir;

        FVector tMin = t1.ComponentMin(t2);
        FVector tMax = t1.ComponentMax(t2);

        float tNear = std::max({tMin.X, tMin.Y, tMin.Z});
        float tFar = std::min({tMax.X, tMax.Y, tMax.Z});

        if (tNear > tFar || tFar < 0.0f) return false;

        Distance = (tNear < 0.0f) ? 0.0f : tNear;
        return true;
    }
};

struct FOBB
{
    FVector Center;
    FVector Axis[3]; //Forward, Right, Up
    FVector Extents; //half size (x(Forward), y(Right), z(Up))
    
    //Decal Projection TestOBB 생성자
    FOBB(const FBound& LocalAABB, const FTransform& WorldTransform)
    {
        ReCalculator(LocalAABB, WorldTransform);
    }
    void ReCalculator(const FBound& LocalAABB, const FTransform& WorldTransform)
    {
        FVector LocalAABBCenter = LocalAABB.GetCenter();
        FVector LocalAABBExtent = LocalAABB.GetExtent();
        FVector LocalAABBAxis[3] = { FVector(1,0,0),FVector(0,1,0),FVector(0,0,1) };

        FMatrix WorldMatrix = WorldTransform.ToMatrixWithScaleLocalXYZ();
        FVector4 WorldCenter = FVector4(LocalAABBCenter, 1) * WorldMatrix;
        FVector4 WorldExtent = FVector4(LocalAABBExtent, 1) * WorldMatrix;
        FVector4 WorldAxis[3];
        WorldAxis[0] = FVector4(LocalAABBAxis[0], 1) * WorldMatrix;
        WorldAxis[1] = FVector4(LocalAABBAxis[1], 1) * WorldMatrix;
        WorldAxis[2] = FVector4(LocalAABBAxis[2], 1) * WorldMatrix;
        Center = FVector(WorldCenter.X, WorldCenter.Y, WorldCenter.Z);
        Extents = FVector(WorldExtent.X, WorldExtent.Y, WorldExtent.Z);
        Axis[0] = FVector(LocalAABBAxis[0].X, LocalAABBAxis[0].Y, LocalAABBAxis[0].Z);
        Axis[1] = FVector(LocalAABBAxis[1].X, LocalAABBAxis[1].Y, LocalAABBAxis[1].Z);
        Axis[2] = FVector(LocalAABBAxis[2].X, LocalAABBAxis[2].Y, LocalAABBAxis[2].Z);
    }

    FVector GetVertex(uint32 idx) const
    {
        idx = idx % 8;
        FVector Vertex = Center;
        Vertex += (idx & 1) == 0 ? Axis[0] * Extents.X : -Axis[0] * Extents.X;
        Vertex += (idx & (1 << 1)) == 0 ? Axis[1] * Extents.X : -Axis[1] * Extents.X;
        Vertex += (idx & (1 << 2)) == 0 ? Axis[2] * Extents.X : -Axis[2] * Extents.X;
        return Vertex;
    }

    bool IntersectWithAABB(const FBound& AABB) const
    {
        FVector SATAxises[15];
        SATAxises[0] = FVector(1, 0, 0);
        SATAxises[1] = FVector(0, 1, 0);
        SATAxises[2] = FVector(0, 0, 1);
        SATAxises[3] = Axis[0];
        SATAxises[4] = Axis[1];
        SATAxises[5] = Axis[2];

        for (int i = 0; i < 3; i++)
        {
            SATAxises[6 + i * 3] = FVector::Cross(Axis[i], FVector(1, 0, 0));
            SATAxises[6 + i * 3 + 1] = FVector::Cross(Axis[i], FVector(0, 1, 0));
            SATAxises[6 + i * 3 + 2] = FVector::Cross(Axis[i], FVector(0, 0, 1));
        }

        for (FVector& SATAxis : SATAxises)
        {
            FVector Normal = SATAxis.GetNormalized();
            if (Normal == FVector(0, 0, 0))
            {
                continue;
            }

            //AABB Min, Max 구하기
            //한쪽 끝점과 반대쪽 끝점
            FVector AABBOuter1 = FVector(SATAxis.X > 0 ? AABB.Min.X : AABB.Max.X, SATAxis.Y > 0 ? AABB.Min.Y : AABB.Max.Y, SATAxis.Z > 0 ? AABB.Min.Z : AABB.Max.Z);
            FVector AABBOuter2 = FVector(SATAxis.X > 0 ? AABB.Max.X : AABB.Min.X, SATAxis.Y > 0 ? AABB.Max.Y : AABB.Min.Y, SATAxis.Z > 0 ? AABB.Max.Z : AABB.Min.Z);
            float AABBDotValue1 = Normal.Dot(AABBOuter1);
            float AABBDotValue2 = Normal.Dot(AABBOuter2);
            float AABBMin = AABBDotValue1 < AABBDotValue2 ? AABBDotValue1 : AABBDotValue2;
            float AABBMax = AABBDotValue1 < AABBDotValue2 ? AABBDotValue2 : AABBDotValue1;

            //OBB Min, Max 구하기
            float OBBMin = 0, OBBMax = 0;
            FVector OBBVertex = GetVertex(0);
            float OBBVertexDotValue = Normal.Dot(OBBVertex);
            OBBMin = OBBVertexDotValue;
            OBBMax = OBBVertexDotValue;
            for (int i = 1; i < 8; i++)
            {
                OBBVertex = GetVertex(i);
                OBBVertexDotValue = Normal.Dot(OBBVertex);
                if (OBBMin > OBBVertexDotValue)
                {
                    OBBMin = OBBVertexDotValue;
                }
                else if (OBBMax < OBBVertexDotValue)
                {
                    OBBMax = OBBVertexDotValue;
                }
            }

            //A의 최대가 B의 최소보다 작거나, B의 최대가 A의 최소보다 작으면 겹치지 않음
            if (AABBMax < OBBMin || OBBMax < AABBMin)
            {
                //한 축이라도 겹치지 않으면 충돌 x
                return false;
            }
        }
        return true;
    }
};
struct FOrientedBound
{
    FVector Center;
    FVector Extents;
    FMatrix Orientation;

    FOrientedBound() : Center(FVector()), Extents(FVector()), Orientation(FMatrix::Identity()) {}
    FOrientedBound(const FVector& InCenter, const FVector& InExtents, const FMatrix& InOrientation)
        : Center(InCenter), Extents(InExtents), Orientation(InOrientation) {}

    bool RayIntersects(const FVector& Origin, const FVector& Direction, float& Distance) const
    {
        const float Epsilon = 1e-6f;

        FVector RelativeOrigin = Center - Origin;

        FVector AxisX = FVector(Orientation.M[0][0], Orientation.M[1][0], Orientation.M[2][0]);
        FVector AxisY = FVector(Orientation.M[0][1], Orientation.M[1][1], Orientation.M[2][1]);
        FVector AxisZ = FVector(Orientation.M[0][2], Orientation.M[1][2], Orientation.M[2][2]);

        float AxisDotOrigin[3] = {
            AxisX.Dot(RelativeOrigin),
            AxisY.Dot(RelativeOrigin),
            AxisZ.Dot(RelativeOrigin)
        };

        float AxisDotDirection[3] = {
            AxisX.Dot(Direction),
            AxisY.Dot(Direction),
            AxisZ.Dot(Direction)
        };

        float tMin = -FLT_MAX;
        float tMax = FLT_MAX;

        for (int i = 0; i < 3; ++i)
        {
            float extent = (i == 0) ? Extents.X : (i == 1) ? Extents.Y : Extents.Z;

            if (std::abs(AxisDotDirection[i]) <= Epsilon)
            {
                if (std::abs(AxisDotOrigin[i]) > extent)
                    return false;
            }
            else
            {
                float invAxisDotDirection = 1.0f / AxisDotDirection[i];
                float t1 = (AxisDotOrigin[i] - extent) * invAxisDotDirection;
                float t2 = (AxisDotOrigin[i] + extent) * invAxisDotDirection;

                if (t1 > t2) std::swap(t1, t2);

                tMin = std::max(tMin, t1);
                tMax = std::min(tMax, t2);

                if (tMin > tMax) return false;
            }
        }

        if (tMax < 0.0f) return false;

        Distance = tMin >= 0.0f ? tMin : tMax;
        return true;
    }
};

class ULine;
class UAABoundingBoxComponent :
    public UShapeComponent
{
    DECLARE_CLASS(UAABoundingBoxComponent, UShapeComponent)
public:
    UAABoundingBoxComponent();

    // 주어진 로컬 버텍스들로부터 Min/Max 계산
    void SetFromVertices(const TArray<FVector>& Verts);
    void SetFromVertices(const TArray<FNormalVertex>& Verts);
    void SetMinMax(const FBound& Bound);
    void Render(URenderer* Renderer, const FMatrix& View, const FMatrix& Proj) override;
    void TickComponent(float DeltaTime) override;
    // 월드 좌표계에서의 AABB 반환
    FBound GetWorldBoundFromCube();
    FBound GetWorldBoundFromSphere() const;
    const FBound* GetFBound() const;
    // OBB 관련 함수들
    FOrientedBound GetWorldOrientedBound() const;
    bool RayIntersectsOBB(const FVector& Origin, const FVector& Direction, float& Distance) const;

    TArray<FVector4> GetLocalCorners() const;

    void SetPrimitiveType(EPrimitiveType InType) { PrimitiveType = InType; }
    void SetLineColor(FVector4 InLineColor) { LineColor = InLineColor; };

    // Duplicate
    UObject* Duplicate() override;

private:
    void CreateLineData(
        const FVector& Min, const FVector& Max,
        OUT TArray<FVector>& Start,
        OUT TArray<FVector>& End,
        OUT TArray<FVector4>& Color);

    FBound Bound;
    FVector LocalMin;
    FVector LocalMax;
    FVector4 LineColor;
    EPrimitiveType PrimitiveType = EPrimitiveType::Default;

    // AABB 계산 캐싱용
    FMatrix LastWorldMat = FMatrix::Zero();
    FBound WorldBound;
};

