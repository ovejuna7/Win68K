local m=manager.machine
local space=m.devices[":maincpu"].spaces["program"]
local function get(i) return space:read_u32(0xf0000+4*i) end
for i=1,4400 do
    if get(0)==0x57363843 then
        local file=assert(io.open("probe.txt","w"))
        for j=176,189 do file:write(get(j)," ") end
        file:close()
        break
    end
    emu.wait(0.05)
end
m:exit()
