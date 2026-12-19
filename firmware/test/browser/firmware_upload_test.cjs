// EnvNode: see repository LICENSE. Run with node test/browser/firmware_upload_test.cjs
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const source = fs.readFileSync(path.join(__dirname,'../../lib/EnvNodeWebAdmin/src/FirmwareWebRoutes.cpp'),'utf8');
const script = source.split('R"OTA(')[1].split(')OTA"')[0];

function fixture(installed,de){
    const controls = Object.fromEntries([...source.matchAll(/id='(ota\w+|firmwareFile)'/g)].map(m=>[m[1],{}]));
    const form=controls.otaForm;
    form.elements={switchTo:{},firmwareSize:{}};
    form.action='/firmware/upload';
    const actions=[{},{}], requests=[];
    let now=0, result=null;
    const document={
        currentScript:{dataset:{installed,chip:'0',hardware:'HT:0001',deviceMarker:'EnvNode:Device1',testerMarker:'EnvNode:Tester1',lang:de?'de':'en'}},
        getElementById:id=>controls[id],
        querySelectorAll:()=>actions,
        querySelector:()=>({replaceWith:value=>{result=value;}}),
        importNode:node=>node
    };
    class Request {
        constructor(){this.upload={};requests.push(this);}
        open(method,url){assert.equal(method,'POST');assert.equal(url,form.action);}
        send(body){this.body=body;}
        finish(status,marker){
            this.status=status;
            const main={marker,querySelector:q=>q==='[data-ota-result="'+marker+'"]'};
            this.response={querySelector:q=>q==='main'?main:null};
            this.onload();
        }
    }
    class FormData {
        constructor(f){
            assert(!controls.firmwareFile.disabled);
            this.size=f.elements.firmwareSize.value;
            this.target=f.elements.switchTo.value;
        }
    }
    vm.runInNewContext(script,{
        window:{addEventListener(){},scrollTo(){}},document,XMLHttpRequest:Request,FormData,
        performance:{now:()=>now}
    });
    async function select(type,chip=0,edit=()=>{}){
        const header=Buffer.alloc(312);
        header.write('HT:0001',304);
        header[0]=233;
        header.write(type==='Tester'?'EnvNode:Tester1':'EnvNode:Device1',288);
        header.writeUInt16LE(chip,12);edit(header);
        controls.firmwareFile.files=[{size:1680000,slice:()=>new Blob([header])}];
        await controls.firmwareFile.onchange();
    }
    function submit(){
        let prevented=false;
        form.onsubmit({preventDefault(){prevented=true;}});
        assert(prevented);
    }
    return {controls,actions,requests,select,submit,result:()=>result,time:t=>{now=t;}};
}

(async()=>{
    for(const installed of ['Tester','EnvNode']){
        const other=installed==='Tester'?'EnvNode':'Tester';
        for(const type of [installed,other]){
            const f=fixture(installed,installed==='EnvNode'),c=f.controls;
            for(const chip of [9,256,65535]){
                await f.select(type,chip);
                assert.equal(c.otaError.hidden,false);
                assert.match(c.otaError.textContent,/Prozessor|processor/);
                assert.equal(c.otaWarning.hidden,true);
                c.otaConfirm.checked=true;c.otaConfirm.onchange();
                assert(c.otaSend.disabled);
                f.submit();assert.equal(f.requests.length,0);
            }
            for(const edit of [h=>h[0]=0,h=>h[303]=1,h=>h[288]=0,h=>h[310]=50,h=>h[311]=1]){
                await f.select(type,0,edit);
                assert(!c.otaError.hidden && c.otaSend.disabled);
                f.submit();assert.equal(f.requests.length,0);
            }
            await f.select(installed);f.submit();assert.equal(f.requests.length,1);
        }
        for(const outcome of ['success','rejected','error','timeout','abort','invalid']){
            const de=installed==='EnvNode';
            const f=fixture(installed,de),c=f.controls;
            const change=outcome==='success';
            await f.select(change?other:installed);
            if(change){
                f.submit();assert.equal(f.requests.length,0);
                c.otaConfirm.checked=true;c.otaConfirm.onchange();
            }
            f.submit();f.submit();
            assert.equal(f.requests.length,1);
            const req=f.requests[0];
            assert.equal(req.body.size,1680000);
            assert.equal(req.body.target,change?other:'');
            assert(f.actions.every(a=>a.disabled));
            f.time(5000);
            req.upload.onprogress({lengthComputable:true,loaded:840150,total:1680300});
            assert.equal(c.otaBar.value,50);
            assert(c.otaStats.textContent.includes(de?'0,84 MB von 1,68 MB':'0.84 MB of 1.68 MB'));
            assert.match(c.otaStats.textContent,/168 kB\/s.*5 s/);
            f.time(10000);req.upload.onload();
            assert.equal(c.otaBar.value,100);
            assert.match(c.otaPhase.textContent,/Firmwareprüfung|verification/);
            assert.equal(f.result(),null);
            if(outcome==='success'||outcome==='rejected'){
                const ok=outcome==='success';
                req.finish(ok?200:400,ok?'staged':'failed');
                assert.equal(f.result().marker,ok?'staged':'failed');
            }else{
                if(outcome==='invalid')req.finish(200,'unknown');
                else req['on'+outcome]();
                assert.equal(f.result(),null);
                assert.equal(c.otaCheck.hidden,false);
                assert(!c.firmwareFile.disabled && c.otaSend.disabled);
                assert(f.actions.every(a=>!a.disabled));
                await f.select(installed);f.submit();assert.equal(f.requests.length,2);
            }
        }
        console.log(installed+' upload UI: 6 upload scenarios and target checks passed');
    }
})();
