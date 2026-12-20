#pragma once

#include "SuzzaTypes.h"
#include "D3D12DeviceContext.h"

#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl.h>

namespace suz
{
	class D3D12Pipeline
	{
	public:
		D3D12Pipeline(const D3D12DeviceContext& Context) : m_deviceContext(Context) {}
		~D3D12Pipeline();

		bool Init(const WString& ShaderPath);
		void Destroy();

	private:
		bool CreateRootSignature();
		bool CreatePipelineState(const WString& ShaderPath);

		static bool CompileShader(const WString& Path, const char* EntryPoint, const char* Target, ID3DBlob** OutBlob);

		D3D12DeviceContext m_deviceContext{};

		ComRef<ID3D12RootSignature> m_rootSignature = nullptr;
		ComRef<ID3D12PipelineState> m_pipeline = nullptr;

	public:
		inline ID3D12RootSignature* GetRootSignature() { return m_rootSignature.Get(); }
		inline ID3D12PipelineState* GetPipeline() { return m_pipeline.Get(); }
	};
}