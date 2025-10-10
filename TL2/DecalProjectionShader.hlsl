//======================================================
// DecalProjectionShader.hlsl - Volume Decal Shader
// 깊이 버퍼 없이 직교 투영(Orthographic Projection) 데칼 구현
//======================================================

cbuffer ModelBuffer : register(b0)
{
    row_major float4x4 WorldMatrix;  // 메쉬의 월드 행렬
}

cbuffer ViewProjBuffer : register(b1)
{
    row_major float4x4 ViewMatrix;
    row_major float4x4 ProjectionMatrix;
}

cbuffer InvWorldBuffer : register(b4)
{
    row_major float4x4 MeshToDecalLocal;  // 메쉬 월드 공간 -> 데칼 로컬 공간
    row_major float4x4 Unused;
}

//------------------------------------------------------
// Resources
//------------------------------------------------------
Texture2D g_DecalTexture : register(t0);
SamplerState g_Sample : register(s0);

//------------------------------------------------------
// Vertex Shader - Volume Decal
//------------------------------------------------------
struct VS_INPUT
{
    float3 position : POSITION;
    float3 normal : NORMAL0;
    float4 color : COLOR;
    float2 texCoord : TEXCOORD0;
};

struct PS_INPUT
{
    float4 position : SV_POSITION;      // 클립 공간 좌표
    float3 decalLocalPos : TEXCOORD0;   // 데칼 로컬 공간 좌표
    float3 worldNormal : TEXCOORD1;     // 월드 공간 노멀 (선택적)
};

PS_INPUT mainVS(VS_INPUT input)
{
    PS_INPUT output;

    // 1️⃣ 버텍스를 월드 공간으로 변환
    float4 worldPos = mul(float4(input.position, 1.0f), WorldMatrix);

    // 2️⃣ 뷰-프로젝션 변환 (렌더링용)
    float4x4 ViewProj = mul(ViewMatrix, ProjectionMatrix);
    output.position = mul(worldPos, ViewProj);

    // 3️⃣ 버텍스를 데칼 로컬 공간으로 변환
    // MeshToDecalLocal = MeshWorldMatrix * InvDecalWorldMatrix
    float4 decalLocalPos = mul(worldPos, MeshToDecalLocal);
    output.decalLocalPos = decalLocalPos.xyz;

    // 4️⃣ 노멀 변환 (선택적, 향후 노멀 기반 페이드 아웃에 사용 가능)
    output.worldNormal = mul(input.normal, (float3x3)WorldMatrix);

    return output;
}

//------------------------------------------------------
// Pixel Shader - Orthographic Projection Decal
//------------------------------------------------------
float4 mainPS(PS_INPUT input) : SV_TARGET
{
    // 1️⃣ 데칼 볼륨 범위 체크 (-1 ~ +1)
    // 범위 밖이면 픽셀 버림
    if (abs(input.decalLocalPos.x) > 1.0f ||
        abs(input.decalLocalPos.y) > 1.0f ||
        abs(input.decalLocalPos.z) > 1.0f)
    {
        discard;
    }

    // 2️⃣ 직교 투영 UV 계산
    // XY 평면에 Z축 방향으로 평행 투영
    // 데칼 로컬 좌표 [-1, 1] -> 텍스처 UV [0, 1]
    float2 decalUV;
    decalUV.x = input.decalLocalPos.x * 0.5f + 0.5f;
    decalUV.y = -(input.decalLocalPos.y * 0.5f - 0.5f);  // Y축 반전

    // 3️⃣ 데칼 텍스처 샘플링
    float4 decalColor = g_DecalTexture.Sample(g_Sample, decalUV);

    // 4️⃣ 알파 컷아웃 (완전 투명한 픽셀 버림)
    if (decalColor.a < 0.01f)
        discard;

    // 5️⃣ Z축 방향 페이드 (선택적)
    // 데칼 박스의 앞/뒤 경계에서 부드럽게 페이드 아웃
    float zFade = 1.0f - abs(input.decalLocalPos.z);
    zFade = saturate(zFade * 2.0f);  // 0.5 지점부터 페이드 시작
    decalColor.a *= zFade;

    // 6️⃣ 최종 색상 출력 (알파 블렌딩)
    return decalColor;
}
