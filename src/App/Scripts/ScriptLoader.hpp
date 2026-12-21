#pragma once

#include "Core/Foundation/Feature.hpp"
#include "Core/Hooking/HookingAgent.hpp"
#include "Core/Logging/LoggingAgent.hpp"
#include "Red/Shared/ScriptBundle.hpp"
#include "Red/Shared/ScriptReport.hpp"

namespace App
{
template<typename T>
struct DynArrayRaw
{
    T* entries;        // 00
    uint32_t capacity; // 08
    uint32_t size;     // 0C
};
RED4EXT_ASSERT_SIZE(DynArrayRaw<void*>, sizeof(Red::DynArray<void*>));

class ScriptLoader
    : public Core::Feature
    , public Core::LoggingAgent
    , public Core::HookingAgent
{
public:
    ScriptLoader(std::filesystem::path aSourceDir, std::filesystem::path aCachePath);

    bool CanReloadScripts();
    void ReloadScripts();

protected:
    bool CompileScripts(Red::ScriptBundle& aBundle, bool aInjectCustomCacheArg = false);
    bool ValidateScripts(Red::ScriptBundle& aBundle, Red::ScriptReport& aReport);
    bool BindScripts(Red::ScriptBundle& aBundle, Red::ScriptReport& aReport);
    void CaptureScriptableData();
    void RestoreScriptableData();

    static bool HasScriptedProperties(Red::CClass* aClass);
    static void ClearScriptedProperties(Red::CClass* aClass);
    static void ResolveFunction(Red::ScriptFunction* aScriptFunc, Red::CRTTISystem* aRtti,
                                Red::CClass* aRttiClass = nullptr);
    static void ShowErrorBox(const char* aCaption, const Red::CString& aMessage);

    std::filesystem::path m_scriptSourceDir;
    std::filesystem::path m_scriptBlobPath;
    std::mutex m_reloadMutex;
};
}
