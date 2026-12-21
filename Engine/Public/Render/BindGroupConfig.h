#pragma once

enum class EDescriptorType : uint8_t
{
	UNIFORM_BUFFER,
	UNIFORM_BUFFER_DYNAMIC,
	SAMPLER,
	IMAGE
};

enum class EDescriptorSet : uint8_t
{
	FRAME = 0,
	TEXTURE,
	SAMPLER,
	MATERIAL,
	MAX
};