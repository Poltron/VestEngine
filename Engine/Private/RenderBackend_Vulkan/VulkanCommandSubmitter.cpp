#include "RenderBackend_Vulkan/VulkanCommandSubmitter.h"

#include <vulkan/vulkan.h>

#include "Core/Engine.h"
#include "Core/ResourcesManager.h"
#include "Render/Camera.h"
#include "Render/PipelineDesc.h"
#include "Render/Renderer.h"
#include "Render/ShaderBlocks.h"
#include "RenderBackend/RHICommandRecorder.h"
#include "RenderBackend_Vulkan/VulkanBuffer.h"
#include "RenderBackend_Vulkan/VulkanDevice.h"
#include "RenderBackend_Vulkan/VulkanGeometryRenderPass.h"
#include "RenderBackend_Vulkan/VulkanPipeline.h"


namespace
{
	struct BackendState
	{
		uint32_t pipelineHandle = GPURESOURCE_INVALID_ID;
		VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;

		BufferHandle frameBuffer = BufferHandle::invalid;
		VkDescriptorSet frameDescriptorSet = VK_NULL_HANDLE;
		VkDescriptorSet textureDescriptorSet = VK_NULL_HANDLE;
		BufferHandle materialBuffer = BufferHandle::invalid;
		VkDescriptorSet materialDescriptorSet = VK_NULL_HANDLE;
		ERenderPass renderPass;

		void reset()
		{
			pipelineHandle = GPURESOURCE_INVALID_ID;
			pipelineLayout = VK_NULL_HANDLE;

			frameBuffer = BufferHandle::invalid;
			frameDescriptorSet = VK_NULL_HANDLE;
			textureDescriptorSet = VK_NULL_HANDLE;
			materialBuffer = BufferHandle::invalid;
			materialDescriptorSet = VK_NULL_HANDLE;
			renderPass = ERenderPass::GEOMETRY;
		}
	};

	bool beginCommandBuffer(VkCommandBuffer inCommandBuffer)
	{
		VkCommandBufferBeginInfo beginInfo{};
		beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
		beginInfo.flags = 0; // Optional
		beginInfo.pInheritanceInfo = nullptr; // Optional

		VkResult result = vkBeginCommandBuffer(inCommandBuffer, &beginInfo);
		if (result != VK_SUCCESS)
		{
			std::cerr << "Error: vkBeginCommandBuffer failed" << std::endl;
			return false;
		}

		return true;
	}

	bool endCommandBuffer(VkCommandBuffer inCommandBuffer)
	{
		VkResult result = vkEndCommandBuffer(inCommandBuffer);
		if (result != VK_SUCCESS)
		{
			std::cerr << "Error: vkEndCommandBuffer failed" << std::endl;
			return false;
		}
		return true;
	}

	void bindPipeline(VkCommandBuffer inCommandBuffer
		, const VulkanPipeline& inGeometryPipeline
		, VkExtent2D inSwapchainExtent)
	{
		vkCmdBindPipeline(inCommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, inGeometryPipeline.getPipeline());

		VkViewport viewport{};
		viewport.x = 0.0f;
		viewport.y = 0.0f;
		viewport.width = static_cast<float>(inSwapchainExtent.width);
		viewport.height = static_cast<float>(inSwapchainExtent.height);
		viewport.minDepth = 0.0f;
		viewport.maxDepth = 1.0f;
		vkCmdSetViewport(inCommandBuffer, 0, 1, &viewport);

		VkRect2D scissor{};
		scissor.offset = { 0, 0 };
		scissor.extent = inSwapchainExtent;
		vkCmdSetScissor(inCommandBuffer, 0, 1, &scissor);
	}

	BufferHandle pushCameraData(VulkanDevice& inDevice, VulkanBuffer& inBuffer)
	{
		CameraBlockData cameraData{};
		cameraData.view = render::getRenderer()->getActiveCamera().getViewMatrix();
		cameraData.proj = render::getRenderer()->getActiveCamera().getProjectionMatrix();
		cameraData.proj[1][1] *= -1;

		return inDevice.pushFrameData((void*)&cameraData, sizeof(CameraBlockData), inBuffer);
	}

	BufferHandle pushInstanceData(VulkanDevice& inDevice, VulkanBuffer& inBuffer, const glm::mat4& inModelMat)
	{
		InstanceData instanceData{};
		instanceData.model = inModelMat;

		return inDevice.pushFrameData((void*)&instanceData, sizeof(InstanceData), inBuffer);
	}

	void bindDescriptorSets(VulkanDevice& inDevice, VkCommandBuffer inCommandBuffer, VkPipelineLayout inPipelineLayout, BufferHandle inFrameData, VkDescriptorSet inFrameBuffer, const MaterialProxy& inMaterialProxy, BackendState& outBackendState)
	{
		std::vector<uint32_t> dynamicOffsets;
		std::vector<VkDescriptorSet> descriptorSets;

		// Set 0 : Frame Data
		outBackendState.frameDescriptorSet = inFrameBuffer;
		descriptorSets.push_back(inFrameBuffer);
		outBackendState.frameBuffer = inFrameData;
		dynamicOffsets.push_back(inFrameData.offset);

		// Set 1 : Texture Data
		outBackendState.textureDescriptorSet = inDevice.getTextureDescriptorSet(inMaterialProxy.getTextureDescriptorSetHandle());
		descriptorSets.push_back(outBackendState.textureDescriptorSet);

		// Set 2 : Material Data
		// get pipeline to then get the materialdescriptorset associated ?
		// nope, material instances will use the same pipeline
		outBackendState.materialDescriptorSet = inDevice.getMaterialBufferDescriptorSet(inMaterialProxy.getMaterialDescriptorSetHandle());
		descriptorSets.push_back(outBackendState.materialDescriptorSet);
		outBackendState.materialBuffer = inMaterialProxy.getMaterialBufferHandle();
		dynamicOffsets.push_back(outBackendState.materialBuffer.offset);

		vkCmdBindDescriptorSets(inCommandBuffer
			, VK_PIPELINE_BIND_POINT_GRAPHICS
			, inPipelineLayout
			, 0
			, (uint32_t)descriptorSets.size()
			, descriptorSets.data()
			, (uint32_t)dynamicOffsets.size()
			, dynamicOffsets.data());
	}

	void updateMaterialDescriptorSet(VulkanDevice& inDevice, VkCommandBuffer inCommandBuffer, VkPipelineLayout inPipelineLayout, const MaterialProxy& inMaterialProxy, BackendState& outBackendState)
	{
		std::vector<uint32_t> dynamicOffsets;
		std::vector<VkDescriptorSet> descriptorSets;

		// Set 2 : Material Data
		outBackendState.materialDescriptorSet = inDevice.getMaterialBufferDescriptorSet(inMaterialProxy.getMaterialDescriptorSetHandle());
		descriptorSets.push_back(outBackendState.materialDescriptorSet);
		outBackendState.materialBuffer = inMaterialProxy.getMaterialBufferHandle();
		dynamicOffsets.push_back(outBackendState.materialBuffer.offset);

		vkCmdBindDescriptorSets(inCommandBuffer
			, VK_PIPELINE_BIND_POINT_GRAPHICS
			, inPipelineLayout
			, 2
			, (uint32_t)descriptorSets.size()
			, descriptorSets.data()
			, (uint32_t)dynamicOffsets.size()
			, dynamicOffsets.data());
	}


	void executeStartRenderpass(StartRenderpassCommand* inStartRenderpassCommand, VulkanCommandSubmitter::Config& inConfig, BackendState& inState)
	{
		VkRenderPassBeginInfo renderPassInfo{};
		renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
		renderPassInfo.renderPass = inConfig.geometryRenderpass.getRenderPass();
		renderPassInfo.framebuffer = inConfig.geometryRenderpass.getFramebuffers()[inConfig.imageId];
		renderPassInfo.renderArea.offset = { 0, 0 };
		renderPassInfo.renderArea.extent = inConfig.swapchain.getExtent();

		std::array<VkClearValue, 2> clearValues = {};
		clearValues[0].color = { 0, 0, 0, 1 };
		clearValues[1].depthStencil = { 1, 0 };

		renderPassInfo.clearValueCount = (uint32_t)clearValues.size();
		renderPassInfo.pClearValues = clearValues.data();

		vkCmdBeginRenderPass(inConfig.frame.graphicsCommandBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);
		
		inState.renderPass = inStartRenderpassCommand->pass;
	}

	void executeEndRenderpass(EndRenderpassCommand* inEndRenderpassCommand, VkCommandBuffer inCommandBuffer)
	{
		vkCmdEndRenderPass(inCommandBuffer);
	}

	void executeBindMaterial(BindMaterialCommand* inBindMaterialCommand, VulkanCommandSubmitter::Config& inConfig, BackendState& inState, BufferHandle inFrameBufferHandle, VkDescriptorSet inFrameBufferDescriptorSet)
	{
		MaterialProxy& materialProxy = render::getRenderer()->getMaterialProxy(inBindMaterialCommand->material);
		const MaterialInstance* materialInstance = engine::getResources()->getMaterialInstance(materialProxy.getMaterialInstance());
		ensure(materialInstance);
		const Material* material = engine::getResources()->getMaterial(materialInstance->getParent());

		PipelineDesc desc;
		desc.topology = material->getTopology();
		desc.rasterizationState.cullingMode = material->getCullingMode();
		desc.rasterizationState.frontFace = material->getFrontFace();
		desc.rasterizationState.polygonMode = material->getPolygonMode();

		desc.width = inConfig.swapchain.getExtent().width;
		desc.height = inConfig.swapchain.getExtent().height;
		
		//const Shader& shader = inConfig.device.getShader();
		desc.shaders[0] = ;
		desc.shaders[1] = ;
		desc.vertexInputs = ;
		desc.descriptorSetLayoutElements = ;

		desc.renderPass = inState.renderPass;

		size_t hash = std::hash<PipelineDesc>{}(desc);
		uint32_t pipelineHandle = inConfig.device.findPipeline(hash);
		if (pipelineHandle == RESOURCE_INVALID_ID)
		{
			pipelineHandle = inConfig.device.createPipeline(desc);
		}
		else if (inState.pipelineHandle != pipelineHandle)
		{
			const VulkanPipeline& newPipeline = inConfig.device.getPipeline(pipelineHandle);
			bindPipeline(inConfig.frame.graphicsCommandBuffer, newPipeline, inConfig.swapchain.getExtent());

			if (inState.pipelineHandle == GPURESOURCE_INVALID_ID)
			{
				bindDescriptorSets(inConfig.device, inConfig.frame.graphicsCommandBuffer, newPipeline.getPipelineLayout(), inFrameBufferHandle, inFrameBufferDescriptorSet, materialProxy, inState);
			}

			inState.pipelineLayout = newPipeline.getPipelineLayout();
			inState.pipelineHandle = pipelineHandle;
		}

		updateMaterialDescriptorSet(inConfig.device, inConfig.frame.graphicsCommandBuffer, inState.pipelineLayout, materialProxy, inState);
	}

	void executeDrawIndexed(BackendState& inState, VulkanDevice& inDevice, VkCommandBuffer inCommandBuffer, DrawIndexCommand* inDrawIndexCommand, VulkanBuffer& inFrameBuffer)
	{
		MeshProxy& meshProxy = render::getRenderer()->getMeshProxy(inDrawIndexCommand->mesh);

		const VulkanBuffer& vertexBuffer = inDevice.getBuffer(meshProxy.getVertexBuffer());
		const VkBuffer vertexBuffers[] = { vertexBuffer.getBuffer() };
		const VkDeviceSize offsets[] = { 0 };
		vkCmdBindVertexBuffers(inCommandBuffer, 0, 1, vertexBuffers, offsets);

		const VulkanBuffer& indexBuffer = inDevice.getBuffer(meshProxy.getIndexBuffer());
		vkCmdBindIndexBuffer(inCommandBuffer, indexBuffer.getBuffer(), 0, VK_INDEX_TYPE_UINT16);

		VkShaderStageFlags stageFlags = shader::getVkShaderStageFlags(EShaderStageFlagBits::VERTEX);

		BufferHandle instanceDataHandle = pushInstanceData(inDevice, inFrameBuffer, inDrawIndexCommand->model);
		const uint8_t* dataPtr = (const uint8_t*)inFrameBuffer.getMappedMemory() + instanceDataHandle.offset;
		vkCmdPushConstants(inCommandBuffer, inState.pipelineLayout, stageFlags, 0, instanceDataHandle.size, dataPtr);

		vkCmdDrawIndexed(inCommandBuffer, meshProxy.getIndexCount(), 1, 0, 0, 0);
	}
}

bool VulkanCommandSubmitter::executeCommands(Config& inConfig)
{
	if (!beginCommandBuffer(inConfig.frame.graphicsCommandBuffer))
	{
		return false;
	}
	
	BackendState state;

	uint8_t* commandData = (uint8_t*)inConfig.recorder.getCommands().get(0);
	uint32_t commandSize = (uint32_t)inConfig.recorder.getCommands().size();

	VkDescriptorSet frameBufferDescriptorSet = inConfig.device.getFrameBufferDescriptorSet(inConfig.frameId);
	VulkanBuffer& frameBuffer = inConfig.device.getBuffer(inConfig.device.getFrameBufferHandle(inConfig.frameId));
	const BufferHandle frameDataHandle = pushCameraData(inConfig.device, frameBuffer);

	size_t offset = 0;
	while (offset < commandSize)
	{
		CommandHeader* header = (CommandHeader*)(commandData + offset);
		ensure(header);

		offset += sizeof(CommandHeader);
		switch (header->type)
		{
		case ECommandType::StartRenderpass:
		{
			StartRenderpassCommand* startRenderpassCommand = (StartRenderpassCommand*)(commandData + offset);
			executeStartRenderpass(startRenderpassCommand, inConfig, state);
			offset += sizeof(StartRenderpassCommand);
			break;
		}
		case ECommandType::EndRenderpass:
		{
			EndRenderpassCommand* endRenderpassCommand = (EndRenderpassCommand*)(commandData + offset);
			executeEndRenderpass(endRenderpassCommand, inConfig.frame.graphicsCommandBuffer);
			offset += sizeof(EndRenderpassCommand);
			break;
		}
		case ECommandType::BindMaterial:
		{
			BindMaterialCommand* bindMaterialCommand = (BindMaterialCommand*)(commandData + offset);
			executeBindMaterial(bindMaterialCommand, inConfig, state, frameDataHandle, frameBufferDescriptorSet);
			offset += sizeof(BindMaterialCommand);
			break;
		}
		case ECommandType::DrawIndexed:
		{
			DrawIndexCommand* drawIndexCommand = (DrawIndexCommand*)(commandData + offset);
			executeDrawIndexed(state, inConfig.device, inConfig.frame.graphicsCommandBuffer, drawIndexCommand, frameBuffer);
			offset += sizeof(DrawIndexCommand);
			break;
		}
		}
	}

	inConfig.recorder.reset();

	return endCommandBuffer(inConfig.frame.graphicsCommandBuffer);
}