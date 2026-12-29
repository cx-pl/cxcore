# Metadata fragments share the native-only core descriptor in cxmodule.c.
function ConvertTo-CoreMetadataFragment([string] $Metadata) {
    $pattern = '(?s)#if !defined\(CX_MODULE_METADATA_FORMAT_VERSION\).*?CX_CXCORE_API\s+const\s+struct\s+cx_module_info\s*\*\s*__cx_module_info_CXCORE\(void\)\s*\{[^{}]*\}'
    if (![regex]::IsMatch($Metadata, $pattern)) {
        throw 'Generated core metadata has no recognizable module descriptor section.'
    }
    return [regex]::Replace($Metadata, $pattern, '')
}
