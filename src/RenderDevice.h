#pragma once

#include <memory>
#include "Shader.h"

struct SDL_Window;
struct SDL_GPUDevice;

struct IRenderDevice;
struct PipelineDesc
{
	IRenderDevice* m_pRenderDevice;
	IShader* m_pShader;
};

struct IRenderDevice
{
	virtual ~IRenderDevice() = default;
	virtual int InitWindow() = 0;
	virtual std::unique_ptr<IShader>   CreateShaders() = 0;
};

class RenderDevice : public IRenderDevice
{
	public:
		RenderDevice();
		~RenderDevice();

		int InitWindow();

		std::unique_ptr<IShader> CreateShaders() override;

		[[nodiscard]] SDL_Window*		GetWindow() const { return m_pWindow; }
		[[nodiscard]] SDL_GPUDevice*	GetGPUDevice() const { return m_pDevice; }
	private:

		int CreateGPUDevice();
		int ClaimWindowForGPUDevice();

		struct WindowDeleter {
			void operator()( SDL_Window* _window ) const noexcept;
		};
		struct DeviceDeleter {
			void operator()( SDL_GPUDevice* _device ) const noexcept;
		};

		SDL_Window*		m_pWindow;
		SDL_GPUDevice*	m_pDevice;
		Shader*			m_pShaderManager = nullptr;
};