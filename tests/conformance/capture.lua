-- Loaded as the disposable phase=m7 callback of tests/m4.lua.
-- No writes to CPU memory. Addresses come from the matching ELF file.
return function(m,get,expect,click,typekeys,screen,check_pointer,wait)
    local cfg=dofile("layout.lua")
    local mem=m.devices[":maincpu"].spaces["program"]
    local function memory(s)
        print("Q-MEM",s,get(103),get(104),get(111),get(112),get(113),get(114),get(115),get(116),get(130))
        if not cfg.cap then return end
        local first=mem:read_u32(cfg.instances)
        local second=mem:read_u32(cfg.instances+4)
        local function inspect(pc,start,limit,size)
            if pc==0 then return end
            assert(pc==start+4 and pc+cfg.pcbytes+size+4<=limit,"PC outside slot")
            local capacity=mem:read_u32(pc+cfg.cap)
            local work=mem:read_u32(pc+cfg.workspace)
            local used=mem:read_u32(pc+cfg.frontier)
            print("Q-SLOT",s,pc,capacity,work,used,capacity-used)
            assert(capacity==size and work==size and used<=size,"task workspace")
            assert(mem:read_u32(start)==0x12345678 and
                   mem:read_u32(pc+cfg.pcbytes+size)==0x87654321,"task guards")
        end
        local large=second==cfg.guest+4
        if first~=0 then large=first==cfg.expanded+4 end
        if large then
            inspect(first,cfg.expanded,cfg.large_end,cfg.full)
            inspect(second,cfg.guest,cfg.globals,cfg.small)
        else
            inspect(first,cfg.guest,second~=0 and cfg.peer or cfg.globals,second~=0 and cfg.compact or cfg.small)
            inspect(second,cfg.peer,cfg.globals,cfg.compact)
        end
        if s=="survivor" and (cfg.name=="Q009" or cfg.name=="Q011") then assert(first~=0 and second==0,"parent recovery") end
    end
    local function save()
        memory("exit")
        assert(mem:read_u32(cfg.ram_only)==1,"RAM boot only")
        local f=assert(io.open("exchange.img","wb"))
        local zero=string.rep("\0",512)
        local seen={}
        for sector=cfg.first,cfg.last do
            local slot=mem:read_u16(cfg.index_map+2*sector)
            assert(slot<=cfg.slots and not seen[slot],"invalid RAM slot")
            if slot==0 then f:write(zero)
            else
                seen[slot]=true
                local base=cfg.blocks+(slot-1)*512
                for j=0,511,4 do f:write(string.pack(">I4",mem:read_u32(base+j))) end
            end
        end
        assert(f:close())
    end
    local drive
    for _,image in pairs(m.images) do
        if image.exists then assert(not drive,"only boot floppy allowed");drive=image end
    end
    assert(drive and get(68)>0)
    click(80,105);click(80,105);wait(9,1)
    click(62,27);click(89,173);emu.wait(0.6)
    assert(not drive.exists)
    assert(not drive:load("input.dsk"))
    emu.wait(1);click(25,69);expect(10,0)
    if cfg.name=="Q004" or cfg.name=="Q005" or cfg.name=="Q008" or (cfg.name=="Q009" or cfg.name=="Q011") then
        local four=cfg.name=="Q004"
        local name="fra:"..string.lower(cfg.name)..".exe "
        local function trace(s)
            emu.wait(.6)
            memory(s)
            print("task",s,get(9),get(70),get(80),get(81),get(83),get(93),get(123))
            io.flush(); screen:snapshot(s..".png")
        end
        local function keys(text)
            for ch in text:gmatch(".") do
                local prior=get(16)
                for attempt=1,10 do
                    m.natkeyboard:post(ch)
                    for i=1,60 do
                        emu.wait(.05)
                        if get(16)~=prior then break end
                    end
                    if get(16)~=prior then break end
                end
                assert(get(16)~=prior,"key missed")
            end
        end
        click(10,10);wait(9,4)
        if (cfg.name=="Q009" or cfg.name=="Q011") then
            keys(name.."\r");emu.wait(5);trace("launched")
        else
            keys(name..(four and "W" or "A").."\r");emu.wait(4);trace("first")
            wait(9,9);wait(93,1)
            click(300,10);wait(9,4)
            keys(name.."B\r");emu.wait(4);trace("second")
        end
        if four then
            wait(70,1);click(90,93);emu.wait(.5);click(42,46)
        elseif (cfg.name=="Q009" or cfg.name=="Q011") then
            wait(70,2);click(90,93);wait(9,9);keys("2");emu.wait(1)
            click(280,93);wait(9,10);keys("3");emu.wait(2);wait(70,1)
            trace("survivor");click(90,93);wait(9,9);keys("4")
        elseif cfg.name=="Q008" then
            wait(70,2);keys("1");emu.wait(1)
            click(90,93);trace("focus");keys("123");emu.wait(2)
            wait(70,1);trace("survivor");click(280,93);emu.wait(1);keys("4")
        else
            wait(70,2);click(90,93);trace("focus")
            keys(" ");emu.wait(2);trace("survivor");wait(70,1)
            click(280,93);emu.wait(1);keys(" ")
        end
        emu.wait(3);trace("done");save()
        expect(70,0);expect(9,4);expect(81,1);expect(83,0);expect(84,0)
        print("Q-END",cfg.name,get(80),get(81),get(82),get(83),get(84))
        return
    end
    typekeys("d");wait(9,2)
    if cfg.name=="Q003" then typekeys("copy in.txt b:in.txt\r") end
    local seq=get(80)
    typekeys(string.lower(cfg.name)..".exe\r")
    wait(80,seq+1)
    if cfg.name=="Q002" or cfg.name=="Q003" then
        local font=cfg.name=="Q002"
        local n=font and 4 or 6
        for i=1,n do
            wait(128,1);wait(93,1)
            local before=get(121)
            screen:snapshot(string.format("modal-%d.png",i))
            if not font and (i==2 or i==5) then
                typekeys(i==2 and "b:\\in.txt" or "b:\\out.txt")
            end
            if (i-1)%(font and 2 or 3)==0 then click(288,183) else typekeys("\r") end
            local untilTime=m.time:as_double()+15
            while get(121)<=before and m.time:as_double()<untilTime do emu.wait(.05) end
            assert(get(121)>before,"dialog did not return")
        end
    elseif cfg.name=="Q013" then
        wait(9,8);wait(93,1);typekeys("1")
    elseif cfg.name=="Q007" then
        wait(9,8);wait(123,1);wait(93,1)
        emu.wait(.25);screen:snapshot("visible.png")
        local fb=assert(io.open("screen.msb","wb"))
        for y=0,341 do
            local row={}
            for j=0,63 do row[j+1]=string.char(mem:read_u8(get(3)+64*y+j)) end
            fb:write(table.concat(row))
        end
        assert(fb:close());typekeys(" ")
    end
    local deadline=m.time:as_double()+120
    while get(9)~=2 and m.time:as_double()<deadline do emu.wait(.05) end
    print("Q-END",cfg.name,get(80),get(81),get(82),get(83),get(84),get(103),get(121),get(122),get(123))
    save()
    expect(9,2);expect(81,1);expect(83,0)
end
