#include "pch.h"
#include "DecalProjectionComponent.h"
#include "BVH.h"
#include "StaticMeshComponent.h"


IMPLEMENT_CLASS(UDecalProjectionComponent)



UDecalProjectionComponent::UDecalProjectionComponent()
{
	DecalBoxMesh = UResourceManager::GetInstance().Load<UStaticMesh>("Data/Cube.obj");

	SetMaterial("DecalProjection.hlsl");
	if (Material)
	{
		Material->Load("Editor/Decal/SpotLight_64x.dds", UResourceManager::GetInstance().GetDevice());
	}
}
UDecalProjectionComponent::~UDecalProjectionComponent()
{

}
void UDecalProjectionComponent::Render(URenderer* Renderer, const FBVH* BVH, const FMatrix& View, const FMatrix& Proj)
{
	if (!DecalBoxMesh || !Material)
	{
		return;
	}
	FMatrix WorldMatrix = GetWorldMatrix();
	FMatrix InvWorldMatrix = WorldMatrix.InverseAffine(); // OK(Affine)

	// ViewProj 및 역행렬 (투영 포함 → 일반 Inverse 필요)
	FMatrix ViewProj = View * Proj;                   // row-major 기준
	FMatrix InvViewProj = ViewProj.Inverse();         // 투영 포함되므로 일반 Inverse 사용

	// 셰이더/블렌드 셋업
	Renderer->PrepareShader(Material->GetShader());
	//Renderer->OMSetBlendState(true);                  // (SrcAlpha, InvSrcAlpha)인지 내부 확인

	FOBB OBB = FOBB(FBound(FVector(-0.5f, -0.5f, -0.5f), FVector(0.5f, 0.5f, 0.5f)), GetWorldTransform());
	TArray<AActor*> CollisionActors;
	BVH->GetCollisionActorsWithOBB(OBB, CollisionActors);

	// 데칼은 깊이 "읽기"만 (LessEqual + DepthWrite Off)
	Renderer->OMSetDepthStencilState(EComparisonFunc::LessEqualReadOnly);
	ID3D11DeviceContext* ctx = Renderer->GetRHIDevice()->GetDeviceContext();
	Renderer->UpdateDecalProjectionBuffer(WorldMatrix.InverseAffine());

	// 텍스처 & 샘플러
	if (Material->GetTexture())
	{
		ID3D11ShaderResourceView* texSRV = Material->GetTexture()->GetShaderResourceView();
		ctx->PSSetShaderResources(0, 1, &texSRV);
	}
	Renderer->GetRHIDevice()->PSSetDefaultSampler(0);
	for (AActor* Actor : CollisionActors)
	{
		if (!Actor)
		{
			continue;
		}
		if (Actor->GetActorHiddenInGame())
		{
			continue;
		}
		for (UActorComponent* Component : Actor->GetComponents()) 
		{
			if (UStaticMeshComponent* MeshComp = Cast<UStaticMeshComponent>(Component))
			{
				if (MeshComp->GetStaticMesh())
				{
					Renderer->UpdateConstantBuffer(MeshComp->GetWorldMatrix(), View, Proj);
					Renderer->DrawIndexedPrimitiveComponent(MeshComp->GetStaticMesh(), D3D10_PRIMITIVE_TOPOLOGY_TRIANGLELIST, MeshComp->GetMaterailSlots());
				}
			}
		}
	}

	char buf[256];
	sprintf_s(buf, "DecalProjection ActorCount %d", CollisionActors.size());
	UE_LOG(buf);
}


void UDecalProjectionComponent::SetDecalTexture(const FString& TexturePath)
{
	if (!Material)
		return;

	Material->Load(TexturePath, UResourceManager::GetInstance().GetDevice());
}

UObject* UDecalProjectionComponent::Duplicate()
{
	UDecalProjectionComponent* DuplicatedComponent = Cast<UDecalProjectionComponent>(NewObject(GetClass()));
	if (DuplicatedComponent)
	{

	}
	return DuplicatedComponent;
}

void UDecalProjectionComponent::DuplicateSubObjects()
{
	UPrimitiveComponent::DuplicateSubObjects();
	// DecalBoxMesh는 공유 리소스이므로 복사하지 않음
}
