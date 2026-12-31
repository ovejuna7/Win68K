-- Observe a cold boot. Input goes through MAME's emulated keyboard only.
local machine = manager.machine
local cpu = machine.devices[":maincpu"]
local mem = cpu.spaces["program"]
local screen = machine.screens[":screen"]
local status = 0xf0000

local function await_value(offset, value, seconds)
    for i = 1, seconds*10 do
        if mem:read_u32(status + offset) == value then return end
        emu.wait(0.1)
    end
    error(string.format("timeout: stage=%08x read=%04x count=%d pc=%08x",
        mem:read_u32(status), mem:read_u16(status+4),
        mem:read_u32(status+8), cpu.state["PC"].value))
end

await_value(0, 0x57363843, 55)
assert(mem:read_u32(status+48) == 100, "expected 100% mouse speed on Counter floppy")
assert(mem:read_u16(status+4) == 0 and mem:read_u32(status+8) == 0)
assert(mem:read_u32(0x100004) == 0x5736384b)
local base = mem:read_u32(status+12)
assert(base == mem:read_u32(0x824) and base == 0xfee08040)
print(string.format("Win68K cold boot at %.2f s, ScrnBase=%08x",machine.time:as_double(),base))
emu.wait(0.25)
screen:snapshot("start.png")
for i = 1, 3 do
    machine.natkeyboard:post(" ")
    await_value(8, i, 3)
    emu.wait(0.5)
end
assert(mem:read_u32(status+8) == 3)
screen:snapshot("counter.png")
local frame = {}
for y = 0, 341 do
    local row = {}
    for x = 0, 63 do row[x+1] = string.char(mem:read_u8(base+64*y+x)) end
    frame[y+1]=table.concat(row)
end
print("Counter reached 3 via three ADB Space presses")
-- Monitor the visible title while Return changes the number. Sample in
-- guest time from the ROM KeyMap transition to the completed presentation.
local sample=base+154*64+40
local function increment(value)
    local before=mem:read_u32(sample)
    local start
    machine.natkeyboard:post("\r")
    for i=1,1200 do
        emu.wait(0.001)
        local t=machine.time:as_double()
        if not start and mem:read_u8(0x178)&16~=0 then start=t end
        assert(mem:read_u32(sample)==before, "title flashed")
        if mem:read_u32(status+8)==value then
            local bytes=mem:read_u32(status+16)
            assert(bytes>0 and bytes<=63,"excess digit damage")
            print(string.format("Return to %d: %.1f ms, %d video bytes, title stable",
                value,(t-start)*1000,bytes))
            emu.wait(0.4)
            return
        end
    end
    error("missed Return")
end

-- Drive the actual ADB mouse through MAME. The ROM accelerates large
-- deltas. Slow to single counts near the target to hit it precisely.
local ports=machine.ioport.ports
local mx=ports[":macadb:MOUSE1"].fields["Mouse X"]
local my=ports[":macadb:MOUSE2"].fields["Mouse Y"]
local button=ports[":macadb:MOUSE0"].fields["Mouse Button 0"]
local ax,ay=0,0
local function step(d)
    local n=math.abs(d)
    return (d<0 and -1 or 1)*(n>=60 and 14 or n>=20 and 5 or math.min(2,n))
end
local function move(x,y)
    for i=1,105 do
        local pos=mem:read_u32(0x830)
        local dx,dy=x-(pos&65535),y-(pos>>16)
        if dx==0 and dy==0 then
            await_value(24,pos,2)
            emu.wait(0.12)
            return
        end
        ax,ay=(ax+step(dx))&255,(ay+step(dy))&255
        mx:set_value(ax)
        my:set_value(ay)
        emu.wait(0.075)
    end
    error(string.format("cannot reach mouse target %d,%d",x,y))
end
local function click(value,expected)
    button:set_value(value)
    await_value(20,expected,2)
    emu.wait(0.12)
end
local function mouse_test()
    move(313,233)
    click(1,43) -- captured Add, pressed
    screen:snapshot("pressed.png")
    move(385,215)
    click(0,3)
    assert(mem:read_u32(status+8)==6,"release outside Add changed count")
    move(313,233)
    click(1,43)
    click(0,3)
    assert(mem:read_u32(status+8)==7)
    move(300,154)
    local paints=mem:read_u32(status+32)
    click(1,7)
    move(265,184)
    assert(mem:read_u32(status+28)==0x008f00ea)
    assert(mem:read_u32(status+32)==paints,"repaint while dragging")
    screen:snapshot("drag.png")
    click(0,3)
    assert(mem:read_u32(status+28)==0x00ad00c7)
    move(208,183)
    click(1,0)
    click(0,0)
    move(129,120)
    click(1,3)
    click(0,3)
    assert(mem:read_u32(status+8)==7,"reopen lost count")
    move(323,276)
    screen:snapshot("mouse.png")
    print("PASS ADB mouse: cancel, click, outline drag, drop, close and reopen")
end

for i=4,6 do increment(i) end
mouse_test()
-- Save the frame only after every assertion passes, since MAME can
-- return a zero exit code even if an autoboot script failed.
local file = assert(io.open("counter.raw", "wb"))
file:write(table.concat(frame))
file:close()
machine:exit()
