require("vstudio")

local pm = premake
local visualStudioModule = pm.vstudio.vc2010

premake.override(visualStudioModule, "generatedFile", function(base, cfg, file)
    base(cfg, file)

    for _, fileConfig in pairs(file.configs or {}) do
        if fileConfig.visible == false then
            visualStudioModule.element("Visible", nil, "false")
        end

        break
    end
end)
