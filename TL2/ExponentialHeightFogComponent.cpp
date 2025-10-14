#include "pch.h"
#include "ExponentialHeightFogComponent.h"


void UExponentialHeightFogComponent::Render(URenderer* Renderer, const FMatrix& View, const FMatrix& Projection, FViewport* Viewport)
{

	//상수버퍼 업데이트
	Renderer->UpdateCBuffer(FHeightFogBufferType(
		FogInscatteringColor,
		FogDensity,
		FogHeightFalloff,
		StartDistance,
		FogCutoffDistance,
		FogMaxOpacity,
		this->GetWorldLocation().Z));

	FMatrix ViewProj = View * Projection;
	Renderer->UpdateCBuffer(ViewProjBufferType(View, Projection));
	Renderer->UpdateCBuffer(FViewProjectionInverse(ViewProj.Inverse()));
	
	Renderer->UpdateCBuffer(ViewportBufferType(FVector4(
	Viewport->GetStartX(),
	Viewport->GetStartY(),
	Viewport->GetSizeX(),
	Viewport->GetSizeY())));

	

	//셰이더 설정
	D3D11RHI* RHIDevice = static_cast<D3D11RHI*>(Renderer->GetRHIDevice());
	ID3D11DeviceContext* DeviceContext = RHIDevice->GetDeviceContext();
	
	Renderer->PrepareShader(UResourceManager::GetInstance().Load<UShader>("HeightFogShader.hlsl"));

	
	//텍스처 설정
	

	ID3D11ShaderResourceView* SRVList[]{ RHIDevice->GetDepthSRV(), RHIDevice->GetOffScreenSRV() };

	DeviceContext->PSSetShaderResources(0, 2, SRVList);

	RHIDevice->PSSetDefaultSampler(0);
	
}