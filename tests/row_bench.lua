local m=manager.machine
local mem=m.devices[":maincpu"].spaces["program"]
local function get(i) return mem:read_u32(0xf0000+4*i) end
for i=1,3200 do
    if get(0)==0x57363843 then
        if get(160)==0x524f5753 then
            local file=assert(io.open("ticks.txt","w"))
            for j=161,169 do file:write(get(j)," ") end
            file:close()
        end
        break
    end
    emu.wait(0.05)
end
m:exit()
