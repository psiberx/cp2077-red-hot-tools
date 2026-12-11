#include "Facade.hpp"
#include "App/Archives/ArchiveLoader.hpp"
#include "App/Environment.hpp"
#include "App/Scripts/ObjectRegistry.hpp"
#include "App/Scripts/ScriptLoader.hpp"
#include "App/Shared/ResourcePathRegistry.hpp"
#include "Core/Facades/Container.hpp"
#include "Red/Shared/Mesh.hpp"
#include "Red/Shared/ISerializable.hpp"

Red::CString App::Facade::GetVersion()
{
    return Project::Version.to_string().c_str();
}

void App::Facade::ReloadArchives()
{
    Core::Resolve<ArchiveLoader>()->SwapArchives(Env::ArchiveHotDir());
}

void App::Facade::ReloadResources(const Red::DynArray<Red::ResourcePath>& aPaths)
{
    Core::Resolve<ArchiveLoader>()->ReloadResources(aPaths);
}

void App::Facade::ReloadScripts()
{
    Core::Resolve<ScriptLoader>()->ReloadScripts();
}

void App::Facade::ReloadTweaks()
{
    Red::CallStatic("TweakXL", "Reload");
}

bool App::Facade::HotInstall(const Red::CString& aPath)
{
    if (aPath.Length() == 0)
        return false;

    const auto& gameDir = Env::GameDir();
    const auto absolutePath = std::filesystem::absolute(gameDir / aPath.c_str());
    const auto relativePath = std::filesystem::relative(absolutePath, gameDir);

    if (relativePath.empty() || relativePath.native().starts_with('.'))
        return false;

    std::error_code error;
    if (!std::filesystem::exists(absolutePath, error) || !std::filesystem::is_regular_file(absolutePath, error))
        return false;

    std::filesystem::copy(absolutePath, Env::ArchiveHotDir(), error);
    return true;
}

Red::CName App::Facade::GetTypeName(const Red::WeakHandle<Red::ISerializable>& aInstace)
{
    if (!aInstace)
        return {};

    return aInstace.instance->GetType()->GetName();
}

bool App::Facade::IsInstanceOf(const Red::WeakHandle<Red::ISerializable>& aInstace, Red::CName aType)
{
    return aInstace && aInstace.instance->GetType()->IsA(Red::GetType(aType));
}

uint64_t App::Facade::GetObjectHash(const Red::WeakHandle<Red::ISerializable>& aInstace)
{
    return reinterpret_cast<uint64_t>(aInstace.instance);
}

Red::Handle<Red::ISerializable> App::Facade::CloneObject(const Red::Handle<Red::ISerializable>& aInstace)
{
    return Red::CopyObject(aInstace);
}

Red::DynArray<Red::Handle<Red::IComponent>> App::Facade::GetEntityComponents(const Red::WeakHandle<Red::Entity>& aEntity)
{
    if (!aEntity)
        return {};

    return aEntity.instance->components;
}

Red::ResourceAsyncReference<> App::Facade::GetEntityTemplatePath(const Red::WeakHandle<Red::Entity>& aEntity)
{
    if (!aEntity)
        return {};

    return aEntity.instance->templatePath;
}

Red::DynArray<Red::CName> App::Facade::GetEntityVisualTags(const Red::WeakHandle<Red::Entity>& aEntity)
{
    if (!aEntity)
        return {};

    return aEntity.instance->visualTags.tags;
}

Red::CString App::Facade::GetResourcePath(uint64_t aResourceHash)
{
    auto path = Core::Resolve<ResourcePathRegistry>()->ResolvePath(aResourceHash);

    if (path.empty())
    {
        path = std::to_string(aResourceHash);
    }

    return path;
}

Red::CString App::Facade::GetReferencePath(const Red::Handle<Red::ISerializable>& aInstace, Red::CName aPropName)
{
    if (!aInstace || !aPropName)
        return {};

    auto prop = aInstace->GetType()->GetProperty(aPropName);

    if (!prop || prop->type->GetType() != Red::ERTTIType::ResourceReference)
        return {};

    auto hash = prop->GetValuePtr<Red::ResourceReference<>>(aInstace)->path;

    if (!hash)
        return {};

    auto path = Core::Resolve<ResourcePathRegistry>()->ResolvePath(hash);

    if (path.empty())
    {
        path = std::to_string(hash);
    }

    return path;
}

uint64_t App::Facade::GetCRUIDHash(Red::CRUID aValue)
{
    return aValue.unk00;
}

uint64_t App::Facade::GetComponentSourceHash(const Red::Handle<Red::IComponent>& aComponent)
{
    return aComponent->appearancePath.hash;
}

Red::CName App::Facade::GetComponentSourceDefinition(const Red::Handle<Red::IComponent>& aComponent)
{
    return aComponent->appearanceName;
}

Red::DynArray<Red::CName> App::Facade::GetComponentAppearances(const Red::Handle<Red::IComponent>& aComponent)
{
    Red::DynArray<Red::CName> result;
    Red::Handle<Red::CMesh> mesh;

    if (auto meshComponent = Red::Cast<Red::entMeshComponent>(aComponent))
    {
        mesh = *reinterpret_cast<Red::Handle<Red::CMesh>*>(&meshComponent->unk158);
    }
    else if (auto skinnedComponent = Red::Cast<Red::entSkinnedMeshComponent>(aComponent))
    {
        mesh = skinnedComponent->meshHandle;
    }
    else if (auto morphComponent = Red::Cast<Red::entMorphTargetSkinnedMeshComponent>(aComponent))
    {
        if (morphComponent->meshHandle && morphComponent->meshHandle->baseMesh.token)
        {
            mesh = morphComponent->meshHandle->baseMesh.token->resource;
        }
    }

    if (mesh)
    {
        result.Reserve(mesh->appearances.Size());

        for (const auto& appearance : mesh->appearances)
        {
            result.PushBack(appearance->name);
        }
    }

    return result;
}

void App::Facade::LoadComponentAppearance(const Red::Handle<Red::IComponent>& aComponent,
                                          Red::Optional<bool, true> aRefresh, Red::Optional<bool, false> aWait)
{
    if (!aComponent->owner || !Red::IsInstanceOf<Red::IVisualComponent>(aComponent))
    {
        return;
    }

    Red::JobQueue jobQueue;
    Raw::MeshComponent::LoadResource(aComponent, jobQueue);

    if (aRefresh)
    {
        jobQueue.Dispatch([componentWeak = Red::ToWeakHandle(aComponent)] {
            if (auto component = componentWeak.Lock())
            {
                if (component->owner)
                {
                    Raw::MeshComponent::RefreshAppearance(component);
                }
            }
        });
    }

    if (aWait)
    {
        Red::WaitForQueue(jobQueue, std::chrono::milliseconds(5000));
    }
}

Red::DynArray<Red::WeakHandle<Red::ISerializable>> App::Facade::GetAllHandles()
{
    Red::DynArray<Red::WeakHandle<Red::ISerializable>> result;
    Core::Resolve<ObjectRegistry>()->CollectSerializables(result);

    return result;
}
