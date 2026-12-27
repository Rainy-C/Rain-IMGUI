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
        await page.goto('http://127.0.0.1:8765/index.html',{waitUntil:'load'});
        await page.waitForFunction(()=>document.querySelector('canvas')?.dataset.rainReady==='1',{},{timeout:90000});
        await page.screenshot({path:'smoke-preview.png'});
        const status=await page.locator('canvas').evaluate(c=>({...c.dataset}));
        console.log('Render diagnostics:',status);
        if(errors.length||Number(status.rainErrors)!==0||Number(status.rainCaptures)!==0||Number(status.rainPaints)!==0)
            throw Error(JSON.stringify({errors,status}));
        const original=await page.locator('canvas').evaluate(c=>c.dataset.rainWindow.split(',').map(Number));
        const [wx,wy,ww,wh]=original,rail=ww>=620?88:68,step=Math.max(38,Math.min(52,(wh-38-66)/3));
        const expectPage=async n=>page.waitForFunction(n=>Number(document.querySelector('canvas').dataset.rainPage)===n,n);
        await expectPage(0);
        await page.mouse.click(wx+rail/2,wy+46+step+12);await expectPage(1);
        const bw=ww-rail-28,bx=wx+rail+14,by=wy+78;
        const pick=async (start,count,i)=>{
            const cols=Math.max(1,Math.min(count,Math.floor((bw+6)/70))),cell=(bw-6*(cols-1))/cols;
            await page.mouse.click(bx+(i%cols)*(cell+6)+cell/2,by+Math.floor(i/cols)*36+15);
            await expectPage(start+i);
        };
        for(let i=0;i<6;i++)await pick(1,6,i);
        await page.mouse.click(wx+rail/2,wy+46+2*step+12);await expectPage(7);
        for(let i=0;i<3;i++)await pick(7,3,i);
        await page.mouse.click(wx+rail/2,wy+46+step+12);await expectPage(6);
        await page.screenshot({path:'smoke-workspace.png'});
        await page.mouse.click(wx+6+(rail-12)/4,wy+wh-26);await expectPage(104);
        await page.waitForFunction(()=>Number(document.querySelector('canvas').dataset.rainScrollMax)>1000,{},{timeout:90000});
        await page.mouse.move(270,360);
        await page.mouse.wheel(0,650);
        await page.waitForFunction(()=>Number(document.querySelector('canvas').dataset.rainScroll)>60,{},{timeout:90000});
        const beforeTouch=await page.locator('canvas').evaluate(c=>Number(c.dataset.rainScroll));
        await cdp.send('Input.dispatchTouchEvent',{type:'touchStart',touchPoints:[{x:270,y:450}]});
        await page.waitForTimeout(250);
        await cdp.send('Input.dispatchTouchEvent',{type:'touchMove',touchPoints:[{x:270,y:305}]});
        await page.waitForTimeout(250);
        await cdp.send('Input.dispatchTouchEvent',{type:'touchEnd',touchPoints:[]});
        await page.waitForFunction(previous=>Number(document.querySelector('canvas').dataset.rainScroll)>previous+20,beforeTouch,{timeout:90000});
        await page.screenshot({path:'smoke-preview.png'});
        const bounds=await page.locator('canvas').evaluate(c=>c.dataset.rainWindow.split(',').map(Number));
        await page.mouse.move(bounds[0]+bounds[2]*.65,bounds[1]+17);
        await page.mouse.down();await page.mouse.move(bounds[0]+bounds[2]*.65+24,bounds[1]+47,{steps:5});await page.mouse.up();
        await page.waitForFunction(previous=>{const a=document.querySelector('canvas').dataset.rainWindow.split(',').map(Number);return Math.abs(a[0]-previous[0])+Math.abs(a[1]-previous[1])>5;},bounds,{timeout:90000});
        const search=page.locator('#rain-search-input');
        await search.fill('蓝牙');
        await page.waitForFunction(()=>document.querySelector('canvas').dataset.rainSearch==='蓝牙');
        await search.fill('');await search.dispatchEvent('compositionend',{data:'',bubbles:true});
        await page.waitForFunction(()=>document.querySelector('canvas').dataset.rainSearch==='');
        await search.blur();
        const win=await page.locator('canvas').evaluate(c=>c.dataset.rainWindow.split(',').map(Number));
        await page.mouse.click(win[0]+35,win[1]+88);
        await page.waitForFunction(()=>document.querySelector('canvas').dataset.rainDetail==='1');
        const side=Math.min(win[2]>=620?190:win[2]>=460?148:win[2]>=340?120:106,win[2]*.37);
        await page.mouse.click(win[0]+side+19,win[1]+18);
        await page.waitForFunction(()=>document.querySelector('canvas').dataset.rainDetail==='0');
        await page.mouse.click(win[0]+66,win[1]+16);await expectPage(6);
        await page.mouse.click(win[0]+31,win[1]+16);
        await page.waitForFunction(()=>{const d=document.querySelector('canvas').dataset;return d.rainWindowState==='2'&&d.rainThumbnail==='1'&&Number(d.rainMotionTime)>0;});
        await page.screenshot({path:'smoke-motion.png'});
        await page.waitForFunction(()=>document.querySelector('canvas').dataset.rainMotion==='0');
        await page.mouse.click(200,677);
        await page.waitForFunction(()=>document.querySelector('canvas').dataset.rainMotion==='3');
        await page.waitForFunction(()=>document.querySelector('canvas').dataset.rainWindowState==='0');
        const after=await page.locator('canvas').evaluate(c=>({...c.dataset}));
        if(Number(after.rainErrors)!==0)throw Error(JSON.stringify(after));
    }finally{await browser.close();}
})().catch(e=>{console.error(e);process.exit(1);});
