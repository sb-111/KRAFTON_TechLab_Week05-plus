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
				UStaticMesh* Mesh = MeshComp->GetStaticMesh();
				if (Mesh)
				{
					Renderer->UpdateConstantBuffer(MeshComp->GetWorldMatrix(), View, Proj);
					//Renderer->DrawIndexedPrimitiveComponent(MeshComp->GetStaticMesh(), D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST, MeshComp->GetMaterailSlots());

                    // 디버그: StaticMesh 렌더링 통계

                    UINT stride = 0;
                    switch (Mesh->GetVertexType())
                    {
                    case EVertexLayoutType::PositionColor:
                        stride = sizeof(FVertexSimple);
                        break;
                    case EVertexLayoutType::PositionColorTexturNormal:
                        stride = sizeof(FVertexDynamic);
                        break;
                    case EVertexLayoutType::PositionBillBoard:
                        stride = sizeof(FBillboardVertexInfo_GPU);
                        break;
                    default:
                        // Handle unknown or unsupported vertex types
                        assert(false && "Unknown vertex type!");
                        return; // or log an error
                    }
                    UINT offset = 0;

                    ID3D11Buffer* VertexBuffer = Mesh->GetVertexBuffer();
                    ID3D11Buffer* IndexBuffer = Mesh->GetIndexBuffer();
                    uint32 VertexCount = Mesh->GetVertexCount();
                    uint32 IndexCount = Mesh->GetIndexCount();

					ctx->IASetVertexBuffers(0, 1, &VertexBuffer, &stride, &offset);
					ctx->IASetIndexBuffer(IndexBuffer, DXGI_FORMAT_R32_UINT, 0);
					ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);


					const TArray<FGroupInfo>& MeshGroupInfos = Mesh->GetMeshGroupInfo();
					if (MeshGroupInfos.Num() == 0)
					{
						ctx->DrawIndexed(IndexCount, 0, 0);
					}
					else 
					{
						const uint32 NumMeshGroupInfos = static_cast<uint32>(MeshGroupInfos.size());
						for (uint32 i = 0; i < NumMeshGroupInfos; ++i)
						{
							ctx->DrawIndexed(MeshGroupInfos[i].IndexCount, MeshGroupInfos[i].StartIndex, 0);
						}

					}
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
