#pragma once
#include "Info.h"
class UExponentialHeightFogComponent;

//AExponentialHeightFog는 경계가 없이 전역적으로 적용되는 효과라서 APostProcessVolume을 상속받지 않음
class AExponentialHeightFog : public AInfo
{
public:

	DECLARE_CLASS(AExponentialHeightFog, AInfo);


	AExponentialHeightFog();

private:
	UExponentialHeightFogComponent* HeightFogComponent = nullptr;
	UBillboardComponent* SpriteComponent = nullptr;

};

