////////////////////////////////////////////////////////////////////////////////
// Filename: textclass.h
////////////////////////////////////////////////////////////////////////////////
#ifndef _TEXTCLASS_H_
#define _TEXTCLASS_H_

///////////////////////
// MY CLASS INCLUDES //
///////////////////////
#include "fontclass.h"
#include "fontshaderclass.h"
#include "textureshaderclass.h"
#include "AlignedAllocationPolicy.h"

////////////////////////////////////////////////////////////////////////////////
// Class name: TextClass
////////////////////////////////////////////////////////////////////////////////
class TextClass : public AlignedAllocationPolicy<16>
{
public:
	enum SentenceIndex
	{
		SENTENCE_FPS = 0,
		SENTENCE_CPU,
		SENTENCE_POLYGONS,
		SENTENCE_OBJECTS,
		SENTENCE_SCREEN,
		NUM_SENTENCES
	};

private:
	struct SentenceType
	{
		ID3D11Buffer *vertexBuffer, *indexBuffer;
		int vertexCount, indexCount, maxLength;
		float red, green, blue;
		ID3D11ShaderResourceView* customTexture;
	};

	struct VertexType
	{
		XMFLOAT3 position;
	    XMFLOAT2 texture;
	};

public:
	TextClass();
	TextClass(const TextClass&);
	~TextClass();

	bool Initialize(ID3D11Device*, ID3D11DeviceContext*, HWND, int, int, XMMATRIX);
	void Shutdown();
	bool Render(ID3D11DeviceContext*, XMMATRIX, XMMATRIX);

	bool SetFps(int fps, ID3D11DeviceContext* deviceContext);
	bool SetCpu(float cpu, ID3D11DeviceContext* deviceContext);
	bool SetPolygons(int count, ID3D11DeviceContext* deviceContext);
	bool SetObjects(int count, ID3D11DeviceContext* deviceContext);
	bool SetScreenSize(int width, int height, ID3D11DeviceContext* deviceContext);

	bool UpdateSceneInfo(int fps, float cpu, int polygons, int objects, int width, int height, ID3D11DeviceContext* deviceContext);

private:
	bool InitializeSentence(SentenceType**, int, ID3D11Device*);
	bool UpdateSentence(SentenceType*, const char*, int, int, float, float, float, ID3D11DeviceContext*);
	void ReleaseSentence(SentenceType**);
	bool RenderSentence(ID3D11DeviceContext*, SentenceType*, XMMATRIX, XMMATRIX);

private:
	FontClass* m_Font;
	FontShaderClass* m_FontShader;
	int m_screenWidth, m_screenHeight;
	XMMATRIX m_baseViewMatrix;

	SentenceType* m_sentences[NUM_SENTENCES];
	SentenceType* m_shadowSentences[NUM_SENTENCES];

	ID3D11DepthStencilState* m_depthDisabledStencilState;
	ID3D11BlendState* m_alphaEnableBlendingState;
	ID3D11RasterizerState* m_rasterState;

	TextureShaderClass* m_textureShader;
	ID3D11Texture2D* m_sceneInfoTexture;
	ID3D11ShaderResourceView* m_sceneInfoSRV;
	ID3D11Buffer* m_sceneInfoVertexBuffer;
	ID3D11Buffer* m_sceneInfoIndexBuffer;

	int m_cachedFps;
	float m_cachedCpu;
	int m_cachedPolygons;
	int m_cachedObjects;
	int m_cachedWidth;
	int m_cachedHeight;

	void CreateSceneInfoBoxTexture(ID3D11DeviceContext* deviceContext);
	void UpdateSceneInfoQuad(ID3D11DeviceContext* deviceContext);
};

#endif
