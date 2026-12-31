return function(m,get,expect,click,typekeys,screen,wait,control)
    control()
    typekeys("a:pifedit.exe")
    local seq=get(16)
    m.natkeyboard:post("\r")
    for i=1,2400 do
        if get(16)~=seq and get(93)==1 then break end
        emu.wait(.05)
    end
    expect(16,seq+1);expect(9,8);expect(93,1);expect(128,0);expect(129,36)
    screen:snapshot("standard.png")
    local commands=get(124)
    click(221,305);emu.wait(.6)
    assert(get(124)>commands,"checkbox notification")
    screen:snapshot("changed.png")
    click(26,58);wait(128,1);expect(129,4)
    screen:snapshot("discard.png")
    click(240,185);wait(9,2);expect(81,1);expect(83,0)
    print("PASS PIF Editor large child template, high-index checkbox, discard and exit",get(112))
    control()
end
