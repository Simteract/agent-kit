// (c) Simteract 2025

#include "CaptureToolset.h"
#include "InputDriver.h"
#include "Modules/ModuleManager.h"
#include "PlaySessionToolset.h"
#include "PlayerToolset.h"
#include "ToolsetRegistry/UToolsetRegistry.h"

/**
 * Registers the agent kit toolsets with the toolset registry.
 * The ModelContextProtocol plugin exposes every registered toolset to MCP clients.
 */
class FAgentKitToolsetModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		FInputDriver::Get().Startup();
		for (UClass* Toolset : GetToolsets())
		{
			UToolsetRegistry::RegisterToolsetClass(Toolset);
		}
	}

	virtual void ShutdownModule() override
	{
		if (UObjectInitialized())
		{
			for (UClass* Toolset : GetToolsets())
			{
				UToolsetRegistry::UnregisterToolsetClass(Toolset);
			}
		}
		FInputDriver::Get().Shutdown();
	}

private:
	static TArray<UClass*> GetToolsets()
	{
		return {UPlaySessionToolset::StaticClass(), UPlayerToolset::StaticClass(), UCaptureToolset::StaticClass()};
	}
};

IMPLEMENT_MODULE(FAgentKitToolsetModule, AgentKitToolset)
