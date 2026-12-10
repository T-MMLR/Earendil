#include "D3D12GraphicsLogicalDevice.h"

#include <common/Asserts.h> // ASSERT_N_EQUAL, ASSERT_EQUAL, UNREACHEABLE
#include <common/Logger.h> // LOG_ERROR_BREAK, LOG_WARN, LOG_ERROR, LOG_INFO
#include <common/Utils_Windows.h> // GetLastErrorCodeString
#include <graphics/ResourceFormat.h> // ResourceFormat
#include <graphics/Multisample.h> // MultisampleDesc
#include <graphics/resources/ResourceManager.h> // ResourceTypeRegistry

#include "D3D12Utils.h" // GetCommandListTypeByDomainRestriction
#include "DXGI/DXGIGraphicsDevice.h" // DXGIGraphicsDevice
#include "DXGI/DXGIConstants.h" // Earendil::D3D12GAL::DXGIConstants namespace
#include "Commands/D3D12CommandBufferAllocator.h" // D3D12CommandBufferAllocator
#include "Commands/D3D12CommandList.h" // D3D12DirectCommandList, D3D12BundledCommandList

#include <cstdlib> // std::malloc, std::free
#include <d3d12sdklayers.h> // ID3D12InfoQueue, D3D12_MESSAGE, D3D12_MESSAGE_SEVERITY

using namespace Microsoft::WRL;
using namespace Earendil::D3D12GAL;
using namespace Earendil::Graphics;

D3D12GraphicsLogicalDevice::D3D12GraphicsLogicalDevice(::ComPtr<ID3D12Device> D3D12Device, DXGIGraphicsDevice& GraphicsDevice) : D3D12Device{ D3D12Device }, GraphicsDevice{ GraphicsDevice }, ResourcesRegisterRAII{ *this }
{
	ASSERT_N_EQUAL(D3D12Device, nullptr);

	// Callback for displaying (and consuming) messages
	// See : https://microsoft.github.io/DirectX-Specs/d3d/MessageCallback.html
	// See : https://devblogs.microsoft.com/directx/d3d12-debug-layer-message-callback/
#if defined(EARENDIL_DEBUG)
	::ComPtr<ID3D12InfoQueue1> info_queue1{ nullptr };
	if (SUCCEEDED(D3D12Device->QueryInterface(IID_PPV_ARGS(info_queue1.GetAddressOf()))))
	{
		ASSERT_EQUAL(DebugMessageCallbackCookie, 0);
		if (FAILED(info_queue1->RegisterMessageCallback(HandleD3D12Message, D3D12_MESSAGE_CALLBACK_FLAG_NONE, /* user provided context */nullptr, &DebugMessageCallbackCookie)))
		{
			LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "ID3D12InfoQueue1::RegisterMessageCallback failed : '{}'.", Earendil::Windows::GetLastErrorCodeString());
		}
	}
#endif

	this->CopyQueue = std::make_unique<D3D12Queue>(::D3D12_COMMAND_LIST_TYPE_COPY, *this);
	this->ComputeQueue = std::make_unique<D3D12Queue>(::D3D12_COMMAND_LIST_TYPE_COMPUTE, *this);
	this->DirectQueue = std::make_unique<D3D12Queue>(::D3D12_COMMAND_LIST_TYPE_DIRECT, *this);

	ResourcesRegisterRAII.RegisterD3D12ResourceTypes();
}

D3D12GraphicsLogicalDevice::~D3D12GraphicsLogicalDevice()
{
	ASSERT_N_EQUAL(D3D12Device, nullptr);
	LOG_INFO(DXGIConstants::DXGI_LOGGER, "D3D12GraphicsLogicalDevice is releasing all its data.");

	// Called before member variable destructors, so that all resources are freed before the ResourcesRegisterRAII member is destroyed, which will destroy the memory allocator
	GetResourceManager().ReleaseAllResources();

#if defined(EARENDIL_DEBUG)
	if (DebugMessageCallbackCookie)
	{
		// Only available Windows 10 Release Preview build 20236
		::ComPtr<ID3D12InfoQueue1> info_queue1{ nullptr };
		if (SUCCEEDED(D3D12Device->QueryInterface(IID_PPV_ARGS(info_queue1.GetAddressOf()))))
		{
			info_queue1->UnregisterMessageCallback(DebugMessageCallbackCookie);
		}
	}
#endif

	LogDebugStoredMessages();
}

IGraphicsDevice& D3D12GraphicsLogicalDevice::GetUnderlyingGraphicsDevice() const
{
	return GraphicsDevice;
}

std::unique_ptr<ICommandList> D3D12GraphicsLogicalDevice::CreateCommandList(CommandListType Type, std::underlying_type_t<ExecutionDomain> OptionalDomainRestriction/* = std::to_underlying(ExecutionDomain::ALL) */)
{
	ASSERT_N_EQUAL(D3D12Device, nullptr);

	switch (Type)
	{
	case CommandListType::DIRECT:
	{
		return nullptr; //  std::make_unique<D3D12DirectCommandList>(*D3D12Device.Get(), , false, true, 0);
	}
	case CommandListType::BUNDLE:
		return nullptr;
	default:
		UNREACHEABLE();
		return nullptr;
	}
	return std::unique_ptr<ICommandList>();
}

Earendil::EmptyResult<std::string> D3D12GraphicsLogicalDevice::SubmitCommandList(IDirectCommandList& CommandList, CommandListExecutionHint Hint, CommandSubmissionSync Sync)
{
	if (CommandList.HasExecutionDomainRestrictions())
	{
		if (Hint == CommandListExecutionHint::PREFER_ASYNC_COMPUTE_ENGINE)
		{
			ASSERT_EQUAL((CommandList.GetRecordedExecutionDomains() & ~GetImpliedExecutionDomains(std::to_underlying(ExecutionDomain::COMPUTE))), 0);
		}
		else if (Hint == CommandListExecutionHint::PREFER_DEDICATED_TRANSFER_ENGINE)
		{
			ASSERT_EQUAL((CommandList.GetRecordedExecutionDomains() & ~GetImpliedExecutionDomains(std::to_underlying(ExecutionDomain::TRANSFER))), 0);
		}
	}

	ASSERT(CommandList.IsClosed());
	ASSERT(CommandList.GetCommandCount() > 0);

	CommandList.PreSubmitImpl();

	// Submit

	CommandList.PostSubmitImpl();

	return Earendil::EmptyResult<std::string>();
}

Earendil::EmptyResult<std::string> D3D12GraphicsLogicalDevice::SubmitCommandLists(std::span<IDirectCommandList *> CommandLists, CommandListExecutionHint Hint, CommandSubmissionSync Sync)
{
	return Earendil::EmptyResult<std::string>();
}

bool D3D12GraphicsLogicalDevice::SupportsMultisampleDesc(ResourceFormat& Format, MultisampleDesc& Desc)
{
	ASSERT_N_EQUAL(D3D12Device, nullptr);
	ASSERT(Desc.IsValid());

	// NOT IMPLEMENTED
	LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Not implemented.");
	return false;

	if (!GraphicsDevice.GetDeviceFeatures().SupportsMultisampling.GetValue().value_or(false))
	{
		return false;
	}

	::D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS query
	{
		.Format = DXGI_FORMAT_UNKNOWN, // TODO : should pass Format corresponding D3D12 format
		.SampleCount = static_cast<::UINT>(Desc.Samples),
		.Flags = ::D3D12_MULTISAMPLE_QUALITY_LEVELS_FLAG_NONE, // For tiled resources use D3D12_MULTISAMPLE_QUALITY_LEVELS_FLAG_TILED_RESOURCE
	};

	if (FAILED(D3D12Device->CheckFeatureSupport(::D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS, &query, sizeof(query))))
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not check multisample support.");
		return false;
	}

	// Avoid underflow
	if (query.NumQualityLevels == 0)
	{
		return false;
	}

	return static_cast<std::uint32_t>(query.NumQualityLevels - 1) >= Desc.Quality;
}

std::optional<std::uint32_t> D3D12GraphicsLogicalDevice::GetMaxSupportedMultisampleQuality(ResourceFormat& Format, std::uint32_t SamplesCount)
{
	ASSERT_N_EQUAL(D3D12Device, nullptr);

	// NOT IMPLEMENTED
	LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Not implemented.");
	return std::nullopt;

	if (!GraphicsDevice.GetDeviceFeatures().SupportsMultisampling.GetValue().value_or(false))
	{
		return std::nullopt;
	}

	::D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS query
	{
		.Format = DXGI_FORMAT_UNKNOWN, // TODO : should pass Format corresponding D3D12 format
		.SampleCount = static_cast<::UINT>(SamplesCount),
		.Flags = ::D3D12_MULTISAMPLE_QUALITY_LEVELS_FLAG_NONE, // For tiled resources use D3D12_MULTISAMPLE_QUALITY_LEVELS_FLAG_TILED_RESOURCE
	};

	if (FAILED(D3D12Device->CheckFeatureSupport(::D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS, &query, sizeof(query))))
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not check multisample support.");
		return std::nullopt;
	}

	// Avoid underflow
	if (query.NumQualityLevels == 0)
	{
		return std::nullopt;
	}

	return static_cast<std::uint32_t>(query.NumQualityLevels - 1);
}

bool D3D12GraphicsLogicalDevice::DebugRemoveDevice()
{
	ASSERT_N_EQUAL(D3D12Device, nullptr);

	::ComPtr<ID3D12Device5> device_5{ nullptr };
	if (SUCCEEDED(D3D12Device->QueryInterface(IID_PPV_ARGS(device_5.GetAddressOf()))))
	{
		device_5->RemoveDevice();
		return true;
	}
	return false;
}

ComPtr<ID3D12Device> D3D12GraphicsLogicalDevice::GetD3D12Device() const
{
	return D3D12Device;
}

D3D12Queue& D3D12GraphicsLogicalDevice::GetCopyQueue() const
{
	return *CopyQueue.get();
}

D3D12Queue& D3D12GraphicsLogicalDevice::GetComputeQueue() const
{
	return *ComputeQueue.get();
}

D3D12Queue& D3D12GraphicsLogicalDevice::GetDirectQueue() const
{
	return *DirectQueue.get();
}

Earendil::D3D12GAL::Resources::D3D12ResourceTypes& D3D12GraphicsLogicalDevice::GetResourcesAllocator()
{
	return ResourcesRegisterRAII;
}

const Earendil::D3D12GAL::Resources::D3D12ResourceTypes& D3D12GraphicsLogicalDevice::GetResourcesAllocator() const
{
	return ResourcesRegisterRAII;
}

void D3D12GraphicsLogicalDevice::LogDebugStoredMessages() const
{
	ASSERT_N_EQUAL(D3D12Device, nullptr);

	// If the debug controller was enabled through a device factory, D3D12GetDebugInterface wasn't called and the following code will fail with E_NOINTERFACE
	ComPtr<ID3D12InfoQueue> info_queue{ nullptr };
	if (SUCCEEDED(D3D12Device->QueryInterface(IID_PPV_ARGS(info_queue.GetAddressOf()))))
	{
		::D3D12_MESSAGE *message{ nullptr };
		::SIZE_T message_size{ 0 };

		const ::UINT64 num_messages{ info_queue->GetNumStoredMessagesAllowedByRetrievalFilter() };
		for (::UINT64 message_index{ 0 }; message_index < num_messages; ++message_index)
		{
			::SIZE_T new_message_size{ 0 };

			// Obtain the size first
			if (FAILED(info_queue->GetMessage(message_index, nullptr, &new_message_size)))
			{
				LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "ID3D12InfoQueue::GetMessage failed to get message size (index {}) : '{}'.", message_index, Earendil::Windows::GetLastErrorCodeString());
			}

			if (new_message_size > message_size || !message)
			{
				std::free(message);
				message = nullptr;
				message_size = 0;

				message = static_cast<::D3D12_MESSAGE*>(std::malloc(new_message_size));
				message_size = new_message_size;
			}
			
			// Then get the message's content
			if (SUCCEEDED(info_queue->GetMessage(message_index, message, &new_message_size)))
			{
				ASSERT_N_EQUAL(message, nullptr);
				switch (message->Severity)
				{
				case D3D12_MESSAGE_SEVERITY_CORRUPTION:
				case D3D12_MESSAGE_SEVERITY_ERROR:
					LOG_ERROR(DXGIConstants::DXGI_LOGGER, "[D3D DEBUG MESSAGE {}] {}", message_index, message->pDescription);
					break;
				case D3D12_MESSAGE_SEVERITY_WARNING:
					LOG_WARN(DXGIConstants::DXGI_LOGGER, "[D3D DEBUG MESSAGE {}] {}", message_index, message->pDescription);
					break;
				case D3D12_MESSAGE_SEVERITY_INFO:
				case D3D12_MESSAGE_SEVERITY_MESSAGE:
				default:
					LOG_INFO(DXGIConstants::DXGI_LOGGER, "[D3D DEBUG MESSAGE {}] {}", message_index, message->pDescription);
					break;
				}
			}
			else
			{
				LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "ID3D12InfoQueue::GetMessage failed to get message content (index {}) : '{}'.", message_index, Earendil::Windows::GetLastErrorCodeString());
			}
			// It can sometimes be < for some reason
			ASSERT(new_message_size <= message_size);
		}

		if (message)
		{
			std::free(message);
			message = nullptr;
			message_size = 0;
		}

		info_queue->ClearStoredMessages();
	}
	else
	{
		LOG_ERROR_BREAK(DXGIConstants::DXGI_LOGGER, "Could not get ID3D12InfoQueue from ID3D12Device. Maybe debugging is disabled.");
	}
}

void D3D12GraphicsLogicalDevice::HandleD3D12Message(::D3D12_MESSAGE_CATEGORY Category, ::D3D12_MESSAGE_SEVERITY Severity, ::D3D12_MESSAGE_ID ID, ::LPCSTR Description, void *Context)
{
	switch (Severity)
	{
	case D3D12_MESSAGE_SEVERITY_CORRUPTION:
	case D3D12_MESSAGE_SEVERITY_ERROR:
		LOG_ERROR(DXGIConstants::DXGI_LOGGER, "[D3D DEBUG MESSAGE] {}", Description);
		break;
	case D3D12_MESSAGE_SEVERITY_WARNING:
		LOG_WARN(DXGIConstants::DXGI_LOGGER, "[D3D DEBUG MESSAGE] {}", Description);
		break;
	case D3D12_MESSAGE_SEVERITY_INFO:
	case D3D12_MESSAGE_SEVERITY_MESSAGE:
	default:
		LOG_INFO(DXGIConstants::DXGI_LOGGER, "[D3D DEBUG MESSAGE] {}", Description);
		break;
	}
}
