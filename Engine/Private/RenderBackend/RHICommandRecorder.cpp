#include "RenderBackend/RHICommandRecorder.h"

RHICommandRecorder::RHICommandRecorder()
{
	commands.reserve(1024 * 1024);
}

void RHICommandRecorder::add(const CommandHeader* inHeaderData, const void* inCommandData)
{
	constexpr size_t headerSize = sizeof(CommandHeader);

	size_t offset = commands.create(headerSize + inHeaderData->size);
	commands.fill(offset, (const void*)inHeaderData, headerSize);

	offset += headerSize;
	commands.fill(offset, (const void*)inCommandData, inHeaderData->size);
}

void RHICommandRecorder::reset()
{
	commands.clear();
}