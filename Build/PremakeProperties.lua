local pm = premake

-- Determines whether a file should be visible in the Visual Studio project tree.
-- This doesn't stop files from being compiled. That's what excludefrombuild (https://premake.github.io/docs/excludefrombuild/) is for.
pm.api.register {
    name = "visible",
    scope = "config",
    kind = "boolean"
}
