return function(m,get,expect,click,typekeys,screen,wait,control,travel,button)
    local mem=m.devices[":maincpu"].spaces["program"]
    local function hash(left,top,right,bottom)
        local sum=0
        for y=top,bottom do for x=left,right do
            sum=(sum*33+mem:read_u8(0x110000+64*y+x))&0xffffffff
        end end
        return sum
    end
    local function board() return hash(12,134,26,259) end
    local function face() return hash(19,96,20,115) end
    local function timer() return hash(22,96,25,115) end
    local function snap(tag)
        emu.wait(0.45)
        print(tag,m.time:as_double(),get(9),get(81),get(82),get(121),get(122),get(123),get(130),get(132),get(138))
        print("hash",board(),face(),timer())
        screen:snapshot(tag..".png");io.flush()
    end
    local function settle()
        emu.wait(0.6)
        for i=1,500 do
            if get(93)==1 and get(132)==0 then return end
            emu.wait(0.05)
        end
        snap("timeout");error("guest did not settle")
    end
    local function tile(x,y)
        settle()
        click(x,y)
        settle()
    end
    control()
    typekeys("a:winmine.exe\r")
    wait(9,8);settle();snap("start")
    local initial,smile=board(),face()
    local option
    for name,field in pairs(m.ioport.ports[":macadb:KEY3"].fields) do
        if name:lower():find("option") then option=field end
    end
    assert(option)
    if option then
        option:set_value(1);emu.wait(0.3)
        tile(102,141)
        option:set_value(0);emu.wait(0.3)
        snap("flag");assert(board()~=initial)
    end
    local flagged=board()
    tile(118,141);snap("reveal");assert(board()~=flagged)
    local first=timer()
    emu.wait(3.2);snap("clock");assert(timer()~=first)
    for i=2,7 do
        tile(102+i*16,141)
    end
    -- The message queue can be empty before the button-up redraw.
    -- A pressed face is transient. Confirm a change on a later frame
    -- before ending the search, then independently check the timer.
    local function ended()
        if face()==smile then return false end
        emu.wait(0.5)
        settle()
        return face()~=smile
    end
    local done=ended()
    for j=1,7 do
        if done then break end
        for i=0,7 do
            tile(102+i*16,141+j*16)
            done=ended()
            if done then break end
        end
    end
    snap("row");assert(face()~=smile)
    local stopped=timer();emu.wait(2);assert(timer()==stopped)
    tile(96,68);tile(105,84);emu.wait(5);snap("restart");assert(board()==initial and face()==smile)
    click(88,52);wait(9,2);expect(81,1);expect(83,0)
    control()
end
