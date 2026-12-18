local M = {}

local function value(v)
    if v == nil or v == '' then return 'N/A' end
    return tostring(v)
end
M.value = value
local upper = {'À','Á','Â','Ã','Ä','Å','Æ','Ç','È','É','Ê','Ë','Ì','Í','Î','Ï','Ñ','Ò','Ó','Ô','Õ','Ö','Ù','Ú','Û','Ü','Ý','Ÿ','Œ'}
local lower = {'à','á','â','ã','ä','å','æ','ç','è','é','ê','ë','ì','í','î','ï','ñ','ò','ó','ô','õ','ö','ù','ú','û','ü','ý','ÿ','œ'}
local function fold(s)
    s = tostring(s or ''):lower()
    for i, from in ipairs(upper) do s = s:gsub(from, lower[i]) end
    return s
end
M.fold = fold

function M.chunkDecimal(v)
    local s = value(v):gsub('[uUlL]+$', '')
    if s:match('^%d+$') then return s end
    return value(v)
end

function M.chunkHex(v)
    local dec = M.chunkDecimal(v)
    if not dec:match('^%d+$') then return 'N/A' end
    local digits = '0123456789ABCDEF'
    local out = ''
    repeat
        local carry, nextDec = 0, ''
        for i = 1, #dec do
            local n = carry * 10 + tonumber(dec:sub(i, i))
            local q = math.floor(n / 16)
            carry = n % 16
            if #nextDec > 0 or q > 0 then nextDec = nextDec .. q end
        end
        out = digits:sub(carry + 1, carry + 1) .. out
        dec = nextDec == '' and '0' or nextDec
    until dec == '0'
    return '0x' .. out
end

function M.category(c)
    local s = fold(value(c.name) .. ' ' .. value(c.className) .. ' ' .. value(c.meshPath))
    if s:find('cloth') or s:find('garment') or s:find('outfit') or s:find('apparel') then return 'Clothing' end
    if s:find('body') or s:find('head') or s:find('face') or s:find('skin') or s:find('hair') then return 'Body Components' end
    if s:find('accessor') or s:find('jewel') or s:find('glasses') or s:find('hat') then return 'Accessories' end
    if s:find('anim') or s:find('rig') then return 'Animations' end
    if s:find('effect') or s:find('particle') or s:find('vfx') then return 'Effects' end
    if c.meshPath and c.meshPath ~= 'N/A' then return 'Meshes Only' end
    return 'Other'
end

M.filters = {'All Components','Meshes Only','Clothing Only','Body Components','Accessories','Animations','Effects','Non-zero Chunk Mask','Zero Chunk Mask'}

function M.filtered(rows, filter, search)
    local out = {}
    local q = fold(search or '')
    for _, c in ipairs(rows or {}) do
        local category = c.category or M.category(c)
        local dec = M.chunkDecimal(c.chunkMask)
        local match = filter == 'All Components' or filter == category or
            (filter == 'Meshes Only' and c.meshPath ~= nil and c.meshPath ~= '' and c.meshPath ~= 'N/A') or
            (filter == 'Clothing Only' and category == 'Clothing') or
            (filter == 'Non-zero Chunk Mask' and dec:match('^%d+$') and dec:match('[1-9]')) or
            (filter == 'Zero Chunk Mask' and dec:match('^0+$'))
        local haystack = fold(value(c.name)..' '..value(c.className)..' '..value(c.meshPath)..' '..value(c.meshAppearance))
        if match and (q == '' or haystack:find(q, 1, true)) then out[#out + 1] = c end
    end
    return out
end

local arrayMeta = {}
local function array(t) return setmetatable(t, arrayMeta) end
local function escape(s)
    return value(s):gsub('[%z\1-\31\\"]', function(c)
        if c == '\\' then return '\\\\' end
        if c == '"' then return '\\"' end
        if c == '\n' then return '\\n' end
        if c == '\r' then return '\\r' end
        if c == '\t' then return '\\t' end
        return ('\\u%04X'):format(c:byte())
    end)
end
local function encode(v)
    if type(v) == 'table' then
        local isArray = (#v > 0 or getmetatable(v) == arrayMeta)
        local parts = {}
        if isArray then for _, item in ipairs(v) do parts[#parts+1] = encode(item) end
        else for k, item in pairs(v) do parts[#parts+1] = '"'..escape(k)..'":'..encode(item) end end
        return (isArray and '[' or '{')..table.concat(parts, ',')..(isArray and ']' or '}')
    end
    if type(v) == 'number' then return tostring(v) end
    if type(v) == 'boolean' then return tostring(v) end
    return '"'..escape(v)..'"'
end
M.json = encode

function M.document(npc, rows)
    local components = array({})
    for _, c in ipairs(rows or {}) do
        components[#components+1] = {
            index = c.index, name = value(c.name), class = value(c.className),
            meshPath = value(c.meshPath), meshAppearance = value(c.meshAppearance),
            chunkMaskDecimal = M.chunkDecimal(c.chunkMask), chunkMaskHex = M.chunkHex(c.chunkMask),
            category = c.category or M.category(c), state = value(c.state),
            materials = value(c.materials), localTransform = value(c.localTransform),
            associatedResources = value(c.associatedResources),
        }
    end
    return {schemaVersion=1,gameVersion='2.51',modBuild='07',npc={
        name=value(npc.name),class=value(npc.className),entityID=value(npc.entityID),
        recordID=value(npc.recordID),appearance=value(npc.appearance),
        entityTemplatePath=value(npc.entityTemplatePath),componentCount=npc.componentCount or 0,
    },components=components}
end

local function csvCell(v)
    local s = value(v)
    return '"'..s:gsub('"','""')..'"'
end
function M.csv(rows)
    local lines = {'Index,ComponentName,ComponentClass,Category,MeshPath,MeshAppearance,ChunkMaskDecimal,ChunkMaskHex'}
    for _, c in ipairs(rows or {}) do
        lines[#lines+1] = table.concat({csvCell(c.index),csvCell(c.name),csvCell(c.className),csvCell(c.category or M.category(c)),csvCell(c.meshPath),csvCell(c.meshAppearance),csvCell(M.chunkDecimal(c.chunkMask)),csvCell(M.chunkHex(c.chunkMask))}, ',')
    end
    return table.concat(lines, '\n')..'\n'
end
function M.meshList(rows)
    local seen, paths = {}, {}
    for _, c in ipairs(rows or {}) do
        local p = c.meshPath
        if p and p ~= '' and p ~= 'N/A' and not seen[p:lower()] then seen[p:lower()] = true; paths[#paths+1] = p end
    end
    table.sort(paths)
    return table.concat(paths, '\n')..(#paths > 0 and '\n' or '')
end
function M.txt(npc, rows)
    local lines = {'NPC: '..value(npc.name),'RecordID: '..value(npc.recordID),'Appearance: '..value(npc.appearance),'Components: '..tostring(#rows)}
    for _, c in ipairs(rows) do lines[#lines+1] = table.concat({value(c.index),value(c.name),value(c.className),value(c.meshPath),value(c.meshAppearance),M.chunkDecimal(c.chunkMask)},' | ') end
    return table.concat(lines,'\n')..'\n'
end
function M.wolvenkit(npc, rows)
    local resources, seen, instances = array({}), {}, array({})
    for _, c in ipairs(rows) do
        local p = c.meshPath
        if p and p ~= 'N/A' and p ~= '' and not seen[p:lower()] then seen[p:lower()] = true; resources[#resources+1] = p end
        instances[#instances+1] = {index=c.index,name=value(c.name),category=c.category or M.category(c),meshPath=value(p),meshAppearance=value(c.meshAppearance),chunkMaskDecimal=M.chunkDecimal(c.chunkMask),materials=value(c.materials)}
    end
    return {schemaVersion=1,purpose='WolvenKit resource discovery manifest; not a native import format',entityTemplatePath=value(npc.entityTemplatePath),appearance=value(npc.appearance),resources=resources,components=instances}
end
return M
