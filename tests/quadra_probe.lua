-- Read-only boot diagnostics. Record the actual video device and low-memory
-- globals even when the ROM never hands control to the boot blocks.
local m=manager.machine
local cpu=m.devices[":maincpu"]
local mem=cpu.spaces["program"]
local function read(a) return mem:read_u32(a) end
local old=-1
for tick=1,3000 do
    emu.wait(0.02)
    local mark=read(0xf0000)
    if mark~=old or tick%250==0 or (mark==0x5736384c and tick%5==0) then
        if tick>1000 then
            local sp=cpu.state["A7"].value
            print(string.format("SR=%04x sp=%08x stk=%08x %08x %08x DAFB=%x,%x,%x,%x,%x",cpu.state["SR"].value,sp,
                read(sp),read(sp+4),read(sp+8),read(0xf9800000),read(0xf9800004),read(0xf9800008),read(0xf9800010),read(0xf9800220)))
        end
        print(string.format("t=%.2f PC=%08x boot=%08x read=%04x ScrnBase=%08x MemTop=%08x BufPtr=%08x ticks=%d",
          m.time:as_double(),cpu.state["PC"].value,mark,mem:read_u16(0xf0004),
          read(0x824),read(0x108),read(0x10c),read(0x16a)))
        io.flush()
        old=mark
    end
    if mark==0x57363843 then emu.wait(1) break end
end
for name,screen in pairs(m.screens) do
    print(name,screen.width,screen.height)
    screen:snapshot("quadra.png")
end
m:exit()
