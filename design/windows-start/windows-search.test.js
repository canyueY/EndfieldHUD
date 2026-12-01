const assert=require('node:assert/strict');
const {search}=require('./windows-search');
(async()=>{
 assert.deepEqual((await search('')).results,[]);
 const result=await search('显示');
 assert.ok(result.results.some(r=>r.target==='ms-settings:display'));
 assert.ok(result.results.some(r=>r.target==='https://www.bing.com/search?q='+encodeURIComponent('显示')));
 assert.ok(result.results.some(r=>r.target==='search-ms:query='+encodeURIComponent('显示')));
 assert.equal(typeof result.filesAvailable,'boolean');
 for(const r of result.results){assert.ok(r.id&&r.title&&r.target);assert.ok(!r.target.includes('\n'));}
 console.log('PASS Windows search: settings, encoded file/web search, bounded results and index availability');
})().catch(e=>{console.error(e);process.exitCode=1;});
