#ifndef VLCHEAP_SDL_PIPELINE_H
#define VLCHEAP_SDL_PIPELINE_H
#include <memory>

struct SDL_GPUGraphicsPipeline; struct SDL_GPUBuffer; struct SDL_GPUTransferBuffer; struct SDL_GPUDevice; struct SDL_Window; //Avoid an other include in the .h

struct IShader;
struct IRenderDevice;
struct ITexture;
struct IPipeline 
{
	virtual ~IPipeline() = default;
	virtual int CreatePipeline( IShader* pShader, IRenderDevice* pRenderDevice ) = 0;
	virtual void UpdateFrame() = 0;
	virtual ITexture* GetTexture() const = 0;
	virtual void CreateTexture( const int iWidth, const int iHeight ) = 0;
	virtual void UpdateTexture() = 0;
};

class Texture;
class Pipeline : public IPipeline
{
	public :

		Pipeline();
		~Pipeline();
		int CreatePipeline( IShader* _pShader,IRenderDevice* _pRenderDevice ) override;
		void UpdateFrame() override;
		void UpdateTexture() override;
		void CreateTexture( const int iWidth, const int iHeight ) override;
		ITexture* GetTexture() const override;

	private:

		SDL_GPUGraphicsPipeline* graphicsPipeline;
		SDL_GPUBuffer* vertexBuffer;
		SDL_GPUBuffer* indexBuffer;
		SDL_GPUTransferBuffer* transferBuffer;

		SDL_GPUDevice*					m_pDevice;
		SDL_Window*						m_pWindow;

		std::unique_ptr<Texture>		m_pTexture;
};


#endif //VLCHEAP_SDL_PIPELINE_H
