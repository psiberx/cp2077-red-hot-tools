#include "ScriptBundle.hpp"
#include "Red/FileManager.hpp"

Red::ScriptBundle::ScriptBundle()
{
    using func_t = void (*)(ScriptBundle*);
    static UniversalRelocFunc<func_t> func(AddressLib::ScriptBundle_ctor);
    func(this);
}

Red::ScriptBundle::~ScriptBundle()
{
    using func_t = void (*)(ScriptBundle*);
    static UniversalRelocFunc<func_t> func(AddressLib::ScriptBundle_dtor);
    func(this);
}

bool Red::ScriptBundle::Read(const CString& aPath)
{
    auto file = FileManager::Get()->CreateFileReader(aPath, 1);

    if (!file)
    {
        return false;
    }

    using func_t = bool (*)(ScriptBundle*, IFile*);
    static UniversalRelocFunc<func_t> func(AddressLib::ScriptBundle_Read);
    return func(this, file);
}

Red::DynArray<Red::ScriptDefinition*> Red::ScriptBundle::Collect(bool aDeep) const
{
    using func_t = void (*)(const ScriptBundle*, DynArray<ScriptDefinition*>&, bool);
    static UniversalRelocFunc<func_t> func(AddressLib::ScriptBundle_Collect);

    DynArray<ScriptDefinition*> definitions;
    func(this, definitions, aDeep);

    return definitions;
}
