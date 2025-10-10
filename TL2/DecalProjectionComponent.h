// DecalProjectionComponent.h
#pragma once
#include "PrimitiveComponent.h"
#include "StaticMesh.h"

/**
 * UDecalProjectionComponent
 *
 * Volume Decal (프로젝션 데칼) - 깊이 버퍼 없이 구현
 *
 * 동작 원리:
 * 1. 데칼 큐브 볼륨과 교차하는 씬의 지오메트리를 찾음
 * 2. 교차하는 지오메트리를 데칼 셰이더로 별도 패스로 렌더링
 * 3. 버텍스 셰이더에서 각 버텍스를 데칼 로컬 공간으로 변환
 * 4. 픽셀 셰이더에서 직교 투영(Orthographic Projection) UV 계산
 * 5. 데칼 볼륨 범위(-1~+1) 내부의 픽셀만 렌더링
 * 6. 알파 블렌딩으로 씬에 합성
 */
class UDecalProjectionComponent : public UPrimitiveComponent
{
public:
    DECLARE_CLASS(UDecalProjectionComponent, UPrimitiveComponent)

    UDecalProjectionComponent();
    virtual ~UDecalProjectionComponent() override;

    // 프로젝션 데칼 렌더링
    void Render(URenderer* Renderer, const FMatrix& View, const FMatrix& Proj, class FViewport* Viewport);

    // 데칼 프로젝션 볼륨 크기 설정
    void SetDecalSize(const FVector& InSize) { DecalProjectionSize = InSize; }
    FVector GetDecalSize() const { return DecalProjectionSize; }

    // 데칼 텍스처 설정
    void SetDecalTexture(const FString& TexturePath);

    // 오브젝트 복제
    UObject* Duplicate() override;
    void DuplicateSubObjects() override;

    // 데칼 큐브 메쉬 반환 (디버깅/에디터용)
    UStaticMesh* GetDecalBoxMesh() const { return DecalProjectionMesh; }

protected:
    // 프로젝션 볼륨 메쉬 (큐브) - 디버깅/시각화용
    UStaticMesh* DecalProjectionMesh = nullptr;

    // 프로젝션 볼륨 크기
    FVector DecalProjectionSize = FVector(1.0f, 1.0f, 1.0f);

    // 데칼 블렌드 모드 (향후 확장용)
    enum class EDecalBlendMode
    {
        Translucent,    // 반투명 블렌딩
        Stain,          // 곱셈 블렌딩
        Normal,         // 노멀맵
        Emissive        // 발광
    };

    EDecalBlendMode BlendMode = EDecalBlendMode::Translucent;

private:
    // 액터가 데칼 볼륨과 교차하는지 체크 (AABB vs OBB)
    bool IsActorIntersectingDecalVolume(class AActor* Actor);
};
