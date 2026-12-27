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
                const win=await page.locator('canvas').evaluate(c=>c.dataset.rainWindow.split(',').map(Number));
        const [wx,wy,ww,wh]=win,rail=ww>=620?88:68,step=Math.max(38,Math.min(52,(wh-44-54)/3));
        const expectPage=async n=>page.waitForFunction(n=>Number(document.querySelector('canvas').dataset.rainPage)===n,n);
        await expectPage(0);
        const search=page.locator('#rain-search-input');await search.fill('周杰伦');await page.waitForFunction(()=>document.querySelector('canvas').dataset.rainSearch==='周杰伦');await search.blur();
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
