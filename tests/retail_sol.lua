return function(m,get,expect,click,typekeys,screen,wait,control,travel,button)
    local function snap(name)
        print(name,m.time:as_double(),get(9),get(81),get(82),get(93),get(121),get(123),get(130),get(132),get(138))
        screen:snapshot(name..".png");io.flush()
    end
    local mem=m.devices[":maincpu"].spaces["program"]
    local function hash(left,right,top,bottom)
        local sum=0
        for y=top,bottom do for x=left,right do
            sum=(sum*33+mem:read_u8(0x110000+y*64+x))&0xffffffff
        end end
        return sum
    end
    local function tableau() return hash(1,62,141,265) end
    local function idle(playing)
        emu.wait(0.6)
        local image,seen
        for i=1,6500 do
            if get(9)~=8 then break end
            if get(93)==1 and get(132)==0 then emu.wait(0.25);return end
            -- A 250 ms timer can occupy every sample even while input
            -- drains. Require the same play area across multiple callbacks
            -- with no capture and no queued messages at both endpoints.
            if playing and get(132)==0 and get(165)==0 and get(138)>0 then
                local calls=get(122)
                if not seen or calls>=seen+3 then
                    -- The card back can animate indefinitely. Check the
                    -- tableau and waste, excluding only the stock back.
                    local now=tableau()~hash(13,23,44,136)
                    if seen and image==now then
                        print("stable board",seen,calls,get(138));return
                    end
                    image,seen=now,calls
                end
            end
            emu.wait(0.05)
        end
        snap("stalled");error("did not reach idle")
    end
    control()
    typekeys("a:sol.exe\r")
    wait(9,8);idle();snap("deal")
    local function drag(x,y,u,v)
        travel(x,y)
        button:set_value(1);wait(132,1)
        emu.wait(1);travel(u,v);emu.wait(2)
        button:set_value(0);idle(true)
    end
    -- Record exact pixels too. The application sometimes leaves side
    -- pixels in the rounded lower corners of the destination after Undo.
    local original={}
    for y=141,265 do for x=1,62 do
        original[64*y+x]=mem:read_u8(0x110000+64*y+x)
    end end
    local initial,source,dest=tableau()
    drag(45,180,130,190);travel(25,28);snap("reject")
    assert(tableau()==initial and get(132)==0,"rejected drop")
    -- The shuffle is time seeded. Try other face-up cards if the
    -- first candidate is rejected. A rejected drop must not mutate
    -- either the tableau or capture state.
    local sx,dx,column
    for _,from in ipairs({3,6,2,1,4,5}) do
        local x=15+(from-1)*82
        for _,to in ipairs({4,6,1,2,3,5}) do
            if from~=to then
                local u=15+(to-1)*82
                source=hash((x+7)//8,(x+64)//8,149,244)
                dest=hash((u+7)//8,(u+64)//8,149,265)
                drag(x+21,180,u+29,190);travel(25,28)
                assert(get(132)==0,"capture")
                if tableau()~=initial then sx=x;dx=u;column=to;break end
            end
        end
        if sx then break end
    end
    snap("move")
    assert(sx and hash((sx+7)//8,(sx+64)//8,149,244)~=source and hash((dx+7)//8,(dx+64)//8,149,265)~=dest and get(132)==0,"move")
    assert(get(138)>0,"timer")
    click(20,28);click(20,75);idle(true);snap("undo")
    local corners=0
    for i,v in pairs(original) do
        local delta=v~mem:read_u8(0x110000+i)
        if delta~=0 then
            local x,y=i%64,i//64
            local function edge(px) return x==px//8 and delta==(128>>(px%8)) end
            local bottom=237+3*(column-1)
            assert((y==bottom or y==bottom+1) and (edge(dx) or edge(dx+70)),
                   string.format("undo x=%d y=%d delta=%x",x,y,delta))
            corners=corners+1
        end
    end
    assert(corners<=4);print("undo corner pixels",corners,"destination",column)
    local empty=hash(13,23,44,136)
    click(40,75);idle(true);snap("stock")
    assert(hash(13,23,44,136)~=empty,"stock")
    click(20,28);idle(true);snap("menu")
    click(20,43);idle(true);snap("restart")
    assert(tableau()~=initial and hash(13,23,44,136)==empty,"deal")
    click(10,9);wait(9,2);expect(81,1);expect(83,0)
    control()
end
