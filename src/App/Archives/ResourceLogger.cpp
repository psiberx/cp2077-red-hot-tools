#include "ResourceLogger.hpp"
#include "App/Shared/ResourcePathRegistry.hpp"
#include "Core/Facades/Container.hpp"

void App::ResourceLogger::OnBootstrap()
{
    HookAfter<Raw::ResourceDepot::RequestResource>(&OnRequestResource);
    HookBefore<Raw::ResourceReference::EnsureLoaded>(&OnReferenceEnsureLoaded);
}

void App::ResourceLogger::OnRequestResource(Red::ResourceDepot* aDepot,
                           Red::IAsyncSourcePtr& aOut,
                           Red::ResourcePath aPath,
                           Red::RawDiskPosition& aArchive)
{
    if (!aOut)
    {
        if (s_knownBrokenPaths.contains(aPath))
            return;

        auto archiveInfo = GetArchiveInfo(aDepot, aArchive);

        if (archiveInfo.scope == Red::ArchiveScope::Content || archiveInfo.scope == Red::ArchiveScope::DLC)
            return;

        auto resourcePathStr = Core::Resolve<ResourcePathRegistry>()->ResolvePath(aPath);

        LogWarning(R"(Resource not found: hash={} path="{}" archive="{}")",
                   aPath.hash,
                   !resourcePathStr.empty() ? resourcePathStr.data() : "?",
                   !archiveInfo.path.empty() ? archiveInfo.path.data() : "?");
    }
}

void App::ResourceLogger::OnReferenceEnsureLoaded(Red::ResourceReference<>* aReference)
{
    if (aReference->path && (!aReference->token || !aReference->token->IsFinished()))
    {
        if (s_knownBrokenPaths.contains(aReference->path))
            return;

        auto resourcePathStr = Core::Resolve<ResourcePathRegistry>()->ResolvePath(aReference->path);

        LogWarning(R"(Accessing unloaded rRef: hash={} path="{}")", aReference->path.hash,
                   !resourcePathStr.empty() ? resourcePathStr.data() : "?");
    }
}

App::ResourceLogger::ArchiveInfo App::ResourceLogger::GetArchiveInfo(Red::ResourceDepot* aDepot,
                                                                     const Red::RawDiskPosition& aArchive)
{
    if (!aArchive.handle)
        return {};

    for (const auto& group : aDepot->groups)
    {
        for (const auto& archive : group.archives)
        {
            if (archive.asyncHandle == aArchive.handle)
            {
                return {group.scope, {archive.path.c_str() + group.basePath.Length()}};
            }
        }
    }

    return {};
}
