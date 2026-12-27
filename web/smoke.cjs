const { chromium } = require('/tmp/rain-smoke/node_modules/playwright-core');
(async()=>{
    const browser=await chromium.launch({executablePath:process.env.CHROME_BIN,headless:true,args:['--no-sandbox','--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']});
    try {
        const page=await browser.newPage({viewport:{width:400,height:720},deviceScaleFactor:2,hasTouch:true,isMobile:true});
        const errors=[];
        page.on('pageerror',e=>errors.push(String(e)));
        page.on('console',m=>{if(m.type()==='error'||m.type()==='warning')console.error(m.text());});
        const cdp=await page.context().newCDPSession(page);
        await cdp.send('Log.enable');
        cdp.on('Log.entryAdded',({entry})=>{if(entry.level==='error'||entry.level==='warning')console.error('Chromium:',entry.text);});
        // Capture the precise failing browser GL method while preserving getError
        // for the application's original diagnostics.
        await page.addInitScript(()=>{
            const proto=WebGL2RenderingContext.prototype;
            const getError=proto.getError;
            const pending=new WeakMap();
            let logged=0;
            const names=['drawArrays','drawElements','bindFramebuffer','bindTexture','bindSampler','bindVertexArray','useProgram','uniform1f','uniform2f','uniform3f','uniform4f','uniform1i','uniform1fv','copyTexSubImage2D','texImage2D','texSubImage2D','framebufferTexture2D','blitFramebuffer','viewport','scissor','blendFuncSeparate','blendEquation'];
            for(const name of names){
                const original=proto[name];
                if(typeof original!=='function')continue;
                proto[name]=function(...args){
                    const result=original.apply(this,args);
                    const error=getError.call(this);
                    if(error!==0){
                        let q=pending.get(this);
                        if(!q){q=[];pending.set(this,q);}
                        if(!q.includes(error))q.push(error);
                        if(logged++<16)console.error('WebGL call '+name+' failed: 0x'+error.toString(16)+' args='+args.slice(0,5).map(a=>typeof a==='number'?a:a===null?'null':typeof a).join(','));
                    }
                    return result;
                };
            }
            proto.getError=function(){
                const q=pending.get(this);
                return q&&q.length?q.shift():getError.call(this);
            };
        });
        await page.addInitScript(()=>{if(location.protocol==='http:')localStorage.setItem('rainMusicApi',location.origin+'/mock-music');});
        await page.route('**/mock-music/**',async route=>{
            const path=new URL(route.request().url()).pathname;
            let data={};
            if(path.endsWith('/quick_search'))data={song:{itemlist:[{mid:'mock001',name:'测试歌曲',singer:'Rain'}]}};
            else if(path.endsWith('/url'))data={url:'http://127.0.0.1:8765/mock-audio.wav'};
            else if(path.endsWith('/lyric'))data={lyric:'[00:00.00]测试歌词'};
            await route.fulfill({json:{code:0,msg:'ok',data}});
        });
        await page.route('**/mock-audio.wav',async route=>{
            const rate=8000,bytes=rate*2*8,wav=Buffer.alloc(44+bytes);
            wav.write('RIFF',0);wav.writeUInt32LE(36+bytes,4);wav.write('WAVEfmt ',8);
            wav.writeUInt32LE(16,16);wav.writeUInt16LE(1,20);wav.writeUInt16LE(1,22);
            wav.writeUInt32LE(rate,24);wav.writeUInt32LE(rate*2,28);wav.writeUInt16LE(2,32);wav.writeUInt16LE(16,34);
            wav.write('data',36);wav.writeUInt32LE(bytes,40);
            await route.fulfill({contentType:'audio/wav',body:wav});
        });
        await page.goto('http://127.0.0.1:8765/index.html',{waitUntil:'load'});
        await page.waitForFunction(()=>document.querySelector('canvas')?.dataset.rainReady==='1',{},{timeout:90000});
        await page.screenshot({path:'smoke-preview.png'});
        const status=await page.locator('canvas').evaluate(c=>({...c.dataset}));
        console.log('Render diagnostics:',status);
        if(errors.length||Number(status.rainErrors)!==0||Number(status.rainCaptures)!==0||Number(status.rainPaints)!==0)
            throw Error(JSON.stringify({errors,status}));
        const win=await page.locator('canvas').evaluate(c=>c.dataset.rainWindow.split(',').map(Number));
        const [wx,wy,ww,wh]=win,rail=ww>=620?88:68,step=Math.max(38,Math.min(52,(wh-44-54)/3));
        const expectPage=async n=>page.waitForFunction(n=>Number(document.querySelector('canvas').dataset.rainPage)===n,n);
        await expectPage(0);
        const search=page.locator('#rain-search-input');await search.fill('周杰伦');await page.waitForFunction(()=>document.querySelector('canvas').dataset.rainSearch==='周杰伦');await search.press('Enter');
        await page.waitForFunction(()=>document.querySelector('canvas').dataset.rainSongCount==='1');
        const mr=ww-rail-26,mbx=wx+rail+12,mby=wy+79;
        const side=Math.max(58,Math.min(136,mr*.34)),playY=mby+42+side+10+26+17;
        await page.mouse.click(mbx+mr/2,playY);
        await page.waitForFunction(()=>document.querySelector('canvas').dataset.rainSongTitle==='测试歌曲');
        await page.mouse.click(wx+rail/2,wy+50+step+12);await expectPage(1);
        const bw=ww-rail-24,bx=wx+rail+12,by=wy+79;
        const pick=async (start,count,i)=>{
            const cols=Math.max(1,Math.min(count,Math.floor((bw+5)/61))),cell=(bw-5*(cols-1))/cols;
            await page.mouse.click(bx+(i%cols)*(cell+5)+cell/2,by+Math.floor(i/cols)*33+14);
            await expectPage(start+i);
        };
        for(let i=0;i<6;i++)await pick(1,6,i);
        await page.mouse.click(wx+rail/2,wy+50+2*step+12);await expectPage(7);
        for(let i=0;i<3;i++)await pick(7,3,i);
        await page.mouse.click(wx+rail/2,wy+50+step+12);await expectPage(6);
        const tabcols=Math.max(1,Math.min(6,Math.floor((bw+5)/61)));
        const presetY=by+Math.ceil(6/tabcols)*33+5+22;
        const cols=Math.max(1,Math.min(3,Math.floor((bw+8)/112))),cell=(bw-8*(cols-1)-2)/cols;
        await page.mouse.click(bx+(1%cols)*(cell+8)+cell/2,presetY+Math.floor(1/cols)*56+24);
        await page.waitForFunction(()=>document.querySelector('canvas').dataset.rainPreset==='1');
        await page.mouse.click(wx+6+(rail-12)/4,wy+wh-25);
        await page.waitForFunction(()=>document.querySelector('canvas').dataset.rainDetail==='2');
        await expectPage(6);await page.mouse.click(wx+ww-4,wy+wh-5);
        await page.waitForFunction(()=>document.querySelector('canvas').dataset.rainDetail==='0');
        await page.mouse.click(wx+6+3*(rail-12)/4,wy+wh-25);
        await page.waitForFunction(()=>document.querySelector('canvas').dataset.rainDetail==='1');await expectPage(6);
        await page.mouse.click(wx+ww-4,wy+wh-5);
        await page.screenshot({path:'smoke-preview.png'});
        const after=await page.locator('canvas').evaluate(c=>({...c.dataset}));
        if(errors.length||Number(after.rainErrors)!==0)throw Error(JSON.stringify({errors,after}));
    }finally{await browser.close();}
})().catch(e=>{console.error(e);process.exit(1);});
