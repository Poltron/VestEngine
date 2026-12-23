#include "RenderBackend_Vulkan/VulkanShaderHelper.h"

#include <spirv_reflect.h>

#include "RenderBackend_Vulkan/VulkanConfig.h"

namespace
{
	EShaderStageFlagBits getShaderStage(SpvReflectShaderStageFlagBits inStage)
	{
		switch (inStage)
		{
		case SpvReflectShaderStageFlagBits::SPV_REFLECT_SHADER_STAGE_VERTEX_BIT:
			return EShaderStageFlagBits::VERTEX;
		case SpvReflectShaderStageFlagBits::SPV_REFLECT_SHADER_STAGE_FRAGMENT_BIT:
			return EShaderStageFlagBits::FRAGMENT;
		}

		assert(false);
		return EShaderStageFlagBits::VERTEX;
	}

	void extractVertexInputs(SpvReflectShaderModule& module, std::vector<VertexInputAttribute>& outVertexInputs, uint32_t& outVertexInputsSize)
	{
		uint32_t count;
		SpvReflectResult result = spvReflectEnumerateInputVariables(&module, &count, nullptr);
		
		std::vector<SpvReflectInterfaceVariable*> inputVars(count);
		result = spvReflectEnumerateInputVariables(&module, &count, inputVars.data());
		assert(result == SPV_REFLECT_RESULT_SUCCESS);

		uint32_t offset = 0;
		for (size_t i = 0; i < inputVars.size(); ++i)
		{
			const SpvReflectInterfaceVariable& refl_var = *(inputVars[i]);
			if (refl_var.decoration_flags & SPV_REFLECT_DECORATION_BUILT_IN)
			{
				continue;
			}

			if (refl_var.format == SPV_REFLECT_FORMAT_R32G32B32_SFLOAT)
			{
				outVertexInputs.emplace_back(EDataFormat::R32G32B32, offset);
				offset += 12;
			}
			else if (refl_var.format == SPV_REFLECT_FORMAT_R32G32_SFLOAT)
			{
				outVertexInputs.emplace_back(EDataFormat::R32G32, offset);
				offset += 8;
			}
		}

		outVertexInputsSize = offset;
	}

	void fillShaderParameterFromSpvBlockVariable(const SpvReflectBlockVariable& inBlock, uint32_t inBinding, uint32_t& outCumulatedOffset, ShaderParameter& outParameter)
	{
		switch (inBlock.type_description->op)
		{
			case SpvOpTypeMatrix:
			{
				outParameter = { inBlock.name, EMaterialParameterType::MAT4, inBinding, sizeof(glm::mat4), outCumulatedOffset};
				break;
			}
			case SpvOpTypeVector:
			{
				if (inBlock.numeric.vector.component_count == 4)
				{
					outParameter = { inBlock.name, EMaterialParameterType::VEC4, inBinding, sizeof(glm::vec4), outCumulatedOffset };
					break;
				}
				else if (inBlock.numeric.vector.component_count == 3)
				{
					outParameter = { inBlock.name, EMaterialParameterType::VEC3, inBinding, sizeof(glm::vec3), outCumulatedOffset };
					break;
				}
				else if (inBlock.numeric.vector.component_count == 2)
				{
					outParameter = { inBlock.name, EMaterialParameterType::VEC2, inBinding, sizeof(glm::vec2), outCumulatedOffset };
					break;
				}
				else
				{
					assert(false && "Unhandled SpvOpType");
					break;
				}
			}
			case SpvOpTypeFloat:
			{
				outParameter = { inBlock.name, EMaterialParameterType::FLOAT, inBinding, sizeof(float), outCumulatedOffset };
				break;
			}
			case SpvOpTypeInt:
			{
				if (inBlock.numeric.scalar.signedness)
				{
					outParameter = { inBlock.name, EMaterialParameterType::INT, inBinding, sizeof(int32_t), outCumulatedOffset };
				}
				else
				{
					outParameter = { inBlock.name, EMaterialParameterType::UINT, inBinding, sizeof(uint32_t), outCumulatedOffset };
				}
				break;
			}
			// todo unsigned int ?
		}
		outCumulatedOffset += outParameter.size;
	}

	void extractShaderParameters(SpvReflectShaderModule& module, Shader& outShader)
	{
		// todo:
		// - extract descriptor sets used
		// - for now, assume pretend cameraBlock / lightBlock are the same on every shader
		// - texture / texture sampler are a combo that are opt-in
		// - material data is the aim for extracting parameters and should fill outShaderParameters

		EShaderStageFlagBits shaderStage = getShaderStage(module.shader_stage);

		uint32_t var_count = 0;
		SpvReflectResult result = spvReflectEnumerateDescriptorBindings(&module, &var_count, NULL);
		assert(result == SPV_REFLECT_RESULT_SUCCESS);
		
		std::vector<SpvReflectDescriptorBinding*> descriptorBindings(var_count);
		result = spvReflectEnumerateDescriptorBindings(&module, &var_count, descriptorBindings.data());
		assert(result == SPV_REFLECT_RESULT_SUCCESS);

		for (size_t i = 0; i < descriptorBindings.size(); ++i)
		{
			SpvReflectDescriptorBinding& spvBinding = *descriptorBindings[i];
			SpvReflectBlockVariable& spvBlock = descriptorBindings[i]->block;

			if (std::strcmp(spvBinding.name, "camera") == 0)
			{
				ShaderSetBinding& setBinding = outShader.shaderSetBindings[(uint8_t)EShaderSetBinding::CAMERA];
				setBinding.set = spvBinding.set;
				setBinding.binding = spvBinding.binding;
				setBinding.type = EShaderSetBinding::CAMERA;
				setBinding.stage = shaderStage;
				setBinding.descriptorType = EDescriptorType::UNIFORM_BUFFER_DYNAMIC;
				setBinding.descriptorCount = 1;
				continue;
			}

			if (std::strcmp(spvBinding.name, "lights") == 0)
			{
				ShaderSetBinding& setBinding = outShader.shaderSetBindings[(uint8_t)EShaderSetBinding::LIGHT];
				setBinding.set = spvBinding.set;
				setBinding.binding = spvBinding.binding;
				setBinding.type = EShaderSetBinding::LIGHT;
				setBinding.stage = shaderStage;
				setBinding.descriptorType = EDescriptorType::UNIFORM_BUFFER_DYNAMIC;
				setBinding.descriptorCount = 1;
				continue;
			}

			if (std::strcmp(spvBinding.name, "textures") == 0)
			{
				ShaderSetBinding& setBinding = outShader.shaderSetBindings[(uint8_t)EShaderSetBinding::TEXTURE];
				setBinding.set = spvBinding.set;
				setBinding.binding = spvBinding.binding;
				setBinding.type = EShaderSetBinding::TEXTURE;
				setBinding.stage = shaderStage;
				setBinding.descriptorType = EDescriptorType::IMAGE;
				setBinding.descriptorCount = vulkanConfig::imageArraySize;
				continue;
			}

			if (std::strcmp(spvBinding.name, "textureSampler") == 0)
			{
				ShaderSetBinding& setBinding = outShader.shaderSetBindings[(uint8_t)EShaderSetBinding::SAMPLER];
				setBinding.set = spvBinding.set;
				setBinding.binding = spvBinding.binding;
				setBinding.type = EShaderSetBinding::SAMPLER;
				setBinding.stage = shaderStage;
				setBinding.descriptorType = EDescriptorType::SAMPLER;
				setBinding.descriptorCount = 1;
				continue;
			}

			if (std::strcmp(spvBinding.name, "material") == 0)
			{
				ShaderSetBinding& setBinding = outShader.shaderSetBindings[(uint8_t)EShaderSetBinding::MATERIAL];
				setBinding.set = spvBinding.set;
				setBinding.binding = spvBinding.binding;
				setBinding.type = EShaderSetBinding::MATERIAL;
				setBinding.stage = shaderStage;
				setBinding.descriptorType = EDescriptorType::UNIFORM_BUFFER_DYNAMIC;
				setBinding.descriptorCount = 1;

				outShader.materialBindings.resize((size_t)spvBlock.member_count);

				for (size_t j = 0; j < spvBlock.member_count; ++j)
				{
					SpvReflectBlockVariable& spvMember = spvBlock.members[j];
					fillShaderParameterFromSpvBlockVariable(spvMember, spvBinding.binding, outShader.materialBindingsSize, outShader.materialBindings[j]);

					std::cout << spvMember.name << " " << spvMember.type_description->struct_member_name << "" << spvMember.offset << std::endl;
				}
			}
		}
	}

	void extractPushConstants(SpvReflectShaderModule& module, std::vector<ShaderParameter>& outPushConstants, uint32_t& outPushConstantsSize)
	{
		uint32_t var_count = 0;
		SpvReflectResult result = spvReflectEnumeratePushConstantBlocks(&module, &var_count, NULL);
		assert(result == SPV_REFLECT_RESULT_SUCCESS);

		// push constant blocks, so InstanceData
		std::vector<SpvReflectBlockVariable*> constantBlocks(var_count);
		result = spvReflectEnumeratePushConstantBlocks(&module, &var_count, constantBlocks.data());
		assert(result == SPV_REFLECT_RESULT_SUCCESS);

		// note: for now assume only one push constant block
		ensure(constantBlocks.size() <= 1);

		for (size_t i = 0; i < constantBlocks.size(); ++i)
		{
			SpvReflectBlockVariable* block = constantBlocks[i];

			outPushConstants.resize(constantBlocks.size());
			for (size_t j = 0; j < block->member_count; ++j)
			{
				SpvReflectBlockVariable& member = block->members[j];
				std::cout << member.name << " " << member.offset << std::endl;
				fillShaderParameterFromSpvBlockVariable(member, 0, outPushConstantsSize, outPushConstants[j]);
			}
		}

		// todo:
		// - idk ? is instance data changing from shader to shader ? not sure yet
		// - how to handle debug primitive shader ?
	}
}

namespace shader
{
	VkShaderStageFlags getVkShaderStageFlags(EShaderStage inShaderStage)
	{
		switch (inShaderStage)
		{
		case EShaderStage::VERTEX:
			return VK_SHADER_STAGE_VERTEX_BIT;
		case EShaderStage::FRAGMENT:
			return VK_SHADER_STAGE_FRAGMENT_BIT;
		}
		return VK_SHADER_STAGE_FLAG_BITS_MAX_ENUM;
	}

	VkShaderStageFlags getVkShaderStageFlags(ShaderStageFlags inShaderStageFlags)
	{
		VkShaderStageFlags shader = 0;
		if (inShaderStageFlags & EShaderStageFlagBits::FRAGMENT)
		{
			shader = shader | VK_SHADER_STAGE_FRAGMENT_BIT;
		}
		if (inShaderStageFlags & EShaderStageFlagBits::VERTEX)
		{
			shader = shader | VK_SHADER_STAGE_VERTEX_BIT;
		}
		return shader;
	}

	void extractShaderStructure(const std::vector<char>& inBytes, Shader& outShader)
	{
		SpvReflectShaderModule module;
		SpvReflectResult result = spvReflectCreateShaderModule(inBytes.size(), inBytes.data(), &module);
		assert(result == SPV_REFLECT_RESULT_SUCCESS);
		
		extractVertexInputs(module, outShader.vertexInputAttributes, outShader.vertexInputSize);
		extractShaderParameters(module, outShader);
		extractPushConstants(module, outShader.pushConstants, outShader.pushConstantsSize);

		spvReflectDestroyShaderModule(&module);
	}

	bool createVkShaderModule(VkDevice inDevice, const std::vector<char>& inCode, VkShaderModule& outShaderModule)
	{
		if (inCode.size() == 0)
		{
			outShaderModule = VK_NULL_HANDLE;
			return false;
		}

		VkShaderModuleCreateInfo createInfo{};
		createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
		createInfo.codeSize = inCode.size();
		createInfo.pCode = reinterpret_cast<const uint32_t*>(inCode.data());

		VkResult result = vkCreateShaderModule(inDevice, &createInfo, nullptr, &outShaderModule);
		if (result != VK_SUCCESS)
		{
			std::cerr << "Error: vkCreateShaderModule failed" << std::endl;
			return false;
		}
		return true;
	}
}