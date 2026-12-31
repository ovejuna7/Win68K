return function(m,get,expect,click,typekeys,screen,wait,control)
    control()
    for i=1,2 do
        typekeys("a:recorder.exe\r");wait(9,8);wait(93,1)
        expect(129,2);expect(128,0)
        screen:snapshot("recorder"..i..".png")
        for j=1,2 do
            local before=get(124)
            click(140,62);emu.wait(.6)
            screen:snapshot("options"..i.."-"..j..".png")
            click(50,111);emu.wait(.6)
            assert(get(124)>before,"missing options command")
        end
        click(42,46);wait(9,2);expect(81,1);expect(83,0)
    end
    print("PASS Recorder, options toggles, exit and reload")
    control()
end
