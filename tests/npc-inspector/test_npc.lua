local rows = {
    {index=1,name='Tête, "éclair"',className='entMeshComponent',meshPath='base\\characters\\tête.mesh',meshAppearance='défaut',chunkMask='18446744073709551615',category='Body Components'},
    {index=2,name='Coat',className='entMeshComponent',meshPath='base\\characters\\tête.mesh',meshAppearance='blue',chunkMask='0',category='Clothing'},
    {index=3,name='Animator',className='animComponent',chunkMask=nil,category='Animations'},
}
local npc = {name='PNJ épreuve',className='NPCPuppet',entityID='18446744073709551615',recordID='Character.prevention_dogtown_saratoga_ma',appearance='gang__kurtz_army_ma__prevention__lvl1_01',componentCount=3}
assert(Tools.chunkHex(rows[1].chunkMask) == '0xFFFFFFFFFFFFFFFF')
assert(Tools.chunkDecimal(rows[1].chunkMask) == '18446744073709551615')
assert(#Tools.filtered(rows,'Meshes Only','') == 2)
assert(#Tools.filtered(rows,'Clothing Only','') == 1, 'clothing count='..#Tools.filtered(rows,'Clothing Only',''))
assert(#Tools.filtered(rows,'Non-zero Chunk Mask','') == 1, 'nonzero count='..#Tools.filtered(rows,'Non-zero Chunk Mask',''))
assert(#Tools.filtered(rows,'Zero Chunk Mask','') == 1, 'zero count='..#Tools.filtered(rows,'Zero Chunk Mask',''))
assert(#Tools.filtered(rows,'All Components','TÊTE') == 2, 'accent search count='..#Tools.filtered(rows,'All Components','TÊTE'))
assert(#Tools.filtered(rows,'All Components','COAT') == 1)
assert(Tools.json(Tools.document({},{})):find('"components":%[%]'))
local doc = Tools.json(Tools.document(npc,rows))
assert(doc:find('"entityID":"18446744073709551615"',1,true))
assert(doc:find('"chunkMaskDecimal":"18446744073709551615"',1,true))
assert(doc:find('base\\\\characters\\\\tête.mesh',1,true))
local csv = Tools.csv(rows)
assert(csv:find('"Tête, ""éclair"""',1,true))
local mesh = Tools.meshList(rows)
assert(mesh == 'base\\characters\\tête.mesh\n')
assert(Tools.json(Tools.wolvenkit(npc,{})):find('"resources":%[%]'))
return doc, csv, mesh
