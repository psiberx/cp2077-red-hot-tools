const fs = require('fs');
const path = require('path');
const luaparse = require('luaparse');
const { lua, lauxlib, lualib, to_luastring, to_jsstring } = require('fengari');
const root = path.resolve(__dirname, '../..');
const modulePath = path.join(root, 'support/cet/libs/NPCInspectorTools.lua');
const mainPath = path.join(root, 'support/cet/modules/world/main.lua');
const inspectorPath = path.join(root, 'support/cet/modules/world/npc-inspector.lua');
for (const p of [modulePath, mainPath, inspectorPath]) {
  // CET accepts the ULL literal used by the upstream World Inspector module.
  luaparse.parse(fs.readFileSync(p, 'utf8').replace(/\b(\d+)ULL\b/g, '$1'), { luaVersion: '5.3' });
  console.log('Syntax OK:', path.relative(root, p));
}
const prelude = 'local Tools=(function()\n' + fs.readFileSync(modulePath, 'utf8') + '\nend)()\n';
function run(code) {
  const state = lauxlib.luaL_newstate();
  lualib.luaL_openlibs(state);
  if (lauxlib.luaL_dostring(state, to_luastring(code)) !== lua.LUA_OK) {
    throw new Error(to_jsstring(lua.lua_tostring(state, -1)));
  }
  return state;
}
const L = run(prelude + fs.readFileSync(path.join(__dirname, 'test_npc.lua'), 'utf8'));
const samples = [-3, -2, -1].map(i => to_jsstring(lua.lua_tostring(L, i)));
const exported = JSON.parse(samples[0]);
if (exported.npc.entityID !== '18446744073709551615' || exported.components[0].chunkMaskDecimal !== '18446744073709551615' || exported.components[2].meshPath !== 'N/A') throw new Error('JSON integrity');
if (!samples[1].includes('"Tête, ""éclair"""')) throw new Error('CSV escaping');
if (samples[2].trim().split('\n').length !== 1) throw new Error('Mesh deduplication');
const uiTest = fs.readFileSync(path.join(__dirname, 'test_npc_ui.lua'), 'utf8')
  .replace('-- NPC_MODULE_BEGIN', () => fs.readFileSync(inspectorPath, 'utf8'));
run(prelude + uiTest);
console.log('Simulated Lua tests OK');
