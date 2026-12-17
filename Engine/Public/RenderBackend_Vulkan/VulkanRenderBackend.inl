#pragma once

#include <algorithm>
#include <iostream>
#include <optional>
#include <set>
#include <stddef.h>
#include <string>
#include <string_view>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "vulkan/vulkan.h"
#include "tracy/Tracy.hpp"
#include "tracy/TracyVulkan.hpp"

#include "Core/Ensure.h"
#include "Core/Engine.h"
#include "Core/Scene.h"
#include "Core/ResourcesManager.h"
#include "Core/Resources/Material.h"
#include "Core/Resources/MaterialInstance.h"
#include "ECS/Components/TransformComponent.h"
#include "ECS/EntityManager.h"
#include "Platform/Platform.h"
#include "Platform/WindowHints.h"
#include "Platform/WindowManager.h"
#include "Render/GPUHandle.h"
#include "Render/Renderer.h"
#include "RenderBackend/RenderBackend.h"
#include "RenderBackend/RHICommandRecorder.h"
#include "RenderBackend/RHIDevice.h"
#include "RenderBackend_Vulkan/VulkanCommandQueue.h"
#include "RenderBackend_Vulkan/VulkanCommandSubmitter.h"
#include "RenderBackend_Vulkan/VulkanBuffer.h"
#include "RenderBackend_Vulkan/VulkanDevice.h"
#include "RenderBackend_Vulkan/VulkanGeometryRenderPass.h"
#include "RenderBackend_Vulkan/VulkanImage.h"
#include "RenderBackend_Vulkan/VulkanInstance.h"
#include "RenderBackend_Vulkan/VulkanPipeline.h"
#include "RenderBackend_Vulkan/VulkanShaderHelper.h"
#include "RenderBackend_Vulkan/VulkanSurface.h"
#include "RenderBackend_Vulkan/VulkanSwapchain.h"


namespace render
{
	RenderBackend* g_renderBackEnd = nullptr;
	RHICommandRecorder* g_commandRecorder = nullptr;
	VulkanDevice* g_device = nullptr;

	bool initializeBackend()
	{
		g_commandRecorder = new RHICommandRecorder();
		g_renderBackEnd = new RenderBackend();
		g_device = new VulkanDevice();
		return g_renderBackEnd->initialize();
	}

	void shutdownBackend()
	{
		if (g_renderBackEnd)
		{
			g_renderBackEnd->shutdown();
			delete g_renderBackEnd;
		}
		g_renderBackEnd = nullptr;
	}

	RenderBackend* getRenderBackend()
	{
		return g_renderBackEnd;
	}

	RHICommandRecorder* getCommandRecorder()
	{
		return g_commandRecorder;
	}

	RHIDevice* getDevice()
	{
		return g_device;
	}
}

struct RenderBackend::Impl
{
	VulkanInstance instance;
	VulkanSurface surface;
	VulkanDevice device;
	VulkanSwapchain swapchain;
	
	std::array<VulkanFrame, renderConfig::getFrameCount()> frames;
	uint32_t currentFrameId = 0;

	VulkanGeometryRenderPass geometryRenderPass;

	bool bFramebufferResized = false;
};

namespace
{
	bool createFrames(VulkanDevice& inDevice, std::array<VulkanFrame, renderConfig::getFrameCount()>& outFrames)
	{
		VkSemaphoreCreateInfo semaphoreInfo{};
		semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

		VkFenceCreateInfo fenceInfo{};
		fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
		fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

		std::vector<VkCommandBuffer> commandBuffers;
		if (!inDevice.getGraphicsCommandQueue().createCommandBuffers(renderConfig::getFrameCount(), commandBuffers))
		{
			return false;
		}

		for (size_t i = 0; i < renderConfig::getFrameCount(); ++i)
		{
			outFrames[i].graphicsCommandBuffer = commandBuffers[i];
			outFrames[i].frameBuffer = inDevice.getBuffer(inDevice.getFrameBufferHandle(i));
			outFrames[i].materialBuffer = inDevice.getBuffer(inDevice.getMaterialBufferHandle(i));
				
			VkResult result = vkCreateSemaphore(inDevice.getDevice(), &semaphoreInfo, nullptr, &outFrames[i].imageAvailable);
			if (result != VK_SUCCESS)
			{
				std::cerr << "Error: vkCreateSemaphore failed" << std::endl;
				return false;
			}

			result = vkCreateSemaphore(inDevice.getDevice(), &semaphoreInfo, nullptr, &outFrames[i].renderFinished);
			if (result != VK_SUCCESS)
			{
				std::cerr << "Error: vkCreateSemaphore failed" << std::endl;
				return false;
			}

			result = vkCreateFence(inDevice.getDevice(), &fenceInfo, nullptr, &outFrames[i].inFlight);
			if (result != VK_SUCCESS)
			{
				std::cerr << "Error: vkCreateFence failed" << std::endl;
				return false;
			}
		}

		return true;
	}

	void recreateSwapchain(VulkanDevice& inDevice, VkSurfaceKHR inSurface, VulkanSwapchain& inSwapchain, VulkanGeometryRenderPass& inRenderPass)
	{
		vkDeviceWaitIdle(inDevice.getDevice());

		inRenderPass.free(inDevice);
		inSwapchain.shutdown();

		inSwapchain.initialize(inDevice, inSurface);
		inRenderPass.initialize(inDevice, inSwapchain);
	}
}

RenderBackend::RenderBackend()
{
	// needs to be located following the renderbackend instance
	impl = new Impl();
}

void RenderBackend::getContextRequirements(std::vector<std::pair<contextHints::Requirements, uint8_t>>& outHints)
{
	outHints.push_back({ contextHints::Requirements::ClientAPI, (uint8_t)contextHints::EClientAPI::NONE });
}

bool RenderBackend::initialize()
{
	if (!impl->instance.initialize())
	{
		return false;
	}

	if (!impl->surface.create(impl->instance.getInstance()))
	{
		return false;
	}

	if (!impl->device.initialize(impl->instance, impl->surface.getSurface()))
	{
		return false;
	}

	if (!impl->swapchain.initialize(impl->device, impl->surface.getSurface()))
	{
		return false;
	}

	if (!createFrames(impl->device, impl->frames))
	{
		return false;
	}

	if (!impl->geometryRenderPass.initialize(impl->device, impl->swapchain))
	{
		return false;
	}

	return true;
}

void RenderBackend::shutdown()
{
	vkDeviceWaitIdle(impl->device.getDevice());

	impl->geometryRenderPass.free(impl->device);

	for (size_t i = 0; i < renderConfig::getFrameCount(); ++i)
	{
		vkDestroySemaphore(impl->device.getDevice(), impl->frames[i].imageAvailable, nullptr);
		vkDestroySemaphore(impl->device.getDevice(), impl->frames[i].renderFinished, nullptr);
		vkDestroyFence(impl->device.getDevice(), impl->frames[i].inFlight, nullptr);
	}

	impl->swapchain.shutdown();
	impl->device.shutdown();
	impl->surface.destroy(impl->instance.getInstance());
	impl->instance.shutdown();
}

std::string RenderBackend::getName()
{
	return "Vulkan";
}

void RenderBackend::tracyGPUCollect()
{}

void RenderBackend::render(Scene& inScene)
{
	VulkanFrame& currentFrame = impl->frames[impl->currentFrameId];

	vkWaitForFences(impl->device.getDevice(), 1, &currentFrame.inFlight, VK_TRUE, UINT64_MAX);

	uint32_t imageId;
	VkResult result = vkAcquireNextImageKHR(impl->device.getDevice(), impl->swapchain.get(), UINT64_MAX, currentFrame.imageAvailable, VK_NULL_HANDLE, &imageId);
	if (result == VK_ERROR_OUT_OF_DATE_KHR)
	{
		recreateSwapchain(impl->device, impl->surface.getSurface(), impl->swapchain, impl->geometryRenderPass);
		return;
	}
	if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR)
	{
		std::cerr << "Error: vkAcquiredNextImageKHR failed" << std::endl;
		return;
	}

	vkResetFences(impl->device.getDevice(), 1, &currentFrame.inFlight);

	impl->device.resetFrameData(impl->currentFrameId);

	vkResetCommandBuffer(currentFrame.graphicsCommandBuffer, 0);

	VulkanCommandSubmitter::Config submitterConfig =
	{ 
		*render::g_commandRecorder,
		*render::g_device,
		impl->swapchain,
		impl->geometryRenderPass, 
		currentFrame, 
		impl->currentFrameId, 
		imageId
	};

	VulkanCommandSubmitter::executeCommands(submitterConfig);

	VkSubmitInfo submitInfo{};
	submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

	VkSemaphore waitSemaphores[] = { currentFrame.imageAvailable };
	submitInfo.waitSemaphoreCount = 1;
	submitInfo.pWaitSemaphores = waitSemaphores;

	VkPipelineStageFlags waitStages[] = { VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT };
	submitInfo.pWaitDstStageMask = waitStages;
	submitInfo.commandBufferCount = 1;
	submitInfo.pCommandBuffers = &currentFrame.graphicsCommandBuffer;

	VkSemaphore signalSemaphores[] = { currentFrame.renderFinished };
	submitInfo.signalSemaphoreCount = 1;
	submitInfo.pSignalSemaphores = signalSemaphores;

	result = vkQueueSubmit(impl->device.getGraphicsCommandQueue().getQueue(), 1, &submitInfo, currentFrame.inFlight);
	if (result != VK_SUCCESS)
	{
		return;
	}

	VkPresentInfoKHR presentInfo{};
	presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
	presentInfo.waitSemaphoreCount = 1;
	presentInfo.pWaitSemaphores = signalSemaphores;

	VkSwapchainKHR swapchains[] = { impl->swapchain.get() };
	presentInfo.swapchainCount = 1;
	presentInfo.pSwapchains = swapchains;
	presentInfo.pImageIndices = &imageId;
	presentInfo.pResults = nullptr;

	vkQueuePresentKHR(impl->device.getPresentVulkanCommandQueue().getQueue(), &presentInfo);
	
	if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR || impl->bFramebufferResized)
	{
		impl->bFramebufferResized = false;
		recreateSwapchain(impl->device, impl->surface.getSurface(), impl->swapchain, impl->geometryRenderPass);
	}
	else if (result != VK_SUCCESS)
	{
		std::cerr << "Error: vkQueuePresentKHR failed" << std::endl;
		return;
	}

	frameNumber++;
	impl->currentFrameId = frameNumber % renderConfig::getFrameCount();
}

void RenderBackend::clear()
{
	ZoneScopedN("Renderer::clear");
}

void RenderBackend::resizeViewport(int inX, int inY, int inWidth, int inHeight)
{
	impl->bFramebufferResized = true;
}