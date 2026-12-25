#include "D3D12Pipeline.h"
#include "RenderTypes.h"
#include "Vertex.h"
#include "macros/BuildMacro.h"

#include "debug/SuzzaLog.h"

#include <d3dcompiler.h>

namespace suz
{
	D3D12Pipeline::~D3D12Pipeline()
	{
	}

	bool D3D12Pipeline::Init(const WString& ShaderPath)
	{
		CHECK_BOOL(CreateRootSignature());
		CHECK_BOOL(CreatePipelineState(ShaderPath));

		return true;
	}

	void D3D12Pipeline::Destroy()
	{
		m_pipeline.Reset();
		m_rootSignature.Reset();
	}

	bool D3D12Pipeline::CreateRootSignature()
	{
		static_assert(sizeof(ModelVertexData) == 44, "ModelVertexData 布局与输入布局不匹配!");

		D3D12_ROOT_PARAMETER parameter[3] = {};
		parameter[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
		parameter[0].Constants.ShaderRegister = 0;
		parameter[0].Constants.RegisterSpace = 0;
		parameter[0].Constants.Num32BitValues = static_cast<UINT>(sizeof(ModelConstant) / sizeof(uint32));
		parameter[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

		parameter[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
		parameter[1].Descriptor.ShaderRegister = 1;
		parameter[1].Descriptor.RegisterSpace = 0;
		parameter[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

		D3D12_DESCRIPTOR_RANGE srvRange{};
		srvRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
		srvRange.NumDescriptors = 1;
		srvRange.BaseShaderRegister = 0;
		srvRange.RegisterSpace = 0;
		srvRange.OffsetInDescriptorsFromTableStart = 0;

		parameter[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
		parameter[2].DescriptorTable.NumDescriptorRanges = 1;
		parameter[2].DescriptorTable.pDescriptorRanges = &srvRange;
		parameter[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

		D3D12_STATIC_SAMPLER_DESC sampler{};
		sampler.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
		sampler.AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
		sampler.AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
		sampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
		sampler.MipLODBias = 0.0f;
		sampler.MaxAnisotropy = 1;
		sampler.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
		sampler.BorderColor = D3D12_STATIC_BORDER_COLOR_OPAQUE_BLACK;
		sampler.MinLOD = 0.0f;
		sampler.MaxLOD = D3D12_FLOAT32_MAX;
		sampler.ShaderRegister = 0;
		sampler.RegisterSpace = 0;
		sampler.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

		D3D12_ROOT_SIGNATURE_DESC desc{};
		desc.NumParameters = 3;
		desc.pParameters = parameter;
		desc.NumStaticSamplers = 1;
		desc.pStaticSamplers = &sampler;
		desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

		ID3DBlob* signatureBlob = nullptr;
		ID3DBlob* errorBlob = nullptr;
		HRESULT result = D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &signatureBlob, &errorBlob);
		if (result < 0)
		{
			if (errorBlob)
			{
				SUZZA_LOG_ERROR("序列化根签名失败: ", static_cast<const char*>(errorBlob->GetBufferPointer()));
				errorBlob->Release();
			}
			else
			{
				SUZZA_LOG_ERROR("序列化根签名失败!");
			}

			return false;
		}

		if (errorBlob)
			errorBlob->Release();

		result = m_deviceContext.device->CreateRootSignature(
			0,
			signatureBlob->GetBufferPointer(),
			signatureBlob->GetBufferSize(),
			IID_PPV_ARGS(&m_rootSignature)
		);
		signatureBlob->Release();

		if (result < 0)
		{
			SUZZA_LOG_ERROR("创建根签名失败!");
			return false;
		}

		return true;
	}

	bool D3D12Pipeline::CreatePipelineState(const WString& ShaderPath)
	{
		ID3DBlob* vertexShaderBlob = nullptr;
		ID3DBlob* fragmentShaderBlob = nullptr;
		CHECK_BOOL(CompileShader(ShaderPath, "VSMain", "vs_5_0", &vertexShaderBlob));
		if (!CompileShader(ShaderPath, "PSMain", "ps_5_0", &fragmentShaderBlob))
		{
			vertexShaderBlob->Release();
			return false;
		}

		D3D12_GRAPHICS_PIPELINE_STATE_DESC desc{};
		desc.pRootSignature = m_rootSignature.Get();
		desc.VS.pShaderBytecode = vertexShaderBlob->GetBufferPointer();
		desc.VS.BytecodeLength = vertexShaderBlob->GetBufferSize();
		desc.PS.pShaderBytecode = fragmentShaderBlob->GetBufferPointer();
		desc.PS.BytecodeLength = fragmentShaderBlob->GetBufferSize();

		/* -------------------------- 混合状态(BlendState) -------------------------- */
		desc.BlendState.AlphaToCoverageEnable = FALSE;						// 关闭AlphaToCoverage (抗锯齿常用)
		desc.BlendState.IndependentBlendEnable = FALSE;						// 关闭多渲染目标独立混合, 所有RT使用同一套混合设置

		desc.BlendState.RenderTarget[0].BlendEnable = FALSE;				// 关闭混合 直接覆盖颜色
		desc.BlendState.RenderTarget[0].LogicOpEnable = FALSE;				// 关闭逻辑运算
		desc.BlendState.RenderTarget[0].SrcBlend = D3D12_BLEND_ONE;			// 混合原因子 (关闭混合时不生效)
		desc.BlendState.RenderTarget[0].DestBlend = D3D12_BLEND_ZERO;
		desc.BlendState.RenderTarget[0].BlendOp = D3D12_BLEND_OP_ADD;

		desc.BlendState.RenderTarget[0].SrcBlendAlpha = D3D12_BLEND_ONE;
		desc.BlendState.RenderTarget[0].DestBlendAlpha = D3D12_BLEND_ZERO;
		desc.BlendState.RenderTarget[0].BlendOpAlpha = D3D12_BLEND_OP_ADD;

		desc.BlendState.RenderTarget[0].LogicOp = D3D12_LOGIC_OP_NOOP;
		desc.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;	// 颜色通道全部允许写入

		/* -------------------------- Sample Mask 采样掩码 -------------------------- */
		desc.SampleMask = UINT_MAX;

		/* -------------------------- 光栅化状态 -------------------------- */
		desc.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;				// 填充模式(实心或线框)
		desc.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;				// 关闭面剔除
		desc.RasterizerState.FrontCounterClockwise = FALSE;					// 约定顺时针为正面
		desc.RasterizerState.DepthBias = D3D12_DEFAULT_DEPTH_BIAS;			// 深度偏移默认值
		desc.RasterizerState.DepthBiasClamp = D3D12_DEFAULT_DEPTH_BIAS_CLAMP;// 深度偏移上限
		desc.RasterizerState.SlopeScaledDepthBias = D3D12_DEFAULT_SLOPE_SCALED_DEPTH_BIAS;
		desc.RasterizerState.DepthClipEnable = TRUE;						// 开启深度裁剪, 超出远近裁剪面的顶点被裁掉
		desc.RasterizerState.MultisampleEnable = FALSE;						// 关闭多重采样
		desc.RasterizerState.AntialiasedLineEnable = FALSE;					// 关闭线条抗锯齿
		desc.RasterizerState.ForcedSampleCount = 0;							// 不强制采样数量
		desc.RasterizerState.ConservativeRaster = D3D12_CONSERVATIVE_RASTERIZATION_MODE_OFF;//关闭保守光栅化

		/* -------------------------- 深度模板状态 -------------------------- */
		desc.DepthStencilState.DepthEnable = TRUE;									// 开启深度测试
		desc.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;			// 开启深度写入
		desc.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_LESS;				// 深度比较函数(关闭深度测试时无效)
		desc.DepthStencilState.StencilEnable = FALSE;								// 关闭模板测试
		desc.DepthStencilState.StencilReadMask = D3D12_DEFAULT_STENCIL_READ_MASK;
		desc.DepthStencilState.StencilWriteMask = D3D12_DEFAULT_STENCIL_WRITE_MASK;

		static const Vector<D3D12_INPUT_ELEMENT_DESC> inputLayout =
		{ {
			{
				"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,
				D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0
			},
			{
				"COLOR",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,
				D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0
			},
			{
				"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,24,
				D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0
			},
			{
				"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,36,
				D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0
			}
		} };

		/* -------------------------- 输入布局, 图元, 渲染目标 -------------------------- */
		desc.InputLayout = { inputLayout.data(),static_cast<UINT>(inputLayout.size()) };// 输入顶点布局
		desc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;		// 图元拓扑类型为三角形
		desc.NumRenderTargets = 1;													// 渲染目标数量 1个
		desc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;							// RT格式 无归一化
		desc.DSVFormat = DXGI_FORMAT_D32_FLOAT;										// 深度模板视图D32格式
		desc.SampleDesc.Count = 1;													// 采样数量 1个
		desc.SampleDesc.Quality = 0;												// 采样质量等级
		desc.Flags = D3D12_PIPELINE_STATE_FLAG_NONE;								// 无特殊标记

		HRESULT result = m_deviceContext.device->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&m_pipeline));

		vertexShaderBlob->Release();
		fragmentShaderBlob->Release();

		if (result < 0)
		{
			SUZZA_LOG_ERROR("创建 D3D12 图形管线失败!");
			return false;
		}

		return true;
	}

	bool D3D12Pipeline::CompileShader(const WString& Path, const char* EntryPoint, const char* Target, ID3DBlob** OutBlob)
	{
		ID3DBlob* errorBlob = nullptr;
		UINT flags = D3DCOMPILE_ENABLE_STRICTNESS;						// 严格编译
#ifdef SUZZA_DEBUG
		flags |= D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;		// 调式模式和最佳优化
#endif
		HRESULT result = D3DCompileFromFile(Path.c_str(), nullptr, nullptr, EntryPoint, Target, flags, 0, OutBlob, &errorBlob);
		if (result < 0)
		{
			if (errorBlob)
			{
				SUZZA_LOG_ERROR("编译 D3D12 着色器失败: ", static_cast<const char*>(errorBlob->GetBufferPointer()));
				errorBlob->Release();
			}
			else
			{
				SUZZA_LOG_ERROR("编译 D3D12 着色器失败!");
			}

			return false;
		}

		if (errorBlob)
			errorBlob->Release();
		return true;
	}
}