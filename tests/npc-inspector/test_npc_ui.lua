local sessionEnd
local GameSession = {OnEnd = function(callback) sessionEnd = callback end}
local function require(name)
    if name == 'libs/GameSession' then return GameSession end
    if name == 'libs/NPCInspectorTools' then return Tools end
    error('Unexpected module: ' .. name)
end

local selected
local player = {}
GetPlayer = function() return player end
IsDefined = function(value) return value ~= nil end
Game = {GetTargetingSystem = function()
    return {GetLookAtObject = function() return selected end}
end}
RedHotTools = {
    GetResourcePath = function() return 'base\\characters\\npc.mesh' end,
    GetEntityTemplatePath = function() return {hash = '123'} end,
}
local childDepth = 0
local clicked
ImGuiTreeNodeFlags = {SpanFullWidth = 1}
ImGui = {
    Button = function(label) return clicked == label end,
    SameLine = function() end,
    Text = function() end,
    TextWrapped = function() end,
    Separator = function() end,
    Combo = function() return 0, false end,
    InputTextWithHint = function(_, _, value) return value, false end,
    BeginChild = function() childDepth = childDepth + 1 end,
    EndChild = function() childDepth = childDepth - 1 end,
    TreeNodeEx = function() return false end,
}

-- Reproduce CET's require: the module chunk receives no varargs.
local inspectorFactory = (function()
-- NPC_MODULE_BEGIN
end)()
assert(type(inspectorFactory) == 'function')
local inspector = inspectorFactory('modules/world')
assert(inspector.exportDir == 'modules/world/../../Exports')
inspector.initialize()
assert(type(sessionEnd) == 'function')
inspector.inspectTargeted()
assert(inspector.snapshot == nil and inspector.message:find('No entity targeted'))
inspector.draw(1)
assert(childDepth == 0)

local component = {
    mesh = {hash = '100'}, meshAppearance = 'default', chunkMask = '18446744073709551615',
    GetName = function() return 'head' end,
    GetClassName = function() return 'entMeshComponent' end,
    IsEnabled = function() return true end,
}
selected = {
    GetComponents = function() return {component} end,
    GetRecordID = function() return 'Character.test' end,
    GetDisplayName = function() return 'Test NPC' end,
    GetClassName = function() return 'NPCPuppet' end,
    GetEntityID = function() return {hash = '18446744073709551615'} end,
    GetCurrentAppearanceName = function() return 'default' end,
}
inspector.inspectTargeted()
assert(inspector.snapshot.recordID == 'Character.test')
assert(inspector.snapshot.componentCount == 1)
assert(inspector.snapshot.components[1].meshPath == 'base\\characters\\npc.mesh')
selected = nil
inspector.inspectTargeted()
assert(inspector.snapshot ~= nil, 'selection should persist when looking away')
clicked = 'Export JSON'
local oldOpen = io.open
io.open = function() return nil, 'permission denied' end
inspector.draw(1)
io.open = oldOpen
clicked = nil
assert(inspector.message:find('permission denied'))
assert(childDepth == 0)
ImGui.TreeNodeEx = function() error('simulated render failure') end
inspector.draw(1)
assert(childDepth == 0, 'BeginChild and EndChild must remain balanced')
assert(inspector.lastError:find('simulated render failure'))
sessionEnd()
assert(inspector.snapshot == nil)
return true
