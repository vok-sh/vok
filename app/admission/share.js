// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0
// The buttons of a link to give: one copies it, the other opens the share sheet of the device where there is one.
(function(){
  var box=document.currentScript.parentElement,field=box.querySelector('input');
  var copy=box.querySelector('[data-share=copy]'),sheet=box.querySelector('[data-share=sheet]');
  copy.addEventListener('click',function(){
    field.select();
    var done=function(){copy.textContent='Copied';setTimeout(function(){copy.textContent='Copy';},2000);};
    if(navigator.clipboard){navigator.clipboard.writeText(field.value).then(done,function(){});}
    else if(document.execCommand('copy')){done();}
  });
  if(navigator.share&&matchMedia('(pointer: coarse)').matches){
    sheet.hidden=false;
    sheet.addEventListener('click',function(){navigator.share({url:field.value}).catch(function(){});});
  }
})();
