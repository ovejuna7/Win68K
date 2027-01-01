-- One cold boot per phase. Only emulated input is used to operate the guest.
local m=manager.machine
local mem=m.devices[":maincpu"].spaces["program"]
local screen=m.screens[":screen"] or m.screens[":dafb:screen"]
local function get(i) return mem:read_u32(0xf0000+4*i) end
local function expect(i,v)
    assert(get(i)==v,string.format("slot %d expected %d got %d",i,v,get(i)))
end
local function status(s)
    local p=get(17)
    local a=""
    for i=0,49 do
        local c=mem:read_u8(p+i)
        if c==0 then break end
        a=a..string.char(c)
    end
    assert(a==s,"expected "..s..", got "..a)
end
local function wait(i,v)
    for j=1,450 do
        if get(i)==v then return end
        emu.wait(0.05)
    end
    expect(i,v)
end
local function typekeys(s)
    for i=1,#s do
        local n=get(16)
        m.natkeyboard:post(s:sub(i,i))
        -- On Quadra a DOS launch can finish between 50 ms samples.
        -- Catch Return at its actual acknowledgement. Keep the exact
        -- action count, timeout and settle period, including on failure.
        if m.screens[":dafb:screen"] and s:byte(i)==13 then
            for j=1,22500 do
                if get(16)~=n then break end
                emu.wait(.001)
            end
            expect(16,n+1)
        else
            wait(16,n+1)
        end
        emu.wait(0.16)
    end
end
local ports=m.ioport.ports
local mx=ports[":macadb:MOUSE1"].fields["Mouse X"]
local my=ports[":macadb:MOUSE2"].fields["Mouse Y"]
local button=ports[":macadb:MOUSE0"].fields["Mouse Button 0"]
local ax,ay=0,0
-- Check the actual framebuffer against the clean scene plus exactly one
-- software arrow. A second cursor can also leave damage far from the hotspot.
local function check_pointer(hidden)
    -- The Solitaire timer also paints while the mouse is stationary.
    -- Sample after the compositor finishes transferring that frame.
    if get(9)==5 then wait(67,0) end
    local pos=get(6)
    local x,y=pos&65535,pos>>16
    local video=get(3)
    local arrow={
        "B","BB","BWB","BWWB","BWWWB","BWWWWB","BWWWWWB","BWWWWWWB",
        "BWWWWWWWB","BWWWWWWWWB","BWWWWBBBBBB","BWWBWW",
        "BW.BBWB","B...BWW",".....BWB",".....BB"
    }
    if get(25)==1 then
        arrow={"BB","BWB","BWWB","BWWWB","BWWWWB","BWWWWWB","BWWWWWWB",
            "BWWWWWWWB","BWWWWWWWWB","BWWWWWWWWWB","BWWWWWWBBBBB",
            "BWWWBWWB","BWWBBWWB","BWB.BBWWB","BB...BWWB","B.....BWWB",
            "......BWWB",".......BWWB",".......BWWB","........BB"}
    end
    local overlay={}
    if hidden then arrow={} end
    for row,line in ipairs(arrow) do
        local py=y+row-1
        for col=1,#line do
            local px,c=x+col-1,line:sub(col,col)
            if px<512 and py<342 and (c=="B" or c=="W") then
                local offset=py*64+px//8
                local b=overlay[offset] or mem:read_u8(get(69)+offset)
                local mask=128>>(px%8)
                overlay[offset]=c=="B" and (b|mask) or (b & ~mask)
            end
        end
    end
    for i=0,21887 do
        local expected=overlay[i] or mem:read_u8(get(69)+i)
        if mem:read_u8(video+i)~=expected then
            error(string.format("cursor damage at byte %d, row %d (pointer %d,%d)",i%64,i//64,x,y))
        end
    end
end
local function sweep()
    local start=get(6)
    local bx,by=ax,ay
    for i=1,180 do
        ax=(bx+math.floor(37*math.sin(0.19*i)))&255
        ay=(by+math.floor(22*math.cos(0.23*i)))&255
        mx:set_value(ax)
        my:set_value(ay)
        emu.wait(0.014)
        if i%60==0 then
            emu.wait(0.2)
            check_pointer()
        end
    end
    assert(get(6)~=start,"no pointer travel")
end
local function step(d)
    local n=math.abs(d)
    return (d<0 and -1 or 1)*(n>=60 and 14 or n>=20 and 5 or math.min(2,n))
end
local function travel(x,y)
    -- At 20% speed, the last few pixels can take five reports apiece.
    for j=1,math.max(85,math.ceil(4200/get(12))) do
        local pos=get(6)
        local dx,dy=x-(pos&65535),y-(pos>>16)
        -- At high gain, adjacent counts may straddle a target pixel.
        local tolerance=get(12)>100 and 1 or 0
        if math.abs(dx)<=tolerance and math.abs(dy)<=tolerance then
            return
        end
        if get(12)>100 then
            local function adjust(d)
                if math.abs(d)<=1 then return 0 end
                if math.abs(d)<=5 then return d>0 and 1 or -1 end
                return step(d)
            end
            dx,dy=adjust(dx),adjust(dy)
        else dx,dy=step(dx),step(dy) end
        ax,ay=(ax+dx)&255,(ay+dy)&255
        mx:set_value(ax)
        my:set_value(ay)
        emu.wait(0.08)
        -- Some guest repaints exceed a complete ADB polling interval.
        -- Avoid sending the same delta again while the first is pending.
        if get(9)==8 and get(12)==100 then
            for k=1,16 do
                if get(6)~=pos then break end
                emu.wait(0.05)
            end
        end
    end
    error(string.format("cannot reach %d,%d at %d%%, got %d,%d",x,y,get(12),get(6)&65535,get(6)>>16))
end
local function click(x,y)
    travel(x,y)
    local game=get(9)==5
    local n=get(16)
    button:set_value(1)
    wait(16,n+1)
    button:set_value(0)
    if game and get(9)==5 then wait(16,n+2) end
    emu.wait(0.11)
end
local function drag(x,y,xx,yy)
    travel(x,y)
    local n=get(16)
    button:set_value(1)
    wait(16,n+1)
    travel(xx,yy)
    button:set_value(0)
    wait(26,0)
    emu.wait(0.15)
    expect(24,0)
end
local f=assert(io.open("phase.txt","r"))
local phase=f:read("*l")
f:close()
local function solitaire()
    click(131,290); click(131,290)
    expect(18,2); expect(19,1)
    if get(20)==0 then
        error("Missing built-in Solitaire")
    else
        screen:snapshot("games.png")
        click(133,155); click(133,155); wait(9,5)
        expect(30,24); expect(31,0); expect(37,3)
        travel(210,299);emu.wait(0.2)
        screen:snapshot("solitaire.png"); check_pointer()
        click(36,66); expect(30,21); expect(31,3)
        emu.wait(1.2)
        assert(get(39)>0,"timer stopped")
        typekeys("u");expect(30,24);expect(31,0)
        click(22,26);expect(35,1);click(46,99);expect(35,3)
        emu.wait(0.2);screen:snapshot("backs.png")
        click(125,90);click(190,281);expect(38,1)
        typekeys("o");expect(35,4);screen:snapshot("options.png")
        click(136,111);click(194,254);expect(37,1)
        typekeys(" ");expect(30,23);expect(31,1)
        typekeys("u");expect(30,24)
        print("PASS SOL.68K, timer, deck selection, Options, draw one/three and Undo")
        local a,b,ace
        local function red(c) return c>=13 and c<=38 end
        for n=1,80 do
            a,b,ace=nil,nil,nil
            for i=0,6 do
                local c=get(42+i)-1
                if c%13==0 then ace=i end
                for j=0,6 do
                    local d=get(42+j)-1
                    if i>0 and red(c)~=red(d) and c%13+1==d%13 then a,b=i,j end
                end
            end
            if a and ace then break end
            typekeys("n")
        end
        assert(a and ace,"no testable deal")
        local function cx(i) return 33+i*73 end
        local function move(i,x,y)
            travel(cx(i),195)
            local n=get(16)
            button:set_value(1);wait(16,n+1)
            travel(x,y);wait(36,1);emu.wait(0.2)
            screen:snapshot("drag.png");check_pointer()
            button:set_value(0);wait(36,0);emu.wait(0.25)
            check_pointer()
        end
        move(a,244,83)
        if get(32)==0 then expect(33,0) else typekeys("u") end
        move(a,cx(b),203);expect(33,1);expect(49+a,a*257)
        click(cx(a),188);expect(49+a,a*257-1);expect(34,5)
        travel(212,289);screen:snapshot("played.png")
        typekeys("r");expect(33,0)
        click(cx(ace),193);click(cx(ace),193);expect(32,1);expect(34,10)
        typekeys("u");expect(32,0)
        click(484,9);expect(9,4)
        click(133,155); click(133,155);wait(9,5);expect(37,1)
        typekeys("gx");expect(9,4)
        print("PASS drag, flip, replay, foundation, minimize, relaunch, Exit and clean cursor")
    end
    click(368,117);expect(19,2)
    click(234,67);expect(18,0)
end
-- Use the same twenty relative ADB packets at each speed. Checking only the
-- saved percentage misses both ignored small deltas and broken slider capture.
local function measure_speed(speed)
    expect(12,speed)
    local pos=get(6)
    -- Do not cross MAME's 8-bit input wrap. 0 -> 255 is reported as +1
    -- on this ADB device, which would change the direction of one sample.
    local sx,sy=ax>234 and -1 or 1,ay<21 and 1 or -1
    for i=1,20 do
        ax,ay=ax+sx,ay+sy
        mx:set_value(ax);my:set_value(ay)
        emu.wait(0.08)
    end
    local dx=sx*((get(6)&65535)-(pos&65535))
    local dy=sy*((get(6)>>16)-(pos>>16))
    local expected=speed/5
    assert(math.abs(dx-expected)<=1 and math.abs(dy-expected)<=1,
        string.format("speed %d: 20 counts moved %d,%d pixels",speed,dx,dy))
    print("PASS 20 small ADB movements at",speed,"percent moved",dx,dy,"pixels")
    check_pointer()
end
local function command_period()
    local command=ports[":macadb:KEY3"].fields["Command / Open Apple"]
    local period=ports[":macadb:KEY2"].fields[".  >"]
    local n=get(16)
    command:set_value(1);emu.wait(0.12)
    period:set_value(1);wait(16,n+1)
    period:set_value(0);emu.wait(0.12)
    command:set_value(0);emu.wait(0.12)
end
local function test_slider()
    click(192,106);click(192,106);expect(22,8)
    measure_speed(100)
    drag(265,157,169,157);measure_speed(20)
    drag(169,157,385,157);measure_speed(200)
    click(301,218);expect(22,0);expect(12,100)
    print("PASS Control Panel slider capture, live preview and Cancel")
end
local function apps()
    local function verify_text(s)
        local p=get(62)
        local a=""
        for i=0,127 do
            local b=mem:read_u8(p+i)
            if b==0 then break end
            a=a..string.char(b)
        end
        assert(a==s,"expected '"..s.."' got '"..a.."'")
    end
    local function shot(name)
        emu.wait(0.25);screen:snapshot(name..".png");check_pointer(get(9)==2)
    end
    local function launch(x,y,mode)
        click(x,y);click(x,y);wait(9,mode)
    end
    if phase=="saved" then
        expect(12,150);travel(180,150);measure_speed(150)
        print("PASS mouse speed persisted across cold boot")
        expect(18,1);expect(20,5)
        launch(100,194,9);wait(93,1);expect(125,48);expect(127,25);shot("win16-reboot")
        typekeys(" ");wait(125,49);wait(93,1)
        click(49,49);wait(9,4);expect(81,1);expect(83,0)
        print("PASS Win16 shortcut after cold SCSI reboot")
    else
        expect(9,4);travel(236,245);shot("shell")
        test_slider()
        click(32,67);expect(21,6);expect(22,0);shot("groupmenu")
        click(32,67);expect(19,2);expect(21,0)
        click(48,291);click(48,291);expect(19,1)
        click(32,67);click(60,137);expect(19,2)
        click(48,291);click(48,291);expect(19,1)
        click(10,9);expect(21,5);command_period();expect(21,0)
        print("PASS group control menu, Close, double click and Command-period")
        launch(307,106,2)
        typekeys("drives\r");shot("drives")
        typekeys("dir\r");shot("prompt")
        typekeys("mouse 201\r");expect(12,100)
        typekeys("mouse 150\r");expect(12,150)
        typekeys("mouse 100\rexit\r");expect(12,100);expect(9,4)
        launch(307,106,2);typekeys("ab");command_period();expect(9,4)
        launch(307,106,2);typekeys("exit\r");expect(9,4);check_pointer()
        launch(307,106,2);typekeys("dir\r");click(10,9);expect(9,4)
        print("PASS DRIVES, DIR, MOUSE bounds, EXIT and Command-period")
        launch(80,105,1);shot("browser")
        if phase=="floppy" then
            click(25,69);expect(10,0);expect(11,7);status("FAT16   READ ONLY")
            shot("bootfiles")
            click(55,108);expect(13,1);expect(11,1)
            typekeys("\r");expect(9,3);shot("bootnotes")
            typekeys(" ");click(55,92);expect(13,0);expect(11,7)
            typekeys("d");expect(9,2)
            typekeys("copy sample.txt b:bootcopy.txt\rfiles\r2");expect(10,1);expect(11,5)
            typekeys("1");expect(10,0);expect(11,7)
            print("PASS read-only boot floppy directory, subfolder preview and copy to B:")
            click(62,27);click(89,173);expect(61,0);status("Floppy ejected")
            emu.wait(0.5)
            for _,device in pairs(m.images) do
                if device.exists then error("medium still inserted: "..device.filename) end
            end
            click(25,69);expect(10,0);expect(11,0);status("Insert Win68K or DOS disk, click A:")
            click(138,69);expect(10,2);expect(11,7)
            print("PASS boot disk ejected before running the applications")
        end
        click(171,27);expect(60,4);shot("viewmenu")
        click(197,209);expect(15,1)
        click(27,26);click(60,101);expect(61,1);shot("properties61")
        click(192,227);expect(61,0)
        click(8,10);expect(9,4)
        click(49,291);click(49,291)
        expect(18,1);expect(20,4);shot("accessories")
        launch(95,140,6)
        typekeys("12");click(326,277);typekeys("30\r")
        verify_text("42.");shot("calculator")
        typekeys("c81r");verify_text("9.")
        typekeys("c9/0\r");verify_text("Cannot divide by zero.")
        click(174,58);click(196,77);expect(63,1)
        typekeys("c7");click(122,169);verify_text("49.");shot("scientific")
        click(33,41);expect(9,4)
        print("PASS File Manager menus, Properties, Calculator, sqrt, errors, scientific keys")
    end
    launch(208,140,7)
    if phase~="saved" then
        typekeys("hello mac\rwin68k");verify_text("hello mac\nwin68k")
        click(21,28);click(41,83);expect(61,2)
        typekeys("test61");shot("saveas");typekeys("\r");expect(61,0);expect(64,0)
        typekeys("!");click(21,28);click(41,83);expect(64,0)
        click(21,28);click(41,46);expect(63,0)
    end
    click(20,26);click(38,64);expect(61,1)
    typekeys("test61.txt\r");expect(61,0);verify_text("hello mac\nwin68k!")
    shot("notepad")
    click(116,26);click(123,46);expect(61,3)
    typekeys("mac\r");expect(65,3)
    shot("find")
    click(65,25);click(78,82);expect(65,0)
    click(65,25);click(78,44);verify_text("hello mac\nwin68k!")
    click(10,9);expect(9,4)
    print("PASS Notepad open, find, cut, undo and close",phase)
    if phase=="apps" then
        typekeys("fn\r");expect(22,3)
        typekeys("from disk");click(220,161);typekeys("c:\\windows\\click.exe\r")
        expect(20,5);expect(22,0);expect(24,0)
        typekeys("frcontrol\r");expect(22,8)
        -- Save a non-default speed so a missing profile fails the reboot test.
        click(325,157);expect(12,150)
        click(190,215);expect(22,0);expect(24,0);expect(12,150)
    end
    if phase=="floppy" then
        assert(get(68)>0,"no RAM disk")
        click(465,101);expect(19,2)
        click(131,291);click(131,291)
        -- Inspect the entire resident desktop and its unused tail.
        local function desktop()
            local base,limit=get(76),get(77)
            assert(base>0 and limit>base and limit-base<=512*1024)
            local bytes={}
            for p=base,limit-4,4 do bytes[#bytes+1]=string.pack(">I4",mem:read_u32(p)) end
            return table.concat(bytes)
        end
        local before=desktop()
        launch(133,155,5);typekeys(" ");expect(31,3);shot("floppysol")
        assert(before==desktop(),"native load corrupted desktop")
        typekeys("gx");wait(9,4)
        launch(133,155,5);typekeys(" ");expect(31,3)
        typekeys("gx");wait(9,4)
        assert(before==desktop(),"native relaunch corrupted desktop")
        print("PASS floppy-only Program Manager, File Manager, Calculator, Notepad and Solitaire")
    end
end
local function test()
    for i=1,2400 do
        if get(0)==0x5736384c then
            emu.wait(0.15)
            screen:snapshot("hercules.png")
            break
        end
        if get(0)==0x57363843 then break end
        emu.wait(0.05)
    end
    wait(0,0x57363843)
    if phase=="m81" or phase=="m81full" then
        emu.wait(0.3)
        dofile("m81.lua")(get,expect,click,typekeys,screen,check_pointer,wait,command_period,travel,drag,mem)
        if phase=="m81" then
            local ok=assert(io.open("m81.ok","w"));ok:write("pass\n");ok:close()
            return
        end
    end
    if phase=="m7" or phase=="m81full" then
        emu.wait(0.3)
        dofile("m7.lua")(m,get,expect,click,typekeys,screen,check_pointer,wait,command_period,travel,button)
        local ok=assert(io.open("m7.ok","w"));ok:write("pass\n");ok:close()
        return
    end
    if phase=="apps" or phase=="saved" or phase=="floppy" then
        emu.wait(0.3);apps()
        local ok=assert(io.open(phase..".ok","w"));ok:write("pass\n");ok:close()
        return
    end
    if phase=="win" then
        emu.wait(0.3)
        dofile("sol_win.lua")(get,expect,click,typekeys,screen,check_pointer)
        local ok=assert(io.open("win.ok","w"))
        ok:write("pass\n");ok:close()
        return
    end
    if phase~="1440" then
        expect(9,3)
        emu.wait(0.15)
        screen:snapshot("startup.png")
        typekeys(" ")
        print("PASS StartUp group opened Read Me and returned to Program Manager")
    end
    expect(9,4); expect(10,2); expect(12,100); expect(24,0)
    emu.wait(0.3)
    if phase=="1440" then
        expect(18,0); expect(19,1); expect(20,4)
        screen:snapshot("progman.png")
        solitaire()
        click(502,10); expect(29,8)
        click(495,16); expect(29,0)
        click(485,10); expect(28,1)
        typekeys("\r"); expect(28,0)
        click(192,106); click(192,106); expect(22,8)
        screen:snapshot("mousecontrol.png")
        click(302,219); expect(22,0)
        click(418,106)
        typekeys("fc"); expect(22,7)
        click(261,162); click(261,162); expect(27,3)
        typekeys("\r"); expect(24,0)
        click(480,67); expect(19,3)
        click(498,51); expect(19,1)
        click(462,66); expect(19,2)
        click(46,291); click(46,291); expect(19,1)
        drag(237,67,245,72)
        drag(499,211,492,222)
        print("PASS group maximize, minimize, restore, move and resize")
        click(21,27); expect(21,1); screen:snapshot("filemenu.png")
        click(56,45); typekeys("g"); expect(22,1); screen:snapshot("new.png")
        typekeys("\r"); expect(22,2)
        typekeys("tools\r"); expect(18,4); expect(20,0)
        typekeys("fn\r"); expect(22,3)
        typekeys("browse")
        click(220,161)
        typekeys("winfile")
        screen:snapshot("properties.png")
        typekeys("\r"); expect(20,1); expect(24,0)
        drag(315,106,202,242)
        expect(18,4); expect(20,2); expect(22,0)
        screen:snapshot("tools.png")
        click(126,163); click(126,163)
        print("PASS creating Tools, adding Browse, moving DOS and double-clicking Browse")
    else
        expect(18,4); expect(20,2)
        screen:snapshot("groups.png")
        typekeys("\r")
        print("PASS persisted group and shortcut after cold boot")
    end
    expect(9,1)
    print("M4 cold boot",phase,get(11),"C: entries")
    if phase=="1440" then
        expect(11,7)
        screen:snapshot("files.png")
        sweep()
        typekeys("f"); expect(9,0)
        sweep()
        m.natkeyboard:post(" "); wait(2,1); emu.wait(0.25)
        typekeys("f"); expect(9,1)
        print("PASS desktop switch, Counter and return to File Manager")
        click(238,25);click(237,65);expect(61,4)
        click(342,155); expect(12,110)
        click(168,155); expect(12,100);click(199,226)
        click(57,108); expect(13,1); expect(11,1)
        typekeys("\r"); expect(9,3)
        screen:snapshot("notes.png")
        typekeys(" "); click(115,26);click(141,81); expect(13,0)
        click(172,27);click(193,210); expect(15,1); expect(14,0)
        click(218,125); expect(14,2)
        typekeys("\r"); expect(9,3)
        screen:snapshot("sample.png")
        typekeys(" ss"); expect(15,0)
        print("PASS ADB speed, tree, preview, sort")
        click(190,69); expect(10,3); expect(11,2)
        click(218,109); expect(14,1)
        screen:snapshot("mac.png")
        click(20,25);click(77,83);expect(61,2);click(190,225); status("COPIED WITH APPLEDOUBLE")
        typekeys("c"); status("FILE EXISTS")
        print("PASS HFS copy and duplicate guard")
        typekeys("1"); expect(10,0); expect(11,4)
        click(211,110); typekeys("c"); status("COPIED")
        typekeys("3"); expect(11,9)
        typekeys("d"); expect(9,2)
        sweep()
        print("PASS single cursor, nine full framebuffer checks across File Manager, desktop and DOS")
        typekeys("mouse 70\r"); expect(12,70)
        typekeys("cd document\r"); expect(13,1)
        typekeys("type notes.txt\rcd ..\r"); expect(13,0)
        typekeys("dir\rtype floppy.txt\rcopy sample.txt b:chain.txt\r")
        screen:snapshot("dos.png")
        typekeys("files\r2"); expect(9,1); expect(10,1); expect(11,5)
        print("PASS DOS commands and FAT12 create")
    elseif phase=="720" then
        expect(11,9)
        typekeys("1"); expect(10,0); expect(11,4)
        typekeys("dcopy sample.txt c:from720.txt\r")
        screen:snapshot("dos720.png")
        typekeys("files\r3"); expect(11,10)
        print("PASS 720 KB read and copy")
    else
        assert(phase=="reboot")
        expect(11,10)
        typekeys("dtype macnote.txt\rdir\r")
        screen:snapshot("reboot.png")
        typekeys("files\r2"); expect(11,5)
        print("PASS standalone SCSI reboot, no floppy")
    end
    local ok=assert(io.open(phase..".ok","w"))
    ok:write("pass\n")
    ok:close()
end
local success,err=pcall(test)
if not success then
    screen:snapshot("failure.png")
    print("M4 FAIL",err)
end
m:exit()
