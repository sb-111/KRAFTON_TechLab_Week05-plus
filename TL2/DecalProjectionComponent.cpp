// DecalProjectionComponent.cpp - Volume Decal (프로젝션 데칼)
#include "pch.h"
#include "DecalProjectionComponent.h"
#include "Renderer.h"
#include "ResourceManager.h"
#include "World.h"
#include "Actor.h"
#include "StaticMeshComponent.h"
#include "BoundingBox.h"

IMPLEMENT_CLASS(UDecalProjectionComponent)

UDecalProjectionComponent::UDecalProjectionComponent()
{
    // 프로젝션 데칼용 큐브 메쉬 로드 (디버깅/시각화용)
    DecalProjectionMesh = UResourceManager::GetInstance().Load<UStaticMesh>("Data/Cube.obj");

    // 프로젝션 데칼 셰이더 설정
    SetMaterial("DecalProjectionShader.hlsl");
    if (Material)
    {
        // 기본 데칼 텍스처 로드
        Material->Load("Editor/Decal/SpotLight_64x.dds", UResourceManager::GetInstance().GetDevice());
    }
}

UDecalProjectionComponent::~UDecalProjectionComponent()
{
}

void UDecalProjectionComponent::Render(URenderer* Renderer, const FMatrix& View, const FMatrix& Proj, FViewport* Viewport)
{
    if (!Material)
        return;

    // 월드 가져오기
    UWorld* World = GetOwner() ? GetOwner()->GetWorld() : nullptr;
    if (!World)
        return;

    // =========================
    // 데칼 변환 행렬 계산
    // =========================
    // 데칼 크기를 스케일로 적용하여 월드 행렬 생성
    FMatrix ScaleMatrix = FMatrix::CreateScale(DecalProjectionSize);
    FMatrix DecalWorldMatrix = ScaleMatrix * GetWorldMatrix();
    FMatrix InvDecalWorldMatrix = DecalWorldMatrix.InverseAffine();  // 데칼 로컬 공간으로 변환

    // =========================
    // 렌더 스테이트 설정
    // =========================
    Renderer->PrepareShader(Material->GetShader());
    Renderer->OMSetBlendState(true);  // 알파 블렌딩 활성화
    Renderer->OMSetDepthStencilState(EComparisonFunc::LessEqual);  // 깊이 테스트 활성화
    Renderer->RSSetNoCullState();  // 양면 렌더링

    ID3D11DeviceContext* ctx = Renderer->GetRHIDevice()->GetDeviceContext();

    // =========================
    // 텍스처 바인딩
    // =========================
    if (Material->GetTexture())
    {
        ID3D11ShaderResourceView* texSRV = Material->GetTexture()->GetShaderResourceView();
        ctx->PSSetShaderResources(0, 1, &texSRV);
    }
    Renderer->GetRHIDevice()->PSSetDefaultSampler(0);

    // =========================
    // 씬의 액터들을 순회하며 데칼 볼륨과 교차하는 지오메트리 렌더링
    // =========================
    const TArray<AActor*>& Actors = World->GetActors();

    for (AActor* Actor : Actors)
    {
        if (!Actor || Actor == GetOwner())  // 자기 자신은 제외
            continue;

        // 데칼 볼륨과 교차하는지 체크
        if (!IsActorIntersectingDecalVolume(Actor))
            continue;

        // 액터의 StaticMeshComponent들을 찾아서 렌더링
        TArray<UStaticMeshComponent*> MeshComponents;
        Actor->GetComponents<UStaticMeshComponent>(MeshComponents);

        for (UStaticMeshComponent* MeshComp : MeshComponents)
        {
            if (!MeshComp || !MeshComp->GetStaticMesh())
                continue;

            UStaticMesh* Mesh = MeshComp->GetStaticMesh();

            // 상수 버퍼 업데이트
            FMatrix MeshWorldMatrix = MeshComp->GetWorldMatrix();
            Renderer->UpdateConstantBuffer(MeshWorldMatrix, View, Proj);

            // 데칼 변환 행렬 전달 (InvWorldBuffer 사용)
            // 메쉬 월드 공간 -> 데칼 로컬 공간 변환 행렬
            FMatrix MeshToDecalLocal = MeshWorldMatrix * InvDecalWorldMatrix;
            Renderer->UpdateInvWorldBuffer(MeshToDecalLocal, FMatrix::Identity);

            // 메쉬 렌더링
            UINT stride = sizeof(FVertexDynamic);
            UINT offset = 0;
            ID3D11Buffer* vb = Mesh->GetVertexBuffer();
            ID3D11Buffer* ib = Mesh->GetIndexBuffer();

            ctx->IASetVertexBuffers(0, 1, &vb, &stride, &offset);
            ctx->IASetIndexBuffer(ib, DXGI_FORMAT_R32_UINT, 0);
            ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

            ctx->DrawIndexed(Mesh->GetIndexCount(), 0, 0);
        }
    }

    // =========================
    // 리소스 정리 및 상태 복원
    // =========================
    ID3D11ShaderResourceView* nullSRV = nullptr;
    ctx->PSSetShaderResources(0, 1, &nullSRV);

    Renderer->OMSetBlendState(false);
    Renderer->RSSetDefaultState();
    Renderer->OMSetDepthStencilState(EComparisonFunc::LessEqual);
}

void UDecalProjectionComponent::SetDecalTexture(const FString& TexturePath)
{
    if (!Material)
        return;

    // 데칼 텍스처 로드
    Material->Load(TexturePath, UResourceManager::GetInstance().GetDevice());
}

bool UDecalProjectionComponent::IsActorIntersectingDecalVolume(AActor* Actor)
{
    if (!Actor)
        return false;

    // 액터의 바운딩 박스 가져오기
    FBoundingBox ActorBounds = Actor->GetBoundingBox();
    if (!ActorBounds.IsValid())
        return false;

    // 데칼 OBB (Oriented Bounding Box) 계산
    FMatrix ScaleMatrix = FMatrix::CreateScale(DecalProjectionSize);
    FMatrix DecalWorldMatrix = ScaleMatrix * GetWorldMatrix();

    // 데칼 로컬 공간의 AABB (-1, -1, -1) ~ (1, 1, 1)
    FVector DecalMin(-1.0f, -1.0f, -1.0f);
    FVector DecalMax(1.0f, 1.0f, 1.0f);

    // 액터 바운딩 박스의 8개 코너를 데칼 로컬 공간으로 변환
    FMatrix InvDecalWorldMatrix = DecalWorldMatrix.InverseAffine();
    FVector ActorCorners[8];
    ActorBounds.GetCorners(ActorCorners);

    // 하나라도 데칼 볼륨 안에 있으면 교차
    for (int i = 0; i < 8; ++i)
    {
        FVector LocalPos = InvDecalWorldMatrix.TransformPosition(ActorCorners[i]);

        if (LocalPos.x >= DecalMin.x && LocalPos.x <= DecalMax.x &&
            LocalPos.y >= DecalMin.y && LocalPos.y <= DecalMax.y &&
            LocalPos.z >= DecalMin.z && LocalPos.z <= DecalMax.z)
        {
            return true;
        }
    }

    // 더 정확한 충돌 검사가 필요하면 SAT(Separating Axis Theorem) 사용
    // 현재는 간단한 코너 검사만 수행

    return false;
}

UObject* UDecalProjectionComponent::Duplicate()
{
    // 프로젝션 데칼 컴포넌트 복제
    UDecalProjectionComponent* DuplicatedComponent = Cast<UDecalProjectionComponent>(NewObject(GetClass()));
    if (DuplicatedComponent)
    {
        // 데칼 크기 복사
        DuplicatedComponent->DecalProjectionSize = DecalProjectionSize;
    }
    return DuplicatedComponent;
}

void UDecalProjectionComponent::DuplicateSubObjects()
{
    UPrimitiveComponent::DuplicateSubObjects();
    // 큐브 메쉬는 공유 리소스이므로 복사하지 않음
}
