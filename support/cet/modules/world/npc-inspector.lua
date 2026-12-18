-- CET's require does not pass the module name as a vararg. The caller supplies
-- its path explicitly so export paths do not depend on require internals.
return function(modulePath)
    assert(type(modulePath) == 'string' and modulePath ~= '', 'NPC Inspector module path is required')

local GameSession = require('libs/GameSession')
local Tools = require('libs/NPCInspectorTools')

local inspector = {
    snapshot = nil,
    filter = Tools.filters[1],
    search = '',
    expandState = nil,
    exportDir = modulePath .. '/../../Exports',
    message = '',
    lastError = nil,
}

local function report(message)
    if inspector.lastError ~= message then
        inspector.lastError = message
        print('[RedHotTools][NPC Inspector] ' .. message)
    end
end

local function try(callback)
    local ok, result = pcall(callback)
    return ok and result or nil
end

local function asString(value)
    if value == nil then return nil end
    local unwrapped = try(function() return value.value end)
    return tostring(unwrapped ~= nil and unwrapped or value)
end

local function collect(entity)
    local components = try(function() return entity:GetComponents() end) or {}
    local rows = {}
    for index, component in ipairs(components) do
        local meshPath = try(function()
            if component.mesh and component.mesh.hash then
                return RedHotTools.GetResourcePath(component.mesh.hash)
            end
        end)
        local row = {
            index = index,
            name = asString(try(function() return component:GetName() end)),
            className = asString(try(function() return component:GetClassName() end)),
            meshPath = asString(meshPath),
            meshAppearance = asString(try(function() return component.meshAppearance end)),
            chunkMask = asString(try(function() return component.chunkMask end)),
            state = asString(try(function() return component:IsEnabled() end)),
            materials = asString(try(function() return component.materials end)),
            localTransform = asString(try(function() return component.localTransform end)),
            associatedResources = asString(try(function() return component.morphResource end)),
        }
        row.category = Tools.category(row)
        rows[#rows + 1] = row
    end

    local recordID = try(function() return entity:GetRecordID() end)
    return {
        entity = entity,
        name = asString(try(function() return entity:GetDisplayName() end)) or asString(recordID),
        className = asString(try(function() return entity:GetClassName() end)),
        entityID = asString(try(function() return entity:GetEntityID().hash end)),
        recordID = asString(recordID),
        appearance = asString(try(function() return entity:GetCurrentAppearanceName() end)),
        entityTemplatePath = asString(try(function()
            return RedHotTools.GetResourcePath(RedHotTools.GetEntityTemplatePath(entity).hash)
        end)),
        componentCount = #components,
        components = rows,
    }
end

function inspector.initialize()
    GameSession.OnEnd(function()
        inspector.snapshot = nil
        inspector.message = ''
    end)
end

function inspector.inspectTargeted()
    local player = try(function() return GetPlayer() end)
    if not IsDefined(player) then
        inspector.message = 'No player available'
        return
    end
    local entity = try(function() return Game.GetTargetingSystem():GetLookAtObject(player) end)
    if not IsDefined(entity) then
        inspector.message = 'No entity targeted; previous selection retained'
        return
    end
    inspector.snapshot = collect(entity)
    inspector.message = ''
end

local function copy(value)
    local ok, err = pcall(ImGui.SetClipboardText, Tools.value(value))
    if not ok then report('clipboard: ' .. tostring(err)) end
end

local function exportData(kind, rows)
    local snapshot = inspector.snapshot
    if not snapshot then
        inspector.message = 'Select an NPC before exporting'
        return
    end

    local content
    if kind == 'CSV' then content = Tools.csv(rows)
    elseif kind == 'TXT' then content = Tools.txt(snapshot, rows)
    elseif kind == 'Mesh List' then content = Tools.meshList(rows)
    elseif kind == 'WolvenKit' then content = Tools.json(Tools.wolvenkit(snapshot, rows))
    else content = Tools.json(Tools.document(snapshot, rows)) end

    local base = Tools.value(snapshot.recordID):gsub('[^%w_%-]', '_'):sub(1, 80)
    if base == '' or base == 'N_A' then base = 'NPC' end
    local suffix = kind:gsub('[^%w]', '_'):lower()
    local extension = kind == 'CSV' and 'csv' or ((kind == 'TXT' or kind == 'Mesh List') and 'txt' or 'json')
    local root = inspector.exportDir:gsub('[/\\]+$', '')
    local stamp = os.date('%Y%m%d_%H%M%S')
    for i = 0, 999 do
        local extra = i == 0 and '' or '_' .. i
        local path = ('%s/%s_%s_%s%s.%s'):format(root, base, stamp, suffix, extra, extension)
        local existing = io.open(path, 'rb')
        if existing then
            existing:close()
        else
            local file, err = io.open(path, 'wb')
            if not file then error(err) end
            local result, writeError = file:write(content)
            local closed, closeError = file:close()
            if not result then error(writeError) end
            if not closed then error(closeError) end
            inspector.message = 'Export saved: ' .. path
            print('[RedHotTools][Export] ' .. inspector.message)
            return
        end
    end
    error('No free export filename')
end

local function safeExport(kind, rows)
    local ok, err = pcall(exportData, kind, rows)
    if not ok then
        inspector.message = 'Export failed: ' .. tostring(err)
        report(inspector.message)
    end
end

local function drawComponent(snapshot, component)
    local index = component.index
    local label = ('%03d | %s | %s##npc%d'):format(index, Tools.value(component.className), Tools.value(component.name), index)
    if inspector.expandState ~= nil then ImGui.SetNextItemOpen(inspector.expandState) end
    if not ImGui.TreeNodeEx(label, ImGuiTreeNodeFlags.SpanFullWidth) then return end

    local ok, err = pcall(function()
        ImGui.TextWrapped('Index: ' .. index .. ' | Name: ' .. Tools.value(component.name) .. ' | Class: ' .. Tools.value(component.className))
        ImGui.TextWrapped('Mesh Resource Path: ' .. Tools.value(component.meshPath))
        ImGui.TextWrapped('Mesh Appearance: ' .. Tools.value(component.meshAppearance))
        ImGui.Text('Chunk Mask decimal: ' .. Tools.chunkDecimal(component.chunkMask))
        ImGui.Text('Chunk Mask hexadecimal: ' .. Tools.chunkHex(component.chunkMask))
        ImGui.Text('State: ' .. Tools.value(component.state))
        ImGui.TextWrapped('Materials: ' .. Tools.value(component.materials))
        ImGui.TextWrapped('Local Transform: ' .. Tools.value(component.localTransform))
        ImGui.TextWrapped('Associated Resources: ' .. Tools.value(component.associatedResources))
        if ImGui.Button('Copy Component Name##' .. index) then copy(component.name) end
        ImGui.SameLine(); if ImGui.Button('Copy Mesh Path##' .. index) then copy(component.meshPath) end
        ImGui.SameLine(); if ImGui.Button('Copy Mesh Appearance##' .. index) then copy(component.meshAppearance) end
        if ImGui.Button('Copy Chunk Mask##' .. index) then copy(Tools.chunkDecimal(component.chunkMask)) end
        ImGui.SameLine(); if ImGui.Button('Copy Component Data##' .. index) then
            copy(Tools.json(Tools.document(snapshot, {component}).components[1]))
        end
    end)
    ImGui.TreePop()
    if not ok then report('component render: ' .. tostring(err)) end
end

function inspector.draw(scale)
    local snapshot = inspector.snapshot
    if snapshot then
        local ok, defined = pcall(IsDefined, snapshot.entity)
        if not ok or not defined then
            inspector.snapshot = nil
            inspector.message = 'Selected entity no longer exists'
            snapshot = nil
        end
    end

    ImGui.Text('NPC IDENTIFICATION')
    if ImGui.Button('Inspect Targeted NPC') then inspector.inspectTargeted() end
    ImGui.SameLine()
    if ImGui.Button('Refresh') and inspector.snapshot then
        inspector.snapshot = collect(inspector.snapshot.entity)
    end
    ImGui.SameLine()
    if ImGui.Button('Clear') then inspector.snapshot = nil; inspector.message = '' end
    snapshot = inspector.snapshot
    if snapshot then
        ImGui.TextWrapped('Name: ' .. Tools.value(snapshot.name))
        ImGui.TextWrapped('Class: ' .. Tools.value(snapshot.className))
        ImGui.TextWrapped('EntityID: ' .. Tools.value(snapshot.entityID))
        ImGui.TextWrapped('RecordID: ' .. Tools.value(snapshot.recordID))
        ImGui.TextWrapped('Appearance: ' .. Tools.value(snapshot.appearance))
        ImGui.Text(('Components: %d'):format(snapshot.componentCount))
        if ImGui.Button('Copy EntityID') then copy(snapshot.entityID) end
        ImGui.SameLine(); if ImGui.Button('Copy RecordID') then copy(snapshot.recordID) end
        ImGui.SameLine(); if ImGui.Button('Copy Appearance') then copy(snapshot.appearance) end
    else
        ImGui.TextWrapped('Aim at an NPC, then choose Inspect Targeted NPC.')
    end

    ImGui.Separator()
    ImGui.Text('FILTERS AND SEARCH')
    local filterIndex = 1
    for i, label in ipairs(Tools.filters) do
        if label == inspector.filter then filterIndex = i; break end
    end
    local nextIndex, changed = ImGui.Combo('Component Filter', filterIndex - 1, Tools.filters, #Tools.filters)
    if changed then inspector.filter = Tools.filters[nextIndex + 1] end
    local search, searchChanged = ImGui.InputTextWithHint('##NPCSearch', 'Name, class, mesh path, appearance', inspector.search, 256)
    if searchChanged then inspector.search = search end
    ImGui.SameLine(); if ImGui.Button('Clear Search') then inspector.search = '' end
    local rows = snapshot and Tools.filtered(snapshot.components, inspector.filter, inspector.search) or {}
    ImGui.Text(('Matching components: %d / %d'):format(#rows, snapshot and snapshot.componentCount or 0))

    ImGui.Separator()
    ImGui.Text('COMPONENT LIST')
    if ImGui.Button('Expand All') then inspector.expandState = true end
    ImGui.SameLine(); if ImGui.Button('Collapse All') then inspector.expandState = false end
    ImGui.BeginChild('##RHT:NPCInspector:Components', 0, 240 * scale)
    local ok, err = pcall(function()
        for _, component in ipairs(rows) do drawComponent(snapshot, component) end
    end)
    ImGui.EndChild()
    if not ok then report('component list: ' .. tostring(err)) end
    inspector.expandState = nil

    ImGui.Separator()
    ImGui.Text('DATA EXPORT')
    local dir, dirChanged = ImGui.InputTextWithHint('##NPCExportDir', 'Existing writable directory', inspector.exportDir, 512)
    if dirChanged then inspector.exportDir = dir end
    if ImGui.Button('Copy All') and snapshot then copy(Tools.json(Tools.document(snapshot, snapshot.components))) end
    ImGui.SameLine(); if ImGui.Button('Copy Filtered Components') then
        copy(Tools.json(Tools.document(snapshot or {}, rows).components))
    end
    if ImGui.Button('Export JSON') then safeExport('JSON', snapshot and snapshot.components or {}) end
    ImGui.SameLine(); if ImGui.Button('Export Filtered JSON') then safeExport('Filtered JSON', rows) end
    ImGui.SameLine(); if ImGui.Button('Export CSV') then safeExport('CSV', rows) end
    ImGui.SameLine(); if ImGui.Button('Export TXT') then safeExport('TXT', rows) end
    if ImGui.Button('Export Mesh List') then safeExport('Mesh List', rows) end
    ImGui.SameLine(); if ImGui.Button('Export for WolvenKit') then
        safeExport('WolvenKit', snapshot and snapshot.components or {})
    end
    if inspector.message ~= '' then ImGui.TextWrapped(inspector.message) end
end

return inspector
end
