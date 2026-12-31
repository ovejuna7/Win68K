return function(m,get,expect,click,typekeys,screen,wait,control)
    control()
    typekeys("a:calendar.exe")
    local seq=get(16)
    m.natkeyboard:post("\r")
    for i=1,4400 do
        if get(16)~=seq then break end
        emu.wait(.05)
    end
    expect(16,seq+1);wait(9,8)
    for i=1,4400 do
        if get(93)==1 or get(9)~=8 then break end
        if i%400==0 then print("startup",get(82),get(121),get(123),get(128),get(131));io.flush() end
        emu.wait(.05)
    end
    expect(9,8);expect(93,1)
    assert(get(123)>=4,"Calendar initial paints")
    screen:snapshot("day.png")
    local steps=get(82)
    emu.wait(2)
    assert(get(82)>steps,"no timer work")
    click(40,10);emu.wait(.5)
    print("Calendar timer",steps,get(82),get(123),get(9))
    for i=1,1000 do
        if get(9)==2 or get(128)==1 then break end
        emu.wait(.05)
    end
    if get(9)==8 then
        expect(128,1);screen:snapshot("confirm.png")
        click(240,185) -- Discard in the Yes/No/Cancel dialog.
    end
    wait(9,2);expect(81,1);expect(83,0)
    print("PASS Calendar paint, timer and clean close")
    control()
end
