const { chromium } = require('/tmp/rain-smoke/node_modules/playwright-core');
(async()=>{
    const browser=await chromium.launch({executablePath:process.env.CHROME_BIN,headless:true,args:['--no-sandbox','--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']});
    try {
        const page=await browser.newPage({viewport:{width:400,height:720},deviceScaleFactor:2,hasTouch:true,isMobile:true});
        const errors=[];
        page.on('pageerror',e=>errors.push(String(e)));
        page.on('console',m=>{if(m.type()==='error')console.error(m.text());});
        await page.goto('http://127.0.0.1:8765/index.html',{waitUntil:'load'});
        await page.waitForFunction(()=>document.querySelector('canvas')?.dataset.rainReady==='1',{},{timeout:45000});
        await page.screenshot({path:'smoke-preview.png'});
        const status=await page.locator('canvas').evaluate(c=>({...c.dataset}));
        console.log('Render diagnostics:',status);
        if(errors.length||Number(status.rainErrors)!==0||Number(status.rainCaptures)<1||Number(status.rainPaints)<1)
            throw Error(JSON.stringify({errors,status}));
        await page.mouse.move(230,220);
        await page.mouse.down();await page.mouse.move(260,260,{steps:8});await page.mouse.up();
        await page.waitForTimeout(500);
        const after=await page.locator('canvas').evaluate(c=>({...c.dataset}));
        if(Number(after.rainErrors)!==0)throw Error(JSON.stringify(after));
    }finally{await browser.close();}
})().catch(e=>{console.error(e);process.exit(1);});
