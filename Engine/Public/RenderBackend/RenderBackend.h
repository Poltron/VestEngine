#pragma once

#include <string>

#include "Platform/WindowHints.h"
#include "RenderBackend/RHICommandRecorder.h"

class Scene;
class RHIDevice;

class RenderBackend
{
	struct Impl;
	Impl* impl;

	uint32_t frameNumber = 0;

public:
	RenderBackend();

	bool initialize();
	void shutdown();
	std::string getName();

	//
	static void getContextRequirements(std::vector<std::pair<contextHints::Requirements, uint8_t>>& outHints);

	//
	void tracyGPUCollect();

	void render(Scene& inScene);
	void resizeViewport(int inX, int inY, int inWidth, int inHeight);
	void clear();
};

namespace render
{
	RenderBackend* getRenderBackend();
	RHICommandRecorder* getCommandRecorder();
	RHIDevice* getDevice();

	bool initializeBackend();
	void shutdownBackend();
}