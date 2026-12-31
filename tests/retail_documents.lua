return function(m,get,expect,click,typekeys,screen,wait,control)
    control()
    typekeys("a:clipbrd.exe\r");wait(9,8);wait(93,1);wait(123,1)
    screen:snapshot("viewer.png")
    click(42,46);wait(9,2);expect(81,1);expect(83,0)
    typekeys("a:sysedit.exe\r");wait(9,8)
    -- With the redistributable system volume the four original files
    -- are absent. Dismiss each prompt without creating a replacement.
    for i=1,4 do
        wait(128,1);wait(93,1)
        local calls=get(121)
        screen:snapshot("missing"..i..".png")
        click(210,189)
        local finish=m.time:as_double()+20
        while get(121)<=calls and m.time:as_double()<finish do emu.wait(.05) end
        assert(get(121)>calls,"dialog did not return")
    end
    wait(128,0);wait(129,9);wait(93,1)
    screen:snapshot("documents.png")
    print("PASS viewer and four MDI documents",get(129),get(121),get(122))
    click(42,46);wait(9,2);expect(81,1);expect(83,0)
    control()
end
