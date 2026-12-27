Module.rainMusicCommand=function(cmd,keyword,index){
    let m=Module.rainMusic;
    if(!m){
        m=Module.rainMusic={rows:[],audio:new Audio(),index:0,lines:[],status:'请先在设置配置服务地址',title:'',artist:'',cover:'',version:0,request:0};
        m.audio.preload='metadata';
    }
    if(!cmd)return;
    const input=Module.UTF8ToString(keyword);
    const base=()=>{try{return localStorage.getItem('rainMusicApi')||'';}catch(e){return '';}};
    const fail=e=>{m.status=String(e.message||e).slice(0,100);};
    const get=async path=>{
        const b=base();if(!b)throw Error('请先配置服务地址');
        if(location.protocol==='https:'&&!b.startsWith('https:'))throw Error('HTTPS 页面需要 HTTPS 音乐接口');
        const r=await fetch(b.replace(/\/$/,'')+path,{signal:AbortSignal.timeout(12000),credentials:'omit'});
        if(!r.ok)throw Error('HTTP '+r.status);const j=await r.json();if(j.code!==0)throw Error(j.msg||'接口错误');return j.data;
    };
    const walk=(obj,fn,depth=0)=>{if(!obj||depth>12)return;if(typeof obj==='object'){fn(obj);for(const v of Object.values(obj))walk(v,fn,depth+1);}};
    const toText=v=>typeof v==='string'?v:'';
    const findString=(obj,pred)=>{let result='';if(typeof obj==='string'&&pred(obj))return obj;walk(obj,o=>{for(const v of Object.values(o))if(!result&&typeof v==='string'&&pred(v))result=v;});return result;};
    const parseLyrics=v=>{
        let raw=typeof v==='string'?v:findString(v,s=>/\[\d{1,3}:\d{2}/.test(s));
        if(!raw&&v&&typeof v.lyric==='string'){try{raw=new TextDecoder().decode(Uint8Array.from(atob(v.lyric),c=>c.charCodeAt(0)));}catch(e){raw=v.lyric;}}
        const out=[];for(const row of raw.split(/\r?\n/)){const re=/\[(\d{1,3}):(\d{2})(?:[.:](\d+))?\]/g;const txt=row.replace(re,'').trim();if(!txt)continue;for(const t of row.matchAll(re))out.push({t:+t[1]*60+ +t[2]+Number('0.'+(t[3]||0)),text:txt});}
        return out.sort((a,b)=>a.t-b.t);
    };
    const play=async i=>{
        if(!Number.isInteger(i)||i<0||i>=m.rows.length){m.status='请先搜索歌曲';return;}
        const r=m.rows[i],gen=++m.version;m.index=i;m.audio.pause();m.audio.removeAttribute('src');m.audio.load();
        m.title=r.title;m.artist=r.artist;m.lines=[];m.cover='';m.status='正在获取播放链接';
        try{
            const payload=await get('/song/'+encodeURIComponent(r.mid)+'/url');
            if(gen!==m.version)return;
            const url=findString(payload,v=>/^https?:\/\//.test(v));if(!url)throw Error('未返回播放链接');
            if(location.protocol==='https:'&&!url.startsWith('https:'))throw Error('音频链接不是 HTTPS');
            m.audio.src=url;m.status='已获取播放链接';
            try{await m.audio.play();if(gen===m.version)m.status='正在播放';}catch(e){if(gen===m.version)m.status='点击播放继续';}
            Promise.allSettled([get('/song/'+encodeURIComponent(r.mid)+'/lyric').then(v=>{if(gen===m.version)m.lines=parseLyrics(v);}),
              get('/song/'+encodeURIComponent(r.mid)+'/detail').then(v=>{if(gen===m.version)m.cover=findString(v,s=>/^https:\/\//.test(s)&&/\.(jpg|jpeg|png|webp)(\?|$)/i.test(s));})]);
        }catch(e){if(gen===m.version)fail(e);}
    };
    m.audio.onended=()=>{if(m.index+1<m.rows.length)play(m.index+1);};
    m.audio.onerror=()=>{if(m.audio.getAttribute('src'))m.status='音频加载失败';};
    if(cmd===6){
        const s=prompt('音乐 API 基础地址（HTTPS 页面需要 HTTPS）',base());if(s===null)return;
        try{const u=new URL(s.trim());if(!['https:','http:'].includes(u.protocol)||u.username||u.password||u.search||u.hash)throw Error('无效服务地址');localStorage.setItem('rainMusicApi',u.href.replace(/\/$/,''));m.status='服务地址已保存';}catch(e){fail(e);}return;
    }
    if(cmd===1){
        const gen=++m.request;m.status='正在搜索';
        get('/search/quick_search?keyword='+encodeURIComponent(input)).then(data=>{
            if(gen!==m.request)return;const out=[],seen=new Set();
            walk(data,o=>{const mid=o.mid||o.songmid||o.songMid||o.song_mid;const title=o.title||o.name||o.songname||o.songName;const singers=o.singer||o.singers||o.singername||o.artist;
                if(typeof mid!=='string'||!mid||typeof title!=='string'||!singers||seen.has(mid))return;
                seen.add(mid);const artist=Array.isArray(singers)?singers.map(v=>v.name||v.title||v).filter(v=>typeof v==='string').join(' / '):typeof singers==='string'?singers:toText(singers.name);
                out.push({mid,title,artist});});
            m.rows=out.slice(0,5);m.index=0;m.status=m.rows.length?'请选择歌曲':'没有找到歌曲';
        }).catch(e=>{if(gen===m.request)fail(e);});
    }else if(cmd===5)play(index);
    else if(cmd===3)play(m.rows.length?(m.index+m.rows.length-1)%m.rows.length:-1);
    else if(cmd===4)play(m.rows.length?(m.index+1)%m.rows.length:-1);
    else if(cmd===2){if(!m.audio.getAttribute('src'))play(m.index);else if(m.audio.paused)m.audio.play().then(()=>m.status='正在播放').catch(fail);else{m.audio.pause();m.status='已暂停';}}
};
Module.rainMusicPoll=function(title,artist,status,l0,l1,l2,time,values){
    const m=Module.rainMusic;if(!m)return 0;
    Module.stringToUTF8(m.title,title,192);Module.stringToUTF8(m.artist,artist,128);Module.stringToUTF8(m.status,status,192);
    const t=m.audio.currentTime||0,d=Number.isFinite(m.audio.duration)?m.audio.duration:0;
    let i=-1;for(let j=0;j<m.lines.length;j++){if(m.lines[j].t<=t)i=j;else break;}
    for(const [off,p] of [[-1,l0],[0,l1],[1,l2]])Module.stringToUTF8(m.lines[i+off]?.text||'',p,256);
    const fmt=n=>Math.floor(n/60)+':'+String(Math.floor(n%60)).padStart(2,'0');
    Module.stringToUTF8(fmt(t)+' / '+fmt(d),time,40);
    HEAPF32[values>>2]=d>0?t/d:0;HEAPF32[(values>>2)+1]=m.audio.paused?0:1;
    return m.rows.length;
};
Module.rainMusicRow=function(i,title,artist){
    const r=Module.rainMusic?.rows[i];Module.stringToUTF8(r?.title||'',title,192);Module.stringToUTF8(r?.artist||'',artist,128);
};
Module.rainMusicCover=function(tex){
    const m=Module.rainMusic;if(!m)return 0;
    if(m.cover!==m.loadedCover){m.loadedCover=m.cover;m.coverReady=false;if(m.cover){const im=new Image();im.crossOrigin='anonymous';const u=m.cover;
        im.onload=()=>{if(m.cover!==u||!GL.textures[tex])return;const gl=GLctx,prev=gl.getParameter(gl.TEXTURE_BINDING_2D);
            try{gl.bindTexture(gl.TEXTURE_2D,GL.textures[tex]);gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA,gl.RGBA,gl.UNSIGNED_BYTE,im);m.coverReady=true;}catch(e){}finally{gl.bindTexture(gl.TEXTURE_2D,prev);}};
        im.src=u;}}
    return m.coverReady?1:0;
};
