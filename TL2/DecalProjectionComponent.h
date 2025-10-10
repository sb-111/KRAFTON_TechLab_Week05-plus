#pragma once
#include "PrimitiveComponent.h"
#include "StaticMesh.h"

class FBVH;

class UDecalProjectionComponent :public UPrimitiveComponent
{
public:
	DECLARE_CLASS(UDecalProjectionComponent, UPrimitiveComponent)

	UDecalProjectionComponent();
	~UDecalProjectionComponent() override;

	void Render(URenderer* Renderer, const FBVH* BVH, const FMatrix& View, const FMatrix& Proj);

	void SetDecalTexture(const FString& TexturePath);
	UObject* Duplicate() override;
	void DuplicateSubObjects() override;

protected:
	UStaticMesh* DecalBoxMesh = nullptr;
};