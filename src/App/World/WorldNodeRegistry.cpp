#include "WorldNodeRegistry.hpp"
#include "Red/Shared/StreamingSector.hpp"
#include "Red/Shared/WorldNodeInstance.hpp"

void App::WorldNodeRegistry::OnBootstrap()
{
    Hook<Raw::StreamingSector::PostLoad>(&OnStreamingSectorLoad);
    HookBefore<Raw::StreamingSector::Destruct>(&OnStreamingSectorDestruct);
    HookAfter<Raw::WorldNodeInstance::Initialize>(&OnNodeInstanceInitialize);
    // HookAfter<Raw::WorldNodeInstance::Attach>(&OnNodeInstanceAttach);
    // HookBefore<Raw::WorldNodeInstance::Detach>(&OnNodeInstanceDetach);
}

void App::WorldNodeRegistry::OnStreamingSectorLoad(Red::worldStreamingSector* aSector, uint64_t a2)
{
    auto instanceCount = aSector->compiled.buffer.nodeSetups.Size();
    auto nodeCount = aSector->compiled.nodes.Size();
    auto sectorHash = aSector->path.hash;

    Core::Vector<WorldNodeInstanceStaticData> staticNodeData(instanceCount);

    for (auto instanceIndex = 0; instanceIndex < instanceCount; ++instanceIndex)
    {
        auto& nodeSetup = aSector->compiled.buffer.nodeSetups[instanceIndex];
        auto nodeIndex = nodeSetup.GetNodeIndex(aSector->compiled.buffer.version);
        auto* nodeDefinition = aSector->compiled.nodes[nodeIndex].instance;

        auto& nodeData = staticNodeData[instanceIndex];
        nodeData.sectorHash = sectorHash;
        nodeData.instanceIndex = instanceIndex;
        nodeData.instanceCount = instanceCount;
        nodeData.nodeIndex = static_cast<int32_t>(nodeIndex);
        nodeData.nodeCount = nodeCount;
        nodeData.nodeType = nodeDefinition->GetType()->GetName();
        nodeData.nodeID = nodeSetup.globalNodeID;
        nodeData.proxyID = nodeSetup.proxyNodeID;
        nodeData.interior = nodeSetup.HasFlag(aSector->compiled.buffer.version, Red::worldNodeFlag::Interior);

        if (nodeDefinition->unk18.refCount)
        {
            nodeData.sourcePrefabHash = reinterpret_cast<uint64_t>(nodeDefinition->unk18.refCount);
            nodeDefinition->unk18.refCount = nullptr;
        }

        if (nodeDefinition->unk18.instance)
        {
            nodeData.debugName = *reinterpret_cast<Red::CString*>(&nodeDefinition->ref);
        }
    }

    for (auto& node : aSector->compiled.nodes)
    {
        node->ref.instance = node.instance;
        node->ref.refCount = node.refCount;
        node->unk18.instance = nullptr;
        node->unk18.refCount = nullptr;
    }

    Raw::StreamingSector::PostLoad(aSector, a2);

    std::scoped_lock _(s_nodeStaticDataLock, s_nodeInstanceDataLock);

    for (auto instanceIndex = 0; instanceIndex < instanceCount; ++instanceIndex)
    {
        auto& nodeSetup = aSector->compiled.buffer.nodeSetups[instanceIndex];
        auto nodeIndex = nodeSetup.GetNodeIndex(68);
        auto* nodeDefinition = aSector->compiled.nodes[nodeIndex].instance;
        auto& nodeData = staticNodeData[instanceIndex];

        if (nodeData.nodeID)
        {
            s_nodeRefToStaticDataMap[nodeData.nodeID] = nodeData;
        }

        if (auto communityNode = Red::Cast<Red::worldCompiledCommunityAreaNode>(nodeDefinition))
        {
            nodeData.nodeID = communityNode->sourceObjectId.hash;

            s_nodeRefToStaticDataMap[nodeData.nodeID] = nodeData;
        }
        else if (auto communityRegistryNode = Red::Cast<Red::worldCommunityRegistryNode>(nodeDefinition))
        {
            const auto& registryIndex = nodeData.nodeIndex;
            const auto communityCount = communityRegistryNode->communitiesData.Size();
            for (auto communityIndex = 0; communityIndex < communityCount; ++communityIndex)
            {
                const auto& communityItem = communityRegistryNode->communitiesData[communityIndex];
                const auto communityId = communityItem.communityId.entityId;

                s_communityStaticDataMap[communityId] = {sectorHash, registryIndex,
                                                         communityIndex, communityCount, communityId};
            }
        }
        else if (auto entityProxyNode = Red::Cast<Red::worldEntityProxyMeshNode>(nodeDefinition))
        {
            nodeData.parentID = entityProxyNode->ownerGlobalId.hash;
        }
        else if (auto meshNode = Red::Cast<Red::worldMeshNode>(nodeDefinition))
        {
            s_knownWorldResources.insert(meshNode->mesh.path);
        }
        else if (auto instancedMeshNode = Red::Cast<Red::worldInstancedMeshNode>(nodeDefinition))
        {
            auto innerNodeIndex = nodeSetup.GetInnerNodeIndex(aSector->compiled.buffer.version);

            if (innerNodeIndex < instancedMeshNode->cookedInstances.Size())
            {
                nodeData.innerIndex = innerNodeIndex;
                nodeData.innerCount = instancedMeshNode->cookedInstances.Size();

                s_knownWorldResources.insert(instancedMeshNode->cookedInstances[innerNodeIndex].mesh.path);
            }
        }
        else if (auto cookedMeshNode = Red::Cast<Red::worldCookedMeshNode>(nodeDefinition))
        {
            auto innerNodeIndex = nodeSetup.GetInnerNodeIndex(aSector->compiled.buffer.version);
            auto innerNodes = cookedMeshNode->GetInnerNodes();

            if (innerNodeIndex < innerNodes.Size())
            {
                nodeData.innerIndex = innerNodeIndex;
                nodeData.innerCount = innerNodes.Size();

                s_knownWorldResources.insert(innerNodes[innerNodeIndex].mesh.path);
            }
        }
        else if (auto cookedDecalNode = Red::Cast<Red::worldCookedStaticDecalNode>(nodeDefinition))
        {
            auto innerNodeIndex = nodeSetup.GetInnerNodeIndex(aSector->compiled.buffer.version);
            auto innerNodes = cookedDecalNode->GetInnerNodes();

            if (innerNodeIndex < innerNodes.Size())
            {
                nodeData.innerIndex = innerNodeIndex;
                nodeData.innerCount = innerNodes.Size();
            }
        }
        else if (auto cookedBendedNode = Red::Cast<Red::worldCookedBendedMeshNode>(nodeDefinition))
        {
            auto innerNodeIndex = nodeSetup.GetInnerNodeIndex(aSector->compiled.buffer.version);
            auto innerNodes = cookedBendedNode->GetInnerNodes();

            if (innerNodeIndex < innerNodes.Size())
            {
                nodeData.innerIndex = innerNodeIndex;
                nodeData.innerCount = innerNodes.Size();
            }
        }
        else if (auto cookedAcousticNode = Red::Cast<Red::worldCookedAcousticSectorNode>(nodeDefinition))
        {
            auto innerNodeIndex = nodeSetup.GetInnerNodeIndex(aSector->compiled.buffer.version);
            auto innerNodes = cookedAcousticNode->GetInnerNodes();

            if (innerNodeIndex < innerNodes.Size())
            {
                nodeData.innerIndex = innerNodeIndex;
                nodeData.innerCount = innerNodes.Size();
            }
        }
        else if (auto cookedCollisionNode = Red::Cast<Red::worldCookedCollisionNode>(nodeDefinition))
        {
            auto innerNodeIndex = nodeSetup.GetInnerNodeIndex(aSector->compiled.buffer.version);
            auto innerNodes = cookedCollisionNode->GetInnerNodes();

            if (innerNodeIndex < innerNodes.Size())
            {
                nodeData.innerIndex = innerNodeIndex;
                nodeData.innerCount = innerNodes.Size();
            }
        }
        else if (auto occluderNode = Red::Cast<Red::worldStaticOccluderMeshNode>(nodeDefinition))
        {
            s_knownWorldResources.insert(occluderNode->mesh.path);
        }
        else if (auto instancedOccluderNode = Red::Cast<Red::worldInstancedOccluderNode>(nodeDefinition))
        {
            s_knownWorldResources.insert(instancedOccluderNode->mesh.path);
        }
        else if (auto foliageNode = Red::Cast<Red::worldFoliageNode>(nodeDefinition))
        {
            s_knownWorldResources.insert(foliageNode->mesh.path);
        }
        else if (auto terrainNode = Red::Cast<Red::worldTerrainMeshNode>(nodeDefinition))
        {
            s_knownWorldResources.insert(terrainNode->meshRef.path);
        }

        s_nodeSetupToStaticDataMap[&nodeSetup] = nodeData;
        s_nodeSetupToRuntimeDataMap[&nodeSetup] = {&nodeSetup, {}, aSector->compiled.nodes[nodeIndex]};
    }

    for (auto& nodeRef : aSector->compiled.nodeRefs)
    {
        auto& nodeRefData = s_nodeRefToStaticDataMap[nodeRef];
        if (!nodeRefData.sectorHash)
        {
            nodeRefData.sectorHash = sectorHash;
        }
    }
}

void App::WorldNodeRegistry::OnStreamingSectorDestruct(Red::worldStreamingSector* aSector, uint8_t)
{
    for (auto& nodeSetup : aSector->compiled.buffer.nodeSetups)
    {
        for (const auto& watcher : s_watchers)
        {
            watcher->OnNodeStreamedOut(reinterpret_cast<uint64_t>(&nodeSetup));
        }
    }

    std::scoped_lock _(s_nodeStaticDataLock, s_nodeInstanceDataLock);

    size_t erased = 0;
    for (auto& nodeSetup : aSector->compiled.buffer.nodeSetups)
    {
        if (auto nodeInstance = s_nodeSetupToRuntimeDataMap[&nodeSetup].nodeInstance.instance)
        {
            const auto& currentNodeSetup = s_nodeInstanceToNodeSetupMap.find(nodeInstance);
            if (currentNodeSetup != s_nodeInstanceToNodeSetupMap.end() && currentNodeSetup.value() == &nodeSetup)
            {
                s_nodeInstanceToNodeSetupMap.erase(currentNodeSetup);
            }
        }

        erased += s_nodeSetupToStaticDataMap.erase(&nodeSetup);
        s_nodeSetupToRuntimeDataMap.erase(&nodeSetup);
    }

#ifndef NDEBUG
    if (erased)
    {
        LogDebug("WorldNodeRegistry: Cleaned up {} tracked nodes.", erased);
    }
#endif
}

void App::WorldNodeRegistry::OnNodeInstanceInitialize(bool& aSuccess, Red::worldINodeInstance* aNodeInstance,
                                                      Red::worldCompiledNodeInstanceSetupInfo* aNodeSetup, void*)
{
    if (!aSuccess)
    {
        return;
    }

    {
        std::unique_lock _(s_nodeInstanceDataLock);
        s_nodeSetupToRuntimeDataMap[aNodeSetup] = {aNodeSetup, Red::AsWeakHandle(aNodeInstance),
                                                   Raw::WorldNodeInstance::Node::Ref(aNodeInstance)};
        s_nodeInstanceToNodeSetupMap[aNodeInstance] = aNodeSetup;
    }

    for (const auto& watcher : s_watchers)
    {
        watcher->OnNodeStreamedIn(reinterpret_cast<uint64_t>(aNodeSetup), aNodeSetup->node, aNodeInstance, aNodeSetup);
    }
}

void App::WorldNodeRegistry::OnNodeInstanceAttach(Red::worldINodeInstance* aNodeInstance, void*)
{
    if (s_watchers.empty())
        return;

    if (auto setupInfo = GetNodeSetupInfo(aNodeInstance))
    {
        for (const auto& watcher : s_watchers)
        {
            watcher->OnNodeStreamedIn(reinterpret_cast<uint64_t>(setupInfo), setupInfo->node, aNodeInstance, setupInfo);
        }
    }
}

void App::WorldNodeRegistry::OnNodeInstanceDetach(Red::worldINodeInstance* aNodeInstance, void*)
{
    if (s_watchers.empty())
        return;

    if (auto setupInfo = GetNodeSetupInfo(aNodeInstance))
    {
        for (const auto& watcher : s_watchers)
        {
            watcher->OnNodeStreamedOut(reinterpret_cast<uint64_t>(setupInfo));
        }
    }
}

App::WorldNodeInstanceStaticData App::WorldNodeRegistry::GetNodeStaticData(Red::worldCompiledNodeInstanceSetupInfo* aNodeSetup)
{
    if (!aNodeSetup)
        return {};

    std::shared_lock _(s_nodeStaticDataLock);
    const auto& it = s_nodeSetupToStaticDataMap.find(aNodeSetup);

    if (it == s_nodeSetupToStaticDataMap.end())
        return {};

    return it.value();
}

App::WorldNodeInstanceStaticData App::WorldNodeRegistry::GetNodeStaticData(Red::NodeRef aNodeRef)
{
    if (!aNodeRef)
        return {};

    std::shared_lock _(s_nodeStaticDataLock);
    const auto& it = s_nodeRefToStaticDataMap.find(aNodeRef);

    if (it == s_nodeRefToStaticDataMap.end())
        return {};

    return it.value();
}

App::WorldNodeInstanceStaticData App::WorldNodeRegistry::GetNodeStaticData(const Red::WeakHandle<Red::worldINodeInstance>& aNode)
{
    if (!aNode)
        return {};

    std::shared_lock _(s_nodeInstanceDataLock);
    const auto& it = s_nodeInstanceToNodeSetupMap.find(aNode.instance);

    if (it == s_nodeInstanceToNodeSetupMap.end())
        return {};

    return GetNodeStaticData(it.value());
}

App::WorldNodeInstanceRuntimeData App::WorldNodeRegistry::GetNodeRuntimeData(Red::worldCompiledNodeInstanceSetupInfo* aNodeSetup)
{
    if (!aNodeSetup)
        return {};

    std::shared_lock _(s_nodeInstanceDataLock);
    const auto& it = s_nodeSetupToRuntimeDataMap.find(aNodeSetup);

    if (it == s_nodeSetupToRuntimeDataMap.end())
        return {};

    return it.value();
}

App::WorldNodeInstanceRuntimeData App::WorldNodeRegistry::GetNodeRuntimeData(
    const Red::WeakHandle<Red::worldINodeInstance>& aNode)
{
    if (!aNode)
        return {};

    std::shared_lock _(s_nodeInstanceDataLock);
    const auto& it = s_nodeInstanceToNodeSetupMap.find(aNode.instance);

    if (it == s_nodeInstanceToNodeSetupMap.end())
        return {};

    return GetNodeRuntimeData(it.value());
}

Red::worldCompiledNodeInstanceSetupInfo* App::WorldNodeRegistry::GetNodeSetupInfo(Red::worldINodeInstance* aNodeInstance)
{
    std::shared_lock _(s_nodeInstanceDataLock);
    const auto& it = s_nodeInstanceToNodeSetupMap.find(aNodeInstance);

    if (it == s_nodeInstanceToNodeSetupMap.end())
        return nullptr;

    return it.value();
}

Core::Vector<App::WorldNodeInstanceRuntimeData> App::WorldNodeRegistry::GetAllStreamedNodes()
{
    Core::Vector<WorldNodeInstanceRuntimeData> nodes;
    {
        std::shared_lock _(s_nodeInstanceDataLock);
        std::transform(s_nodeSetupToRuntimeDataMap.begin(), s_nodeSetupToRuntimeDataMap.end(),
                       std::back_inserter(nodes), [](auto& v) { return v.second; });
    }
    return nodes;
}

App::WorldCommunityStaticData App::WorldNodeRegistry::GetCommunityStaticData(uint64_t aCommunityID)
{
    if (!aCommunityID)
        return {};

    std::shared_lock _(s_nodeStaticDataLock);
    const auto& it = s_communityStaticDataMap.find(aCommunityID);

    if (it == s_communityStaticDataMap.end())
        return {};

    return it.value();
}

bool App::WorldNodeRegistry::IsWorldResource(Red::ResourcePath aPath)
{
    std::shared_lock _(s_nodeStaticDataLock);
    return s_knownWorldResources.contains(aPath);
}

void App::WorldNodeRegistry::ClearRuntimeData()
{
    {
        std::unique_lock _(s_nodeStaticDataLock);
#ifndef NDEBUG
        if (!s_nodeSetupToStaticDataMap.empty())
        {
            LogDebug("WorldNodeRegistry: Cleaned up {} tracked nodes.", s_nodeSetupToStaticDataMap.size());
        }
#endif
        s_nodeSetupToStaticDataMap.clear();
        s_communityStaticDataMap.clear();
        s_knownWorldResources.clear();
    }
    {
        std::unique_lock _(s_nodeInstanceDataLock);
        s_nodeSetupToRuntimeDataMap.clear();
        s_nodeInstanceToNodeSetupMap.clear();
    }
}

void App::WorldNodeRegistry::RegisterWatcher(App::IWorldNodeInstanceWatcher* aWatcher)
{
    s_watchers.push_back(aWatcher);
}

void App::WorldNodeRegistry::UnregisterWatcher(App::IWorldNodeInstanceWatcher* aWatcher)
{
    s_watchers.erase(std::remove(s_watchers.begin(), s_watchers.end(), aWatcher), s_watchers.end());
}

Red::Handle<Red::worldINodeInstance> App::WorldNodeRegistry::FindStreamedNodeInstance(uint64_t aNodeID)
{
    auto nativeNodeRegistry = Red::GetRuntimeSystem<Red::worldNodeInstanceRegistry>();

    Red::Handle<Red::worldINodeInstance> nodeInstance;
    Raw::WorldNodeRegistry::FindNode(nativeNodeRegistry, nodeInstance, aNodeID);

    return nodeInstance;
}
