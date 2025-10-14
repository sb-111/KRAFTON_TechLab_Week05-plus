#include "pch.h"
#include "ExponentialHeightFogComponent.h"
#include "MeshLoader.h"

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

	
	UStaticMesh* CubeMesh = UResourceManager::GetInstance().Get<UStaticMesh>("Quad");
	//셰이더 설정
	Renderer->PrepareShader(UResourceManager::GetInstance().Load<UShader>("HeightFogShader.hlsl"));

	D3D11RHI* RHIDevice = static_cast<D3D11RHI*>(Renderer->GetRHIDevice());
	ID3D11DeviceContext* DeviceContext = RHIDevice->GetDeviceContext();
	UINT Stride = sizeof(FVector4);
	UINT Offset = 0;
	ID3D11Buffer* VertexBuffer = CubeMesh->GetVertexBuffer();
	ID3D11Buffer* IndexBuffer = CubeMesh->GetIndexBuffer();
	DeviceContext->IASetVertexBuffers(0, 1, &VertexBuffer, &Stride, &Offset);
	DeviceContext->IASetIndexBuffer(IndexBuffer, DXGI_FORMAT_R32_UINT, 0);
	DeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	//텍스처 설정
	ID3D11ShaderResourceView* SRVList[]{ RHIDevice->GetOffScreenSRV(), RHIDevice->GetDepthSRV() };

	DeviceContext->PSSetShaderResources(0, 2, SRVList);

	RHIDevice->PSSetDefaultSampler(0);

	DeviceContext->DrawIndexed(CubeMesh->GetIndexCount(), 0, 0);
	
	SRVList[0] = nullptr; SRVList[1] = nullptr;
	DeviceContext->PSSetShaderResources(0, 2, SRVList);
	RHIDevice->OMSetRenderTargets(true);
}