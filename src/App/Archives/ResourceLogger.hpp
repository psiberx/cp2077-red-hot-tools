#pragma once

#include "Core/Foundation/Feature.hpp"
#include "Core/Hooking/HookingAgent.hpp"
#include "Core/Logging/LoggingAgent.hpp"
#include "Red/Shared/ResourceDepot.hpp"

namespace App
{
class ResourceLogger
    : public Core::Feature
    , public Core::HookingAgent
    , public Core::LoggingAgent
{
protected:
    struct ArchiveInfo
    {
        Red::ArchiveScope scope;
        std::string_view path;
    };

    void OnBootstrap() override;
    static void OnRequestResource(Red::ResourceDepot* aDepot, Red::IAsyncSourcePtr& aOut, Red::ResourcePath aPath,
                                  Red::RawDiskPosition& aArchive);
    static void OnReferenceEnsureLoaded(Red::ResourceReference<>* aReference);

    static ArchiveInfo GetArchiveInfo(Red::ResourceDepot* aDepot, const Red::RawDiskPosition& aArchive);

    static Core::Set<Red::ResourcePath> s_knownBrokenPaths;
};
}
